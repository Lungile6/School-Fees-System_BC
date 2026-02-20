#include "validation.h"
#include <string.h>
#include <ctype.h>
#include <math.h>

void trim_input(char *buf, size_t max_len) {
    if (!buf || max_len == 0) return;
    size_t i = 0;
    while (buf[i] && (size_t)i < max_len && isspace((unsigned char)buf[i])) i++;
    if (i > 0) memmove(buf, buf + i, max_len - i);
    size_t len = strlen(buf);
    while (len > 0 && isspace((unsigned char)buf[len - 1])) { buf[--len] = '\0'; }
}

int validate_student_id(const char *buf, size_t max_len) {
    if (!buf || max_len == 0) return 0;
    size_t len = strnlen(buf, max_len);
    if (len == 0) return 0;
    for (size_t i = 0; i < len; i++) {
        char c = buf[i];
        if (!isalnum((unsigned char)c) && c != '-' && c != '_') return 0;
    }
    return 1;
}

int validate_invoice_id(const char *buf, size_t max_len) {
    if (!buf || max_len == 0) return 0;
    size_t len = strnlen(buf, max_len);
    if (len == 0) return 0;
    for (size_t i = 0; i < len; i++) {
        char c = buf[i];
        if (!isalnum((unsigned char)c) && c != '-' && c != '_' && c != '/') return 0;
    }
    return 1;
}

int validate_amount(double amount) {
    if (amount <= 0.0) return 0;
    if (amount > 1e9 || !isfinite(amount)) return 0;
    return 1;
}

int validate_payment_reference(const char *buf, size_t max_len) {
    if (!buf) return 1; /* optional field */
    size_t len = strnlen(buf, max_len);
    for (size_t i = 0; i < len; i++) {
        char c = buf[i];
        if (!isalnum((unsigned char)c) && c != '-' && c != '_' && c != ' ') return 0;
    }
    return 1;
}
