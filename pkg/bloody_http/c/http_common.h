#ifndef BLOODY_HTTP_COMMON_H
#define BLOODY_HTTP_COMMON_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif

#define BLOODY_HTTP_OK 0
#define BLOODY_HTTP_ERR_NETWORK 1
#define BLOODY_HTTP_ERR_TIMEOUT 2
#define BLOODY_HTTP_ERR_INVALID_URL 3
#define BLOODY_HTTP_ERR_TLS 4
#define BLOODY_HTTP_ERR_TOO_LARGE 5

#define BLOODY_HTTP_METHOD_GET 0
#define BLOODY_HTTP_METHOD_POST 1
#define BLOODY_HTTP_METHOD_PUT 2
#define BLOODY_HTTP_METHOD_PATCH 3
#define BLOODY_HTTP_METHOD_DELETE 4
#define BLOODY_HTTP_METHOD_HEAD 5

#define BLOODY_HTTP_COPY_HEADERS 0
#define BLOODY_HTTP_COPY_BODY 1
#define BLOODY_HTTP_COPY_ERROR 2

#define BLOODY_HTTP_MAX_BODY_BYTES ((uint64_t)(64ULL * 1024ULL * 1024ULL))
#define BLOODY_HTTP_MAX_URL_BYTES ((size_t)65536U)
#define BLOODY_HTTP_MAX_HEADER_BYTES ((uint64_t)(4ULL * 1024ULL * 1024ULL))
#define BLOODY_HTTP_DEFAULT_TIMEOUT_MS ((uint64_t)30000ULL)
#define BLOODY_HTTP_MAX_REDIRECTS 10

int32_t bloody_http_request(
    int32_t method,
    const uint8_t *url_ptr, size_t url_len,
    const uint8_t *headers_ptr, size_t headers_len,
    const uint8_t *body_ptr, size_t body_len,
    uint64_t timeout_ms,
    uint64_t *out_meta_ptr, size_t out_meta_len);

uint64_t bloody_http_copy(
    uint64_t token,
    int32_t kind,
    uint8_t *dst_ptr, size_t dst_len);

void bloody_http_free(uint64_t token);
uint64_t bloody_http_live_tokens(void);

typedef struct bloody_http_buf {
    uint8_t *data;
    size_t len;
    size_t cap;
} bloody_http_buf;

static inline void bloody_http_buf_free(bloody_http_buf *b) {
    if (b->data != NULL) {
        free(b->data);
        b->data = NULL;
    }
    b->len = 0;
    b->cap = 0;
}

static inline int bloody_http_buf_reserve(bloody_http_buf *b, size_t extra) {
    if (extra == 0) return 1;
    if (extra > SIZE_MAX - b->len) return 0;
    size_t needed = b->len + extra;
    if (needed <= b->cap) return 1;
    size_t new_cap = b->cap == 0 ? 256U : b->cap;
    while (new_cap < needed) {
        if (new_cap > SIZE_MAX / 2U) {
            new_cap = needed;
            break;
        }
        new_cap *= 2U;
    }
    uint8_t *next = (uint8_t *)realloc(b->data, new_cap);
    if (next == NULL) return 0;
    b->data = next;
    b->cap = new_cap;
    return 1;
}

static inline int bloody_http_buf_append(bloody_http_buf *b, const uint8_t *src, size_t len) {
    if (len == 0) return 1;
    if (src == NULL || !bloody_http_buf_reserve(b, len)) return 0;
    memcpy(b->data + b->len, src, len);
    b->len += len;
    return 1;
}

static inline int bloody_http_buf_append_cstr(bloody_http_buf *b, const char *s) {
    if (s == NULL) return 1;
    return bloody_http_buf_append(b, (const uint8_t *)s, strlen(s));
}

static inline void bloody_http_buf_clear(bloody_http_buf *b) {
    b->len = 0;
}

static inline uint8_t bloody_http_ascii_lower(uint8_t c) {
    return (c >= 'A' && c <= 'Z') ? (uint8_t)(c + ('a' - 'A')) : c;
}

static inline int bloody_http_starts_with_ci(const uint8_t *s, size_t len, const char *prefix) {
    size_t plen = strlen(prefix);
    if (len < plen) return 0;
    for (size_t i = 0; i < plen; i++) {
        if (bloody_http_ascii_lower(s[i]) != bloody_http_ascii_lower((uint8_t)prefix[i])) return 0;
    }
    return 1;
}

static inline int bloody_http_eq_ci(const uint8_t *s, size_t len, const char *lit) {
    size_t llen = strlen(lit);
    if (len != llen) return 0;
    for (size_t i = 0; i < llen; i++) {
        if (bloody_http_ascii_lower(s[i]) != bloody_http_ascii_lower((uint8_t)lit[i])) return 0;
    }
    return 1;
}

static inline const char *bloody_http_method_name(int32_t method) {
    switch (method) {
        case BLOODY_HTTP_METHOD_GET: return "GET";
        case BLOODY_HTTP_METHOD_POST: return "POST";
        case BLOODY_HTTP_METHOD_PUT: return "PUT";
        case BLOODY_HTTP_METHOD_PATCH: return "PATCH";
        case BLOODY_HTTP_METHOD_DELETE: return "DELETE";
        case BLOODY_HTTP_METHOD_HEAD: return "HEAD";
        default: return NULL;
    }
}

static inline int bloody_http_validate_url(
    const uint8_t *url, size_t len, int *out_is_https, int *out_is_loopback) {
    if (url == NULL || len == 0 || len > BLOODY_HTTP_MAX_URL_BYTES) return 0;
    for (size_t i = 0; i < len; i++) {
        uint8_t c = url[i];
        if (c <= 0x20U || c == 0x7FU) return 0;
    }
    size_t scheme_len = 0;
    int is_https = 0;
    if (bloody_http_starts_with_ci(url, len, "https://")) {
        scheme_len = 8U;
        is_https = 1;
    } else if (bloody_http_starts_with_ci(url, len, "http://")) {
        scheme_len = 7U;
        is_https = 0;
    } else {
        return 0;
    }
    size_t auth_start = scheme_len;
    size_t auth_end = auth_start;
    while (auth_end < len && url[auth_end] != '/' && url[auth_end] != '?' && url[auth_end] != '#') {
        auth_end++;
    }
    if (auth_end <= auth_start) return 0;
    size_t host_start = auth_start;
    for (size_t i = auth_start; i < auth_end; i++) {
        if (url[i] == '@') host_start = i + 1U;
    }
    if (host_start >= auth_end) return 0;
    size_t host_end = host_start;
    if (url[host_start] == '[') {
        size_t close = host_start + 1U;
        while (close < auth_end && url[close] != ']') close++;
        if (close >= auth_end || close == host_start + 1U) return 0;
        host_end = close + 1U;
    } else {
        while (host_end < auth_end && url[host_end] != ':') host_end++;
        if (host_end == host_start) return 0;
    }
    const uint8_t *host = url + host_start;
    size_t host_len = host_end - host_start;
    int is_loopback = (
        bloody_http_eq_ci(host, host_len, "localhost") ||
        bloody_http_eq_ci(host, host_len, "127.0.0.1") ||
        bloody_http_eq_ci(host, host_len, "[::1]")) ? 1 : 0;
    if (out_is_https != NULL) *out_is_https = is_https;
    if (out_is_loopback != NULL) *out_is_loopback = is_loopback;
    return 1;
}

static inline int bloody_http_next_header(
    const uint8_t *headers, size_t len, size_t *pos,
    const uint8_t **out_name, size_t *out_name_len,
    const uint8_t **out_val, size_t *out_val_len) {
    while (*pos < len) {
        size_t start = *pos;
        size_t end = start;
        while (end < len && headers[end] != '\n') end++;
        size_t line_end = end;
        *pos = (end < len && headers[end] == '\n') ? end + 1U : len;
        if (line_end > start && headers[line_end - 1U] == '\r') line_end--;
        if (line_end == start) continue;
        for (size_t i = start; i < line_end; i++) {
            if (headers[i] == '\r' || headers[i] == 0) return -1;
        }
        size_t colon = start;
        while (colon < line_end && headers[colon] != ':') colon++;
        if (colon == start || colon >= line_end) return -1;
        size_t vstart = colon + 1U;
        while (vstart < line_end && (headers[vstart] == ' ' || headers[vstart] == '\t')) vstart++;
        size_t vend = line_end;
        while (vend > vstart && (headers[vend - 1U] == ' ' || headers[vend - 1U] == '\t')) vend--;
        *out_name = headers + start;
        *out_name_len = colon - start;
        *out_val = headers + vstart;
        *out_val_len = vend - vstart;
        return 1;
    }
    return 0;
}

static inline int bloody_http_append_header_line(
    bloody_http_buf *b,
    const uint8_t *name, size_t name_len,
    const uint8_t *val, size_t val_len) {
    if ((uint64_t)b->len + (uint64_t)name_len + (uint64_t)val_len + 4ULL > BLOODY_HTTP_MAX_HEADER_BYTES) {
        return 0;
    }
    if (!bloody_http_buf_append(b, name, name_len)) return 0;
    if (!bloody_http_buf_append_cstr(b, ": ")) return 0;
    if (!bloody_http_buf_append(b, val, val_len)) return 0;
    if (!bloody_http_buf_append_cstr(b, "\r\n")) return 0;
    return 1;
}

#ifdef BLOODY_HTTP_IMPL

typedef struct bloody_http_slot {
    uint32_t gen;
    int in_use;
    uint16_t status;
    bloody_http_buf headers;
    bloody_http_buf body;
    bloody_http_buf err;
} bloody_http_slot;

static bloody_http_slot *g_bloody_slots = NULL;
static size_t g_bloody_cap = 0;
static uint64_t g_bloody_live = 0;

#ifdef _WIN32
static SRWLOCK g_bloody_lock = SRWLOCK_INIT;
static inline void bloody_http_lock(void) { AcquireSRWLockExclusive(&g_bloody_lock); }
static inline void bloody_http_unlock(void) { ReleaseSRWLockExclusive(&g_bloody_lock); }
#else
static pthread_mutex_t g_bloody_lock = PTHREAD_MUTEX_INITIALIZER;
static inline void bloody_http_lock(void) { pthread_mutex_lock(&g_bloody_lock); }
static inline void bloody_http_unlock(void) { pthread_mutex_unlock(&g_bloody_lock); }
#endif

static uint64_t bloody_http_store_slot(
    uint16_t status, bloody_http_buf *headers, bloody_http_buf *body, bloody_http_buf *err) {
    bloody_http_lock();
    size_t idx = g_bloody_cap;
    for (size_t i = 0; i < g_bloody_cap; i++) {
        if (!g_bloody_slots[i].in_use) { idx = i; break; }
    }
    if (idx == g_bloody_cap) {
        size_t new_cap = g_bloody_cap == 0 ? 16U : g_bloody_cap * 2U;
        if (new_cap < g_bloody_cap || new_cap > (size_t)UINT32_MAX) {
            bloody_http_unlock();
            bloody_http_buf_free(headers); bloody_http_buf_free(body); bloody_http_buf_free(err);
            return 0;
        }
        bloody_http_slot *next = (bloody_http_slot *)realloc(g_bloody_slots, new_cap * sizeof(bloody_http_slot));
        if (next == NULL) {
            bloody_http_unlock();
            bloody_http_buf_free(headers); bloody_http_buf_free(body); bloody_http_buf_free(err);
            return 0;
        }
        for (size_t i = g_bloody_cap; i < new_cap; i++) {
            memset(&next[i], 0, sizeof(bloody_http_slot));
            next[i].gen = 1U;
        }
        g_bloody_slots = next;
        g_bloody_cap = new_cap;
    }
    bloody_http_slot *slot = &g_bloody_slots[idx];
    if (slot->gen == 0U) slot->gen = 1U;
    slot->in_use = 1;
    slot->status = status;
    slot->headers = *headers;
    slot->body = *body;
    slot->err = *err;
    memset(headers, 0, sizeof(*headers));
    memset(body, 0, sizeof(*body));
    memset(err, 0, sizeof(*err));
    g_bloody_live++;
    uint64_t token = ((uint64_t)slot->gen << 32) | (uint64_t)(idx + 1U);
    bloody_http_unlock();
    return token;
}

static inline int32_t bloody_http_finish_error(
    int32_t code, const char *msg, uint64_t extra_bytes,
    uint64_t *out_meta_ptr, size_t out_meta_len) {
    bloody_http_buf empty_h = {0}, empty_b = {0}, err = {0};
    uint64_t token = 0;
    size_t err_len = 0;
    if (msg != NULL && msg[0] != '\0') {
        if (bloody_http_buf_append_cstr(&err, msg)) {
            err_len = err.len;
            token = bloody_http_store_slot(0, &empty_h, &empty_b, &err);
            if (token == 0) err_len = 0;
        } else {
            bloody_http_buf_free(&err);
        }
    }
    if (out_meta_ptr != NULL && out_meta_len >= 6U) {
        out_meta_ptr[0] = token;
        out_meta_ptr[1] = 0;
        out_meta_ptr[2] = 0;
        out_meta_ptr[3] = 0;
        out_meta_ptr[4] = (uint64_t)err_len;
        out_meta_ptr[5] = extra_bytes;
    }
    return code;
}

static inline int32_t bloody_http_finish_ok(
    uint16_t status, bloody_http_buf *headers, bloody_http_buf *body,
    uint64_t *out_meta_ptr, size_t out_meta_len) {
    bloody_http_buf empty_err = {0};
    uint64_t hlen = (uint64_t)headers->len;
    uint64_t blen = (uint64_t)body->len;
    uint64_t token = bloody_http_store_slot(status, headers, body, &empty_err);
    if (token == 0) {
        return bloody_http_finish_error(BLOODY_HTTP_ERR_NETWORK, "out of memory storing response", 0, out_meta_ptr, out_meta_len);
    }
    if (out_meta_ptr != NULL && out_meta_len >= 6U) {
        out_meta_ptr[0] = token;
        out_meta_ptr[1] = (uint64_t)status;
        out_meta_ptr[2] = hlen;
        out_meta_ptr[3] = blen;
        out_meta_ptr[4] = 0;
        out_meta_ptr[5] = 0;
    }
    return BLOODY_HTTP_OK;
}

uint64_t bloody_http_copy(uint64_t token, int32_t kind, uint8_t *dst_ptr, size_t dst_len) {
    if (token == 0 || dst_ptr == NULL || dst_len == 0) return 0;
    uint32_t idx_plus_1 = (uint32_t)(token & 0xFFFFFFFFULL);
    uint32_t gen = (uint32_t)(token >> 32);
    if (idx_plus_1 == 0U) return 0;
    size_t idx = (size_t)(idx_plus_1 - 1U);
    uint64_t copied = 0;
    bloody_http_lock();
    if (idx < g_bloody_cap && g_bloody_slots[idx].in_use && g_bloody_slots[idx].gen == gen) {
        const bloody_http_buf *src = NULL;
        if (kind == BLOODY_HTTP_COPY_HEADERS) src = &g_bloody_slots[idx].headers;
        else if (kind == BLOODY_HTTP_COPY_BODY) src = &g_bloody_slots[idx].body;
        else if (kind == BLOODY_HTTP_COPY_ERROR) src = &g_bloody_slots[idx].err;
        if (src != NULL && src->data != NULL && src->len > 0) {
            size_t n = src->len < dst_len ? src->len : dst_len;
            memcpy(dst_ptr, src->data, n);
            copied = (uint64_t)n;
        }
    }
    bloody_http_unlock();
    return copied;
}

void bloody_http_free(uint64_t token) {
    if (token == 0) return;
    uint32_t idx_plus_1 = (uint32_t)(token & 0xFFFFFFFFULL);
    uint32_t gen = (uint32_t)(token >> 32);
    if (idx_plus_1 == 0U) return;
    size_t idx = (size_t)(idx_plus_1 - 1U);
    bloody_http_lock();
    if (idx < g_bloody_cap && g_bloody_slots[idx].in_use && g_bloody_slots[idx].gen == gen) {
        bloody_http_buf_free(&g_bloody_slots[idx].headers);
        bloody_http_buf_free(&g_bloody_slots[idx].body);
        bloody_http_buf_free(&g_bloody_slots[idx].err);
        g_bloody_slots[idx].in_use = 0;
        g_bloody_slots[idx].status = 0;
        g_bloody_slots[idx].gen = gen + 1U;
        if (g_bloody_slots[idx].gen == 0U) g_bloody_slots[idx].gen = 1U;
        if (g_bloody_live > 0) g_bloody_live--;
    }
    bloody_http_unlock();
}

uint64_t bloody_http_live_tokens(void) {
    bloody_http_lock();
    uint64_t live = g_bloody_live;
    bloody_http_unlock();
    return live;
}

#endif
#endif