#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <stdarg.h>
#include <stdint.h> // 必须引入以支持 uintptr_t

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

int printf(const char *fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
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

// 【修复点1】将 unsigned int 改为 unsigned long，以支持 64 位系统的指针地址打印
static int buf_putu(char **out, size_t *remain, unsigned long x, unsigned int base, int upper) {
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

// 【修复点1续】同理，提升为 unsigned long
static int buf_putu_pad(char **out, size_t *remain, unsigned long x, unsigned int base, int upper, int width, char pad) {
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
    for (int i = len; i < width; i++) {
        cnt += buf_putc(out, remain, pad);
    }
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

        fmt++; // 跳过 '%'
        
        // 【修复点2】处理以单一 '%' 结尾的异常格式字符串
        if (*fmt == '\0') {
            total += buf_putc(&out, &remain, '%');
            break;
        }

        int width = 0;
        char pad = ' ';
        if (*fmt == '0') {
            pad = '0';
            fmt++;
        }
        while (*fmt >= '0' && *fmt <= '9') {
            width = width * 10 + (*fmt - '0');
            fmt++;
        }

        if (*fmt == 'd') {
            int x = va_arg(ap, int);
            if (x < 0) {
                unsigned int ux = (unsigned int)(-(x + 1)) + 1u;
                if (pad == '0' && width > 0) {
                    total += buf_putc(&out, &remain, '-');
                    total += buf_putu_pad(&out, &remain, ux, 10, 0, width - 1, pad);
                } else {
                    int digits = 0;
                    unsigned int tmp = ux;
                    do {
                        digits++;
                        tmp /= 10;
                    } while (tmp > 0);
                    int total_width = digits + 1;
                    for (int i = total_width; i < width; i++) {
                        total += buf_putc(&out, &remain, pad);
                    }
                    total += buf_putc(&out, &remain, '-');
                    total += buf_putu(&out, &remain, ux, 10, 0);
                }
            } else {
                total += buf_putu_pad(&out, &remain, (unsigned int)x, 10, 0, width, pad);
            }
        } else if (*fmt == 'u') {
            unsigned int x = va_arg(ap, unsigned int);
            total += buf_putu_pad(&out, &remain, x, 10, 0, width, pad);
        } else if (*fmt == 'x') {
            unsigned int x = va_arg(ap, unsigned int);
            total += buf_putu_pad(&out, &remain, x, 16, 0, width, pad);
        } else if (*fmt == 'X') {
            unsigned int x = va_arg(ap, unsigned int);
            total += buf_putu_pad(&out, &remain, x, 16, 1, width, pad);
        } else if (*fmt == 'p') {
            uintptr_t x = (uintptr_t)va_arg(ap, void *);
            total += buf_puts(&out, &remain, "0x");
            // 【修复点3】传入 x，由于 buf_putu 已支持 unsigned long，不再强转丢失高32位
            total += buf_putu(&out, &remain, x, 16, 0);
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
        
        // 【修复点4】完成当前占位符解析后，指针正常向后步进，进入下一轮循环
        fmt++;
    }

    // 统一在这里做最终的截断与收尾保护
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