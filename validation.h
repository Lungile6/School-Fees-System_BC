#ifndef VALIDATION_H
#define VALIDATION_H

#include <stddef.h>

/* Input validation for CLI. Returns 1 if valid, 0 otherwise. */
int validate_student_id(const char *buf, size_t max_len);
int validate_invoice_id(const char *buf, size_t max_len);
int validate_amount(double amount);
int validate_payment_reference(const char *buf, size_t max_len);

/* Trim leading/trailing spaces in place; ensure null-terminated. */
void trim_input(char *buf, size_t max_len);

#endif
