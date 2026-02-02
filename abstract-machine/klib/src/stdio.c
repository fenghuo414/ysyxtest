#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <stdarg.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

int printf(const char *fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    int n = vsprintf(buf, fmt, ap);
    va_end(ap);
    for (int i = 0; i < n; i++)
        putch(buf[i]);
    return n;
}

static int print_int_to_buf(char *out, int x) {
    char tmp[32];
    int len = 0;
    if (x == 0) tmp[len++] = '0';
    while (x > 0) {
        tmp[len++] = '0' + x % 10;
        x /= 10;
    }
    for (int i = 0; i < len; i++)
        out[i] = tmp[len-1-i];
    return len;
}


int vsprintf(char *out, const char *fmt, va_list ap) {
  char *start = out;
    while (*fmt) {
        if (*fmt != '%') {
            *out++ = *fmt++;
            continue;
        }
        fmt++; // skip %
        if (*fmt == 'd') {
            int x = va_arg(ap, int);
            out += print_int_to_buf(out, x);

        } 
        else if (*fmt == 's') {
            char *s = va_arg(ap, char *);
            while (*s) *out++ = *s++;
        } 
        else if (*fmt == 'c') {
            char c = (char)va_arg(ap, int);
            *out++ = c;
        } 
        else if (*fmt == '%') {
            *out++ = '%';
        }
        fmt++;
    }
    *out = '\0';
    return out - start;
}

int sprintf(char *out, const char *fmt, ...) {
  va_list ap;
    va_start(ap, fmt);
    int ret = vsprintf(out, fmt, ap);
    va_end(ap);
    return ret;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  va_list ap;
    va_start(ap, fmt);
    int ret = vsnprintf(out, n, fmt, ap);
    va_end(ap);
    return ret;
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  panic("Not implemented");
}

#endif
