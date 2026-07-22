#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <stdarg.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

static char *write_int(char *out, int value) {
  char buf[16];
  int len = 0;
  unsigned int num;

  if (value < 0) {
    *out++ = '-';
    num = (unsigned int)(-(value + 1)) + 1;
  } else {
    num = (unsigned int)value;
  }

  if (num == 0) {
    *out++ = '0';
    return out;
  }
  while (num > 0) {
    buf[len++] = (char)('0' + num % 10);
    num /= 10;
  }

  while (len > 0) {
    *out++ = buf[--len];
  }

  return out;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  char *start = out;
  while (*fmt != '\0') {
    if (*fmt != '%') {
      *out++ = *fmt++;
      continue;
    }
    fmt++;
    if (*fmt == 's') {
      const char *str = va_arg(ap, const char *);
      if (str == NULL) {
        str = "null";
      }
      while (*str != '\0') {
        *out++ = *str++;
      }
    } else if (*fmt == 'd') {
      int value = va_arg(ap, int);
      out = write_int(out, value);
    } else if (*fmt == '%') {
      *out++ = '%';
    } else {
      *out++ = '%';
      if (*fmt != '\0') {
        *out++ = *fmt;
      }
    }
    if (*fmt != '\0') {
      fmt++;
    }
  }
  *out = '\0';
  return (int)(out - start);
}

int sprintf(char *out, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int ret = vsprintf(out, fmt, ap);
  va_end(ap);
  return ret;
}

int printf(const char *fmt, ...) {
  char buf[1024];
  va_list ap;
  va_start(ap, fmt);
  int ret = vsprintf(buf, fmt, ap);
  va_end(ap);
  for (int i = 0; i < ret; i++) {
    putch(buf[i]);
  }

  return ret;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  panic("snprintf is not implemented");
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  panic("vsnprintf is not implemented");
}

#endif