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

static int buf_putc(char **out, size_t *remain, char ch) {
    if (*remain > 1) {
        **out = ch;
        (*out)++;
    }
    if (*remain > 0) {
        (*remain)--;
    }
    return 1;
}

static int buf_puts(char **out, size_t *remain, const char *s) {
    int cnt = 0;
    while (*s) {
        cnt += buf_putc(out, remain, *s++);
    }
    return cnt;
}

static int buf_putu(char **out, size_t *remain, unsigned int x, unsigned int base, int upper) {
    char tmp[32];
    int len = 0;
    if (x == 0) {
        tmp[len++] = '0';
    } else {
        while (x > 0) {
            unsigned int digit = x % base;
            if (digit < 10) {
                tmp[len++] = (char)('0' + digit);
            } else {
                tmp[len++] = (char)((upper ? 'A' : 'a') + (digit - 10));
            }
            x /= base;
        }
    }
    int cnt = 0;
    for (int i = len - 1; i >= 0; i--) {
        cnt += buf_putc(out, remain, tmp[i]);
    }
    return cnt;
}

static int format_to_buf(char *out, size_t size, const char *fmt, va_list ap) {
    size_t remain = size;
    int total = 0;

    while (*fmt) {
        if (*fmt != '%') {
            total += buf_putc(&out, &remain, *fmt++);
            continue;
        }

        fmt++;
        if (*fmt == 'd') {
            int x = va_arg(ap, int);
            if (x < 0) {
                total += buf_putc(&out, &remain, '-');
                unsigned int ux = (unsigned int)(-(x + 1)) + 1u;
                total += buf_putu(&out, &remain, ux, 10, 0);
            } else {
                total += buf_putu(&out, &remain, (unsigned int)x, 10, 0);
            }
        } else if (*fmt == 'u') {
            unsigned int x = va_arg(ap, unsigned int);
            total += buf_putu(&out, &remain, x, 10, 0);
        } else if (*fmt == 'x') {
            unsigned int x = va_arg(ap, unsigned int);
            total += buf_putu(&out, &remain, x, 16, 0);
        } else if (*fmt == 'X') {
            unsigned int x = va_arg(ap, unsigned int);
            total += buf_putu(&out, &remain, x, 16, 1);
        } else if (*fmt == 'p') {
            uintptr_t x = (uintptr_t)va_arg(ap, void *);
            total += buf_puts(&out, &remain, "0x");
            total += buf_putu(&out, &remain, (unsigned int)x, 16, 0);
        } else if (*fmt == 's') {
            const char *s = va_arg(ap, const char *);
            if (s == NULL) s = "(null)";
            total += buf_puts(&out, &remain, s);
        } else if (*fmt == 'c') {
            char c = (char)va_arg(ap, int);
            total += buf_putc(&out, &remain, c);
        } else if (*fmt == '%') {
            total += buf_putc(&out, &remain, '%');
        } else {
            total += buf_putc(&out, &remain, '%');
            total += buf_putc(&out, &remain, *fmt);
        }
        fmt++;
    }

    if (size > 0) {
        *out = '\0';
    }
    return total;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
    return format_to_buf(out, (size_t)-1, fmt, ap);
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
    return format_to_buf(out, n, fmt, ap);
}

#endif
