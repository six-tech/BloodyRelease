#define BLOODY_HTTP_IMPL
#include "http_common.h"

#ifdef _WIN32

#include <limits.h>
#include <winhttp.h>

typedef struct winhttp_async_ctx {
    HANDLE ev_done;
    HANDLE ev_closed;
    DWORD result_err;
    DWORD avail;
    DWORD bytes_read;
    int cb_registered;
    int request_closed;
} winhttp_async_ctx;

static void CALLBACK winhttp_status_cb(
    HINTERNET hInternet,
    DWORD_PTR dwContext,
    DWORD dwInternetStatus,
    LPVOID lpvStatusInformation,
    DWORD dwStatusInformationLength) {
    (void)hInternet;
    winhttp_async_ctx *ctx = (winhttp_async_ctx *)dwContext;
    if (ctx == NULL) return;
    switch (dwInternetStatus) {
        case WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE:
            ctx->result_err = ERROR_SUCCESS;
            SetEvent(ctx->ev_done);
            break;
        case WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE:
            ctx->result_err = ERROR_SUCCESS;
            SetEvent(ctx->ev_done);
            break;
        case WINHTTP_CALLBACK_STATUS_DATA_AVAILABLE:
            if (lpvStatusInformation != NULL && dwStatusInformationLength >= sizeof(DWORD)) {
                ctx->avail = *(const DWORD *)lpvStatusInformation;
            } else {
                ctx->avail = 0;
            }
            ctx->result_err = ERROR_SUCCESS;
            SetEvent(ctx->ev_done);
            break;
        case WINHTTP_CALLBACK_STATUS_READ_COMPLETE:
            ctx->bytes_read = dwStatusInformationLength;
            ctx->result_err = ERROR_SUCCESS;
            SetEvent(ctx->ev_done);
            break;
        case WINHTTP_CALLBACK_STATUS_REQUEST_ERROR:
            if (lpvStatusInformation != NULL && dwStatusInformationLength >= sizeof(WINHTTP_ASYNC_RESULT)) {
                ctx->result_err = ((const WINHTTP_ASYNC_RESULT *)lpvStatusInformation)->dwError;
            } else {
                ctx->result_err = ERROR_WINHTTP_OPERATION_CANCELLED;
            }
            SetEvent(ctx->ev_done);
            break;
        case WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING:
            SetEvent(ctx->ev_closed);
            break;
        default:
            break;
    }
}

static DWORD remaining_timeout_ms(ULONGLONG deadline_ms) {
    ULONGLONG now = GetTickCount64();
    if (now >= deadline_ms) return 0;
    ULONGLONG diff = deadline_ms - now;
    if (diff > (ULONGLONG)0xFFFFFFFEULL) return (DWORD)0xFFFFFFFEUL;
    return (DWORD)diff;
}

static DWORD wait_async_op(winhttp_async_ctx *ctx, HINTERNET hRequest, ULONGLONG deadline_ms) {
    DWORD rem = remaining_timeout_ms(deadline_ms);
    if (rem == 0) {
        if (!ctx->request_closed) {
            ctx->request_closed = 1;
            WinHttpCloseHandle(hRequest);
        }
        return ERROR_WINHTTP_TIMEOUT;
    }
    DWORD wr = WaitForSingleObject(ctx->ev_done, rem);
    if (wr == WAIT_OBJECT_0) {
        return ctx->result_err;
    }
    if (wr == WAIT_TIMEOUT) {
        if (!ctx->request_closed) {
            ctx->request_closed = 1;
            WinHttpCloseHandle(hRequest);
        }
        return ERROR_WINHTTP_TIMEOUT;
    }
    return GetLastError();
}

static void cleanup_async_handles(
    winhttp_async_ctx *ctx,
    HINTERNET hRequest,
    HINTERNET hConnect,
    HINTERNET hSession) {
    if (hRequest != NULL) {
        if (ctx != NULL && !ctx->request_closed) {
            ctx->request_closed = 1;
            WinHttpCloseHandle(hRequest);
        } else if (ctx == NULL) {
            WinHttpCloseHandle(hRequest);
        }
    }
    if (ctx != NULL && ctx->cb_registered && ctx->ev_closed != NULL) {
        WaitForSingleObject(ctx->ev_closed, INFINITE);
    }
    if (hConnect != NULL) WinHttpCloseHandle(hConnect);
    if (hSession != NULL) WinHttpCloseHandle(hSession);
    if (ctx != NULL) {
        if (ctx->ev_done != NULL) CloseHandle(ctx->ev_done);
        if (ctx->ev_closed != NULL) CloseHandle(ctx->ev_closed);
        free(ctx);
    }
}

static wchar_t *utf8_to_wide_n(const uint8_t *src, size_t len) {
    if (len > (size_t)INT_MAX) return NULL;
    if (len == 0) return (wchar_t *)calloc(1, sizeof(wchar_t));
    int needed = MultiByteToWideChar(CP_UTF8, 0, (const char *)src, (int)len, NULL, 0);
    if (needed <= 0) return NULL;
    wchar_t *out = (wchar_t *)malloc(((size_t)needed + 1U) * sizeof(wchar_t));
    if (out == NULL) return NULL;
    int written = MultiByteToWideChar(CP_UTF8, 0, (const char *)src, (int)len, out, needed);
    if (written <= 0) { free(out); return NULL; }
    out[written] = L'\0';
    return out;
}

static int wide_to_utf8_append(bloody_http_buf *dst, const wchar_t *src, int wlen) {
    if (src == NULL || wlen <= 0) return 1;
    int needed = WideCharToMultiByte(CP_UTF8, 0, src, wlen, NULL, 0, NULL, NULL);
    if (needed <= 0) return 0;
    if (!bloody_http_buf_reserve(dst, (size_t)needed)) return 0;
    int written = WideCharToMultiByte(CP_UTF8, 0, src, wlen, (char *)(dst->data + dst->len), needed, NULL, NULL);
    if (written <= 0) return 0;
    dst->len += (size_t)written;
    return 1;
}

static int32_t classify_winhttp_error(DWORD err) {
    switch (err) {
        case ERROR_WINHTTP_TIMEOUT:
            return BLOODY_HTTP_ERR_TIMEOUT;
        case ERROR_WINHTTP_INVALID_URL:
        case ERROR_WINHTTP_UNRECOGNIZED_SCHEME:
            return BLOODY_HTTP_ERR_INVALID_URL;
        case ERROR_WINHTTP_SECURE_FAILURE:
        case ERROR_WINHTTP_SECURE_CERT_REV_FAILED:
        case ERROR_WINHTTP_SECURE_INVALID_CERT:
        case ERROR_WINHTTP_SECURE_CERT_REVOKED:
        case ERROR_WINHTTP_SECURE_INVALID_CA:
        case ERROR_WINHTTP_SECURE_CERT_CN_INVALID:
        case ERROR_WINHTTP_SECURE_CERT_DATE_INVALID:
        case ERROR_WINHTTP_SECURE_CHANNEL_ERROR:
        case ERROR_WINHTTP_SECURE_CERT_WRONG_USAGE:
            return BLOODY_HTTP_ERR_TLS;
        default:
            return BLOODY_HTTP_ERR_NETWORK;
    }
}

static void format_winhttp_error(DWORD err, char *out, size_t out_cap) {
    if (out_cap == 0) return;
    out[0] = '\0';
    wchar_t wbuf[512];
    DWORD n = FormatMessageW(
        FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_FROM_HMODULE | FORMAT_MESSAGE_IGNORE_INSERTS,
        GetModuleHandleW(L"winhttp.dll"), err, 0, wbuf, (DWORD)(sizeof(wbuf) / sizeof(wbuf[0])), NULL);
    if (n == 0) {
        n = FormatMessageW(
            FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            NULL, err, 0, wbuf, (DWORD)(sizeof(wbuf) / sizeof(wbuf[0])), NULL);
    }
    if (n > 0) {
        while (n > 0 && (wbuf[n - 1] == L'\r' || wbuf[n - 1] == L'\n' || wbuf[n - 1] == L' ')) n--;
        int written = WideCharToMultiByte(CP_UTF8, 0, wbuf, (int)n, out, (int)(out_cap - 1U), NULL, NULL);
        if (written > 0) { out[written] = '\0'; return; }
    }
    const char *fallback = "winhttp request failed";
    size_t flen = strlen(fallback);
    if (flen >= out_cap) flen = out_cap - 1U;
    memcpy(out, fallback, flen);
    out[flen] = '\0';
}

static int parse_response_headers(HINTERNET hRequest, bloody_http_buf *out_headers) {
    DWORD raw_bytes = 0;
    WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX,
                        WINHTTP_NO_OUTPUT_BUFFER, &raw_bytes, WINHTTP_NO_HEADER_INDEX);
    if (GetLastError() != ERROR_INSUFFICIENT_BUFFER || raw_bytes == 0) return 1;
    size_t wcount = ((size_t)raw_bytes / sizeof(wchar_t)) + 2U;
    wchar_t *wraw = (wchar_t *)calloc(wcount, sizeof(wchar_t));
    if (wraw == NULL) return 0;
    if (!WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX,
                             wraw, &raw_bytes, WINHTTP_NO_HEADER_INDEX)) {
        free(wraw);
        return 1;
    }
    size_t total_wlen = (size_t)(raw_bytes / sizeof(wchar_t));
    while (total_wlen > 0 && wraw[total_wlen - 1U] == L'\0') total_wlen--;
    size_t start = 0;
    while (start < total_wlen && wraw[start] != L'\n') start++;
    if (start < total_wlen && wraw[start] == L'\n') start++;
    bloody_http_buf utf8 = {0};
    int ok = (start < total_wlen) ? wide_to_utf8_append(&utf8, wraw + start, (int)(total_wlen - start)) : 1;
    free(wraw);
    if (!ok) { bloody_http_buf_free(&utf8); return 0; }
    size_t pos = 0, name_len = 0, val_len = 0;
    const uint8_t *name = NULL, *val = NULL;
    while (bloody_http_next_header(utf8.data, utf8.len, &pos, &name, &name_len, &val, &val_len) == 1) {
        if (!bloody_http_append_header_line(out_headers, name, name_len, val, val_len)) {
            bloody_http_buf_free(&utf8);
            return 0;
        }
    }
    bloody_http_buf_free(&utf8);
    return 1;
}

static int32_t fail_winhttp(DWORD err, uint64_t *out_meta_ptr, size_t out_meta_len) {
    char msg[512];
    format_winhttp_error(err, msg, sizeof(msg));
    return bloody_http_finish_error(classify_winhttp_error(err), msg, 0, out_meta_ptr, out_meta_len);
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
    if ((uint64_t)body_len > (uint64_t)UINT32_MAX || (uint64_t)body_len > BLOODY_HTTP_MAX_BODY_BYTES) {
        return bloody_http_finish_error(BLOODY_HTTP_ERR_TOO_LARGE, "request body too large", (uint64_t)body_len, out_meta_ptr, out_meta_len);
    }

    wchar_t *wurl = utf8_to_wide_n(url_ptr, url_len);
    wchar_t *wmethod = utf8_to_wide_n((const uint8_t *)method_ascii, strlen(method_ascii));
    if (wurl == NULL || wmethod == NULL) {
        free(wurl); free(wmethod);
        return bloody_http_finish_error(BLOODY_HTTP_ERR_INVALID_URL, "URL is not valid UTF-8", 0, out_meta_ptr, out_meta_len);
    }

    URL_COMPONENTS uc;
    memset(&uc, 0, sizeof(uc));
    uc.dwStructSize = sizeof(uc);
    uc.dwHostNameLength = (DWORD)-1;
    uc.dwUrlPathLength = (DWORD)-1;
    uc.dwExtraInfoLength = (DWORD)-1;
    if (!WinHttpCrackUrl(wurl, (DWORD)wcslen(wurl), 0, &uc) || uc.dwHostNameLength == 0 ||
        (uc.nScheme != INTERNET_SCHEME_HTTP && uc.nScheme != INTERNET_SCHEME_HTTPS)) {
        free(wmethod); free(wurl);
        return bloody_http_finish_error(BLOODY_HTTP_ERR_INVALID_URL, "failed to parse HTTP/HTTPS URL", 0, out_meta_ptr, out_meta_len);
    }

    wchar_t *whost = (wchar_t *)malloc(((size_t)uc.dwHostNameLength + 1U) * sizeof(wchar_t));
    wchar_t *wpath = (wchar_t *)malloc(((size_t)uc.dwUrlPathLength + (size_t)uc.dwExtraInfoLength + 2U) * sizeof(wchar_t));
    if (whost == NULL || wpath == NULL) {
        free(whost); free(wpath); free(wmethod); free(wurl);
        return bloody_http_finish_error(BLOODY_HTTP_ERR_NETWORK, "out of memory", 0, out_meta_ptr, out_meta_len);
    }
    memcpy(whost, uc.lpszHostName, (size_t)uc.dwHostNameLength * sizeof(wchar_t));
    whost[uc.dwHostNameLength] = L'\0';
    size_t p_off = 0;
    if (uc.dwUrlPathLength > 0) {
        memcpy(wpath, uc.lpszUrlPath, (size_t)uc.dwUrlPathLength * sizeof(wchar_t));
        p_off = (size_t)uc.dwUrlPathLength;
    } else {
        wpath[0] = L'/';
        p_off = 1U;
    }
    if (uc.dwExtraInfoLength > 0) {
        memcpy(wpath + p_off, uc.lpszExtraInfo, (size_t)uc.dwExtraInfoLength * sizeof(wchar_t));
        p_off += (size_t)uc.dwExtraInfoLength;
    }
    wpath[p_off] = L'\0';
    INTERNET_PORT port = uc.nPort;
    int secure = (uc.nScheme == INTERNET_SCHEME_HTTPS);
    free(wurl);

    uint64_t eff_timeout = timeout_ms == 0 ? BLOODY_HTTP_DEFAULT_TIMEOUT_MS : timeout_ms;
    if (eff_timeout > (uint64_t)INT_MAX) eff_timeout = (uint64_t)INT_MAX;
    int to = (int)eff_timeout;
    ULONGLONG deadline_ms = GetTickCount64() + eff_timeout;

    DWORD access_type = is_loopback ? WINHTTP_ACCESS_TYPE_NO_PROXY : WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY;
    HINTERNET hSession = WinHttpOpen(
        L"BloodyRelease/0.1.0", access_type, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, WINHTTP_FLAG_ASYNC);
    if (hSession == NULL) {
        DWORD err = GetLastError();
        free(whost); free(wpath); free(wmethod);
        return fail_winhttp(err, out_meta_ptr, out_meta_len);
    }

    WinHttpSetTimeouts(hSession, to, to, to, to);
    DWORD protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
#ifdef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3
    protocols |= WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3;
#endif
    WinHttpSetOption(hSession, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols));
    DWORD redir_policy = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
    WinHttpSetOption(hSession, WINHTTP_OPTION_REDIRECT_POLICY, &redir_policy, sizeof(redir_policy));
    DWORD max_redir = (DWORD)BLOODY_HTTP_MAX_REDIRECTS;
    WinHttpSetOption(hSession, WINHTTP_OPTION_MAX_HTTP_AUTOMATIC_REDIRECTS, &max_redir, sizeof(max_redir));

    HINTERNET hConnect = WinHttpConnect(hSession, whost, port, 0);
    free(whost);
    if (hConnect == NULL) {
        DWORD err = GetLastError();
        cleanup_async_handles(NULL, NULL, NULL, hSession);
        free(wpath); free(wmethod);
        return fail_winhttp(err, out_meta_ptr, out_meta_len);
    }

    HINTERNET hRequest = WinHttpOpenRequest(
        hConnect, wmethod, wpath, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
        secure ? WINHTTP_FLAG_SECURE : 0);
    free(wpath); free(wmethod);
    if (hRequest == NULL) {
        DWORD err = GetLastError();
        cleanup_async_handles(NULL, NULL, hConnect, hSession);
        return fail_winhttp(err, out_meta_ptr, out_meta_len);
    }

    winhttp_async_ctx *ctx = (winhttp_async_ctx *)calloc(1, sizeof(winhttp_async_ctx));
    if (ctx == NULL) {
        cleanup_async_handles(NULL, hRequest, hConnect, hSession);
        return bloody_http_finish_error(BLOODY_HTTP_ERR_NETWORK, "out of memory", 0, out_meta_ptr, out_meta_len);
    }
    ctx->ev_done = CreateEventW(NULL, TRUE, FALSE, NULL);
    ctx->ev_closed = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (ctx->ev_done == NULL || ctx->ev_closed == NULL) {
        DWORD err = GetLastError();
        cleanup_async_handles(ctx, hRequest, hConnect, hSession);
        return fail_winhttp(err, out_meta_ptr, out_meta_len);
    }
    DWORD_PTR ctx_ptr = (DWORD_PTR)ctx;
    WinHttpSetOption(hRequest, WINHTTP_OPTION_CONTEXT_VALUE, &ctx_ptr, sizeof(ctx_ptr));
    WINHTTP_STATUS_CALLBACK prev_cb = WinHttpSetStatusCallback(
        hRequest, winhttp_status_cb, WINHTTP_CALLBACK_FLAG_ALL_COMPLETIONS | WINHTTP_CALLBACK_FLAG_HANDLES, 0);
    if (prev_cb == WINHTTP_INVALID_STATUS_CALLBACK) {
        DWORD err = GetLastError();
        cleanup_async_handles(ctx, hRequest, hConnect, hSession);
        return fail_winhttp(err, out_meta_ptr, out_meta_len);
    }
    ctx->cb_registered = 1;
    WinHttpSetTimeouts(hRequest, to, to, to, to);

    if (headers_len > 0 && headers_ptr != NULL) {
        size_t pos = 0, name_len = 0, val_len = 0;
        const uint8_t *name = NULL, *val = NULL;
        int pr;
        while ((pr = bloody_http_next_header(headers_ptr, headers_len, &pos, &name, &name_len, &val, &val_len)) == 1) {
            bloody_http_buf line = {0};
            if (!bloody_http_append_header_line(&line, name, name_len, val, val_len)) {
                bloody_http_buf_free(&line);
                cleanup_async_handles(ctx, hRequest, hConnect, hSession);
                return bloody_http_finish_error(BLOODY_HTTP_ERR_INVALID_URL, "header too large or out of memory", 0, out_meta_ptr, out_meta_len);
            }
            wchar_t *wline = utf8_to_wide_n(line.data, line.len);
            bloody_http_buf_free(&line);
            if (wline == NULL) {
                cleanup_async_handles(ctx, hRequest, hConnect, hSession);
                return bloody_http_finish_error(BLOODY_HTTP_ERR_INVALID_URL, "header is not valid UTF-8", 0, out_meta_ptr, out_meta_len);
            }
            BOOL added = WinHttpAddRequestHeaders(hRequest, wline, (DWORD)wcslen(wline), WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE);
            free(wline);
            if (!added) {
                DWORD err = GetLastError();
                cleanup_async_handles(ctx, hRequest, hConnect, hSession);
                return fail_winhttp(err, out_meta_ptr, out_meta_len);
            }
        }
        if (pr < 0) {
            cleanup_async_handles(ctx, hRequest, hConnect, hSession);
            return bloody_http_finish_error(BLOODY_HTTP_ERR_INVALID_URL, "malformed request header", 0, out_meta_ptr, out_meta_len);
        }
    }

    LPVOID opt_body = (body_len > 0 && body_ptr != NULL) ? (LPVOID)body_ptr : WINHTTP_NO_REQUEST_DATA;
    DWORD dlen = (DWORD)body_len;
    ResetEvent(ctx->ev_done);
    ctx->result_err = 0;
    if (!WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, opt_body, dlen, dlen, ctx_ptr)) {
        DWORD err = GetLastError();
        if (err != ERROR_IO_PENDING) {
            cleanup_async_handles(ctx, hRequest, hConnect, hSession);
            return fail_winhttp(err, out_meta_ptr, out_meta_len);
        }
    }
    DWORD werr = wait_async_op(ctx, hRequest, deadline_ms);
    if (werr != ERROR_SUCCESS) {
        cleanup_async_handles(ctx, hRequest, hConnect, hSession);
        return fail_winhttp(werr, out_meta_ptr, out_meta_len);
    }

    ResetEvent(ctx->ev_done);
    ctx->result_err = 0;
    if (!WinHttpReceiveResponse(hRequest, NULL)) {
        DWORD err = GetLastError();
        if (err != ERROR_IO_PENDING) {
            cleanup_async_handles(ctx, hRequest, hConnect, hSession);
            return fail_winhttp(err, out_meta_ptr, out_meta_len);
        }
    }
    werr = wait_async_op(ctx, hRequest, deadline_ms);
    if (werr != ERROR_SUCCESS) {
        cleanup_async_handles(ctx, hRequest, hConnect, hSession);
        return fail_winhttp(werr, out_meta_ptr, out_meta_len);
    }

    DWORD status_dw = 0, status_size = sizeof(status_dw);
    if (!WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status_dw, &status_size, WINHTTP_NO_HEADER_INDEX)) {
        DWORD err = GetLastError();
        cleanup_async_handles(ctx, hRequest, hConnect, hSession);
        return fail_winhttp(err, out_meta_ptr, out_meta_len);
    }

    bloody_http_buf resp_headers = {0}, resp_body = {0};
    if (!parse_response_headers(hRequest, &resp_headers)) {
        bloody_http_buf_free(&resp_headers);
        cleanup_async_handles(ctx, hRequest, hConnect, hSession);
        return bloody_http_finish_error(BLOODY_HTTP_ERR_TOO_LARGE, "response headers too large", 0, out_meta_ptr, out_meta_len);
    }

    if (method != BLOODY_HTTP_METHOD_HEAD && status_dw != 204U && status_dw != 304U) {
        for (;;) {
            ResetEvent(ctx->ev_done);
            ctx->result_err = 0;
            ctx->avail = 0;
            if (!WinHttpQueryDataAvailable(hRequest, NULL)) {
                DWORD err = GetLastError();
                if (err != ERROR_IO_PENDING) {
                    bloody_http_buf_free(&resp_headers); bloody_http_buf_free(&resp_body);
                    cleanup_async_handles(ctx, hRequest, hConnect, hSession);
                    return fail_winhttp(err, out_meta_ptr, out_meta_len);
                }
            }
            werr = wait_async_op(ctx, hRequest, deadline_ms);
            if (werr != ERROR_SUCCESS) {
                bloody_http_buf_free(&resp_headers); bloody_http_buf_free(&resp_body);
                cleanup_async_handles(ctx, hRequest, hConnect, hSession);
                return fail_winhttp(werr, out_meta_ptr, out_meta_len);
            }
            DWORD avail = ctx->avail;
            if (avail == 0) break;
            if ((uint64_t)resp_body.len + (uint64_t)avail > BLOODY_HTTP_MAX_BODY_BYTES) {
                uint64_t over = (uint64_t)resp_body.len + (uint64_t)avail;
                bloody_http_buf_free(&resp_headers); bloody_http_buf_free(&resp_body);
                cleanup_async_handles(ctx, hRequest, hConnect, hSession);
                return bloody_http_finish_error(BLOODY_HTTP_ERR_TOO_LARGE, "response body exceeded 64 MiB limit", over, out_meta_ptr, out_meta_len);
            }
            if (!bloody_http_buf_reserve(&resp_body, (size_t)avail)) {
                bloody_http_buf_free(&resp_headers); bloody_http_buf_free(&resp_body);
                cleanup_async_handles(ctx, hRequest, hConnect, hSession);
                return bloody_http_finish_error(BLOODY_HTTP_ERR_NETWORK, "out of memory reading response body", 0, out_meta_ptr, out_meta_len);
            }
            ResetEvent(ctx->ev_done);
            ctx->result_err = 0;
            ctx->bytes_read = 0;
            if (!WinHttpReadData(hRequest, resp_body.data + resp_body.len, avail, NULL)) {
                DWORD err = GetLastError();
                if (err != ERROR_IO_PENDING) {
                    bloody_http_buf_free(&resp_headers); bloody_http_buf_free(&resp_body);
                    cleanup_async_handles(ctx, hRequest, hConnect, hSession);
                    return fail_winhttp(err, out_meta_ptr, out_meta_len);
                }
            }
            werr = wait_async_op(ctx, hRequest, deadline_ms);
            if (werr != ERROR_SUCCESS) {
                bloody_http_buf_free(&resp_headers); bloody_http_buf_free(&resp_body);
                cleanup_async_handles(ctx, hRequest, hConnect, hSession);
                return fail_winhttp(werr, out_meta_ptr, out_meta_len);
            }
            if (ctx->bytes_read == 0) break;
            resp_body.len += (size_t)ctx->bytes_read;
        }
    }

    cleanup_async_handles(ctx, hRequest, hConnect, hSession);
    return bloody_http_finish_ok((uint16_t)status_dw, &resp_headers, &resp_body, out_meta_ptr, out_meta_len);
}

#endif