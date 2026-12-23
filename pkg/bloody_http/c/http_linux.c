#define BLOODY_HTTP_IMPL
#include "http_common.h"

#ifdef __linux__

#include <curl/curl.h>

static pthread_once_t g_curl_init_once = PTHREAD_ONCE_INIT;
static void init_curl_global(void) { curl_global_init(CURL_GLOBAL_DEFAULT); }

typedef struct curl_write_ctx {
    bloody_http_buf *buf;
    int too_large;
    uint64_t attempted;
} curl_write_ctx;

static size_t write_body_cb(char *ptr, size_t size, size_t nmemb, void *userdata) {
    curl_write_ctx *ctx = (curl_write_ctx *)userdata;
    if (size != 0 && nmemb > SIZE_MAX / size) { ctx->too_large = 1; return 0; }
    size_t total = size * nmemb;
    if ((uint64_t)ctx->buf->len + (uint64_t)total > BLOODY_HTTP_MAX_BODY_BYTES) {
        ctx->too_large = 1;
        ctx->attempted = (uint64_t)ctx->buf->len + (uint64_t)total;
        return 0;
    }
    return bloody_http_buf_append(ctx->buf, (const uint8_t *)ptr, total) ? total : 0;
}

static size_t write_header_cb(char *ptr, size_t size, size_t nmemb, void *userdata) {
    curl_write_ctx *ctx = (curl_write_ctx *)userdata;
    if (size != 0 && nmemb > SIZE_MAX / size) return 0;
    size_t total = size * nmemb;
    if (bloody_http_starts_with_ci((const uint8_t *)ptr, total, "HTTP/")) {
        bloody_http_buf_clear(ctx->buf);
        return total;
    }
    size_t pos = 0, name_len = 0, val_len = 0;
    const uint8_t *name = NULL, *val = NULL;
    if (bloody_http_next_header((const uint8_t *)ptr, total, &pos, &name, &name_len, &val, &val_len) == 1) {
        if (!bloody_http_append_header_line(ctx->buf, name, name_len, val, val_len)) {
            ctx->too_large = 1;
            return 0;
        }
    }
    return total;
}

static int32_t classify_curl_error(CURLcode code, int too_large) {
    if (too_large) return BLOODY_HTTP_ERR_TOO_LARGE;
    switch (code) {
        case CURLE_OPERATION_TIMEDOUT:
            return BLOODY_HTTP_ERR_TIMEOUT;
        case CURLE_URL_MALFORMAT:
        case CURLE_UNSUPPORTED_PROTOCOL:
            return BLOODY_HTTP_ERR_INVALID_URL;
        case CURLE_PEER_FAILED_VERIFICATION:
        case CURLE_SSL_CONNECT_ERROR:
        case CURLE_SSL_CERTPROBLEM:
        case CURLE_SSL_CIPHER:
        case CURLE_SSL_CACERT_BADFILE:
        case CURLE_SSL_ISSUER_ERROR:
        case CURLE_SSL_PINNEDPUBKEYNOTMATCH:
        case CURLE_SSL_INVALIDCERTSTATUS:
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

    pthread_once(&g_curl_init_once, init_curl_global);
    char *url_cstr = (char *)malloc(url_len + 1U);
    if (url_cstr == NULL) {
        return bloody_http_finish_error(BLOODY_HTTP_ERR_NETWORK, "out of memory", 0, out_meta_ptr, out_meta_len);
    }
    memcpy(url_cstr, url_ptr, url_len);
    url_cstr[url_len] = '\0';

    CURL *curl = curl_easy_init();
    if (curl == NULL) {
        free(url_cstr);
        return bloody_http_finish_error(BLOODY_HTTP_ERR_NETWORK, "curl_easy_init failed", 0, out_meta_ptr, out_meta_len);
    }

    struct curl_slist *hdr_list = NULL;
    if (headers_len > 0 && headers_ptr != NULL) {
        size_t pos = 0, name_len = 0, val_len = 0;
        const uint8_t *name = NULL, *val = NULL;
        int pr;
        while ((pr = bloody_http_next_header(headers_ptr, headers_len, &pos, &name, &name_len, &val, &val_len)) == 1) {
            bloody_http_buf line = {0};
            if (!bloody_http_buf_append(&line, name, name_len) ||
                !bloody_http_buf_append_cstr(&line, ": ") ||
                !bloody_http_buf_append(&line, val, val_len) ||
                !bloody_http_buf_append(&line, (const uint8_t *)"\0", 1U)) {
                bloody_http_buf_free(&line);
                if (hdr_list != NULL) curl_slist_free_all(hdr_list);
                curl_easy_cleanup(curl); free(url_cstr);
                return bloody_http_finish_error(BLOODY_HTTP_ERR_NETWORK, "out of memory", 0, out_meta_ptr, out_meta_len);
            }
            struct curl_slist *next = curl_slist_append(hdr_list, (const char *)line.data);
            bloody_http_buf_free(&line);
            if (next == NULL) {
                if (hdr_list != NULL) curl_slist_free_all(hdr_list);
                curl_easy_cleanup(curl); free(url_cstr);
                return bloody_http_finish_error(BLOODY_HTTP_ERR_NETWORK, "curl_slist_append failed", 0, out_meta_ptr, out_meta_len);
            }
            hdr_list = next;
        }
        if (pr < 0) {
            if (hdr_list != NULL) curl_slist_free_all(hdr_list);
            curl_easy_cleanup(curl); free(url_cstr);
            return bloody_http_finish_error(BLOODY_HTTP_ERR_INVALID_URL, "malformed request header", 0, out_meta_ptr, out_meta_len);
        }
    }

    bloody_http_buf resp_headers = {0}, resp_body = {0};
    curl_write_ctx hctx = { .buf = &resp_headers, .too_large = 0, .attempted = 0 };
    curl_write_ctx bctx = { .buf = &resp_body, .too_large = 0, .attempted = 0 };
    char errbuf[CURL_ERROR_SIZE];
    errbuf[0] = '\0';

    uint64_t eff_timeout = timeout_ms == 0 ? BLOODY_HTTP_DEFAULT_TIMEOUT_MS : timeout_ms;
    curl_easy_setopt(curl, CURLOPT_URL, url_cstr);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "BloodyRelease/0.1.0");
    curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, errbuf);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, (long)eff_timeout);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, (long)eff_timeout);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_MAXREDIRS, (long)BLOODY_HTTP_MAX_REDIRECTS);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
    curl_easy_setopt(curl, CURLOPT_PROTOCOLS_STR, "http,https");
    curl_easy_setopt(curl, CURLOPT_REDIR_PROTOCOLS_STR, is_https ? "https" : "http,https");
    if (is_loopback) curl_easy_setopt(curl, CURLOPT_NOPROXY, "*");
    if (hdr_list != NULL) curl_easy_setopt(curl, CURLOPT_HTTPHEADER, hdr_list);
    if (method == BLOODY_HTTP_METHOD_HEAD) {
        curl_easy_setopt(curl, CURLOPT_NOBODY, 1L);
    } else if (method != BLOODY_HTTP_METHOD_GET) {
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method_ascii);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, (body_len > 0 && body_ptr != NULL) ? (const char *)body_ptr : "");
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE_LARGE, (curl_off_t)body_len);
    }
    curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, write_header_cb);
    curl_easy_setopt(curl, CURLOPT_HEADERDATA, &hctx);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_body_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &bctx);

    CURLcode res = curl_easy_perform(curl);
    long status_long = 0;
    if (res == CURLE_OK) curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status_long);
    if (hdr_list != NULL) curl_slist_free_all(hdr_list);
    curl_easy_cleanup(curl);
    free(url_cstr);

    if (res != CURLE_OK) {
        int32_t mapped = classify_curl_error(res, hctx.too_large || bctx.too_large);
        uint64_t over = bctx.attempted;
        bloody_http_buf_free(&resp_headers); bloody_http_buf_free(&resp_body);
        return bloody_http_finish_error(mapped, errbuf[0] != '\0' ? errbuf : curl_easy_strerror(res), over, out_meta_ptr, out_meta_len);
    }
    return bloody_http_finish_ok((uint16_t)status_long, &resp_headers, &resp_body, out_meta_ptr, out_meta_len);
}

#endif