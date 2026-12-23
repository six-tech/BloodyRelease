#define BLOODY_HTTP_IMPL
#include "http_common.h"

#ifdef __APPLE__

#import <Foundation/Foundation.h>

@interface BloodyHttpRedirectGuard : NSObject <NSURLSessionTaskDelegate>
@property (nonatomic) NSInteger redirectCount;
@end

@implementation BloodyHttpRedirectGuard
- (void)URLSession:(NSURLSession *)session
              task:(NSURLSessionTask *)task
willPerformHTTPRedirection:(NSHTTPURLResponse *)response
        newRequest:(NSURLRequest *)request
 completionHandler:(void (^)(NSURLRequest * _Nullable))completionHandler {
    (void)session;
    (void)response;
    self.redirectCount += 1;
    if (self.redirectCount > BLOODY_HTTP_MAX_REDIRECTS) {
        completionHandler(nil);
        return;
    }
    NSString *oldScheme = task.originalRequest.URL.scheme.lowercaseString;
    NSString *newScheme = request.URL.scheme.lowercaseString;
    if (![newScheme isEqualToString:@"http"] && ![newScheme isEqualToString:@"https"]) {
        completionHandler(nil);
        return;
    }
    if ([oldScheme isEqualToString:@"https"] && [newScheme isEqualToString:@"http"]) {
        completionHandler(nil);
        return;
    }
    completionHandler(request);
}
@end

static int32_t classify_nsurl_error(NSInteger code) {
    switch (code) {
        case NSURLErrorTimedOut:
            return BLOODY_HTTP_ERR_TIMEOUT;
        case NSURLErrorBadURL:
        case NSURLErrorUnsupportedURL:
            return BLOODY_HTTP_ERR_INVALID_URL;
        case NSURLErrorSecureConnectionFailed:
        case NSURLErrorServerCertificateHasBadDate:
        case NSURLErrorServerCertificateUntrusted:
        case NSURLErrorServerCertificateHasUnknownRoot:
        case NSURLErrorServerCertificateNotYetValid:
        case NSURLErrorClientCertificateRejected:
        case NSURLErrorClientCertificateRequired:
            return BLOODY_HTTP_ERR_TLS;
        default:
            return BLOODY_HTTP_ERR_NETWORK;
    }
}

int32_t bloody_http_request(
    int32_t method,
    const uint8_t *url_ptr, size_t url_len,
    const uint8_t *headers_ptr, size_t headers_len,
    const uint8_t *body_ptr, size_t body_len,
    uint64_t timeout_ms,
    uint64_t *out_meta_ptr, size_t out_meta_len) {
    if (out_meta_ptr == NULL || out_meta_len < 6U) return BLOODY_HTTP_ERR_INVALID_URL;
    memset(out_meta_ptr, 0, 6U * sizeof(uint64_t));

    @autoreleasepool {
        const char *method_ascii = bloody_http_method_name(method);
        if (method_ascii == NULL) {
            return bloody_http_finish_error(BLOODY_HTTP_ERR_INVALID_URL, "unsupported HTTP method", 0, out_meta_ptr, out_meta_len);
        }
        int is_https = 0, is_loopback = 0;
        if (!bloody_http_validate_url(url_ptr, url_len, &is_https, &is_loopback)) {
            return bloody_http_finish_error(BLOODY_HTTP_ERR_INVALID_URL, "invalid HTTP/HTTPS URL", 0, out_meta_ptr, out_meta_len);
        }
        if ((uint64_t)body_len > BLOODY_HTTP_MAX_BODY_BYTES) {
            return bloody_http_finish_error(BLOODY_HTTP_ERR_TOO_LARGE, "request body too large", (uint64_t)body_len, out_meta_ptr, out_meta_len);
        }

        NSString *urlStr = [[NSString alloc] initWithBytes:url_ptr length:url_len encoding:NSUTF8StringEncoding];
        NSURL *url = urlStr != nil ? [NSURL URLWithString:urlStr] : nil;
        if (url == nil) {
            return bloody_http_finish_error(BLOODY_HTTP_ERR_INVALID_URL, "failed to parse URL", 0, out_meta_ptr, out_meta_len);
        }

        uint64_t eff_timeout = timeout_ms == 0 ? BLOODY_HTTP_DEFAULT_TIMEOUT_MS : timeout_ms;
        NSTimeInterval timeout_sec = ((NSTimeInterval)eff_timeout) / 1000.0;
        NSMutableURLRequest *req = [NSMutableURLRequest requestWithURL:url
                                                           cachePolicy:NSURLRequestReloadIgnoringLocalCacheData
                                                       timeoutInterval:timeout_sec];
        req.HTTPMethod = [NSString stringWithUTF8String:method_ascii];

        if (headers_len > 0 && headers_ptr != NULL) {
            size_t pos = 0, name_len = 0, val_len = 0;
            const uint8_t *name = NULL, *val = NULL;
            int pr;
            while ((pr = bloody_http_next_header(headers_ptr, headers_len, &pos, &name, &name_len, &val, &val_len)) == 1) {
                NSString *nsName = [[NSString alloc] initWithBytes:name length:name_len encoding:NSUTF8StringEncoding];
                NSString *nsVal = [[NSString alloc] initWithBytes:val length:val_len encoding:NSUTF8StringEncoding];
                if (nsName == nil || nsVal == nil) {
                    return bloody_http_finish_error(BLOODY_HTTP_ERR_INVALID_URL, "header is not valid UTF-8", 0, out_meta_ptr, out_meta_len);
                }
                [req setValue:nsVal forHTTPHeaderField:nsName];
            }
            if (pr < 0) {
                return bloody_http_finish_error(BLOODY_HTTP_ERR_INVALID_URL, "malformed request header", 0, out_meta_ptr, out_meta_len);
            }
        }
        if (body_len > 0 && body_ptr != NULL) {
            req.HTTPBody = [NSData dataWithBytes:body_ptr length:body_len];
        }

        NSURLSessionConfiguration *cfg = [NSURLSessionConfiguration ephemeralSessionConfiguration];
        cfg.timeoutIntervalForRequest = timeout_sec;
        cfg.timeoutIntervalForResource = timeout_sec;
        if (is_loopback) cfg.connectionProxyDictionary = @{};
        BloodyHttpRedirectGuard *guard = [[BloodyHttpRedirectGuard alloc] init];
        NSURLSession *session = [NSURLSession sessionWithConfiguration:cfg delegate:guard delegateQueue:nil];

        __block NSData *respData = nil;
        __block NSURLResponse *respObj = nil;
        __block NSError *respErr = nil;
        dispatch_semaphore_t sem = dispatch_semaphore_create(0);
        NSURLSessionDataTask *task = [session dataTaskWithRequest:req
                                                completionHandler:^(NSData *data, NSURLResponse *response, NSError *error) {
            respData = data;
            respObj = response;
            respErr = error;
            dispatch_semaphore_signal(sem);
        }];
        [task resume];
        dispatch_semaphore_wait(sem, DISPATCH_TIME_FOREVER);
        [session finishTasksAndInvalidate];

        if (respErr != nil) {
            const char *msg = respErr.localizedDescription.UTF8String;
            return bloody_http_finish_error(classify_nsurl_error(respErr.code), msg != NULL ? msg : "NSURLSession request failed", 0, out_meta_ptr, out_meta_len);
        }
        if (![respObj isKindOfClass:[NSHTTPURLResponse class]]) {
            return bloody_http_finish_error(BLOODY_HTTP_ERR_NETWORK, "non-HTTP response", 0, out_meta_ptr, out_meta_len);
        }
        NSHTTPURLResponse *httpResp = (NSHTTPURLResponse *)respObj;
        bloody_http_buf out_headers = {0}, out_body = {0};
        NSDictionary *fields = httpResp.allHeaderFields;
        for (id key in fields) {
            const char *ku = [key description].UTF8String;
            const char *vu = [[fields objectForKey:key] description].UTF8String;
            if (ku != NULL && vu != NULL &&
                !bloody_http_append_header_line(&out_headers, (const uint8_t *)ku, strlen(ku), (const uint8_t *)vu, strlen(vu))) {
                bloody_http_buf_free(&out_headers);
                return bloody_http_finish_error(BLOODY_HTTP_ERR_TOO_LARGE, "response headers too large", 0, out_meta_ptr, out_meta_len);
            }
        }
        if (respData != nil && respData.length > 0) {
            if ((uint64_t)respData.length > BLOODY_HTTP_MAX_BODY_BYTES) {
                uint64_t over = (uint64_t)respData.length;
                bloody_http_buf_free(&out_headers);
                return bloody_http_finish_error(BLOODY_HTTP_ERR_TOO_LARGE, "response body exceeded 64 MiB limit", over, out_meta_ptr, out_meta_len);
            }
            if (!bloody_http_buf_append(&out_body, (const uint8_t *)respData.bytes, (size_t)respData.length)) {
                bloody_http_buf_free(&out_headers); bloody_http_buf_free(&out_body);
                return bloody_http_finish_error(BLOODY_HTTP_ERR_NETWORK, "out of memory reading response body", 0, out_meta_ptr, out_meta_len);
            }
        }
        return bloody_http_finish_ok((uint16_t)httpResp.statusCode, &out_headers, &out_body, out_meta_ptr, out_meta_len);
    }
}

#endif