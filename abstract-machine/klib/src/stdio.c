#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <stdarg.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

static int kvsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  if (n == 0) return 0;

  char *ptr = out;
  size_t left = n - 1;

#define WRITE_CH(ch) do { \
    if (left > 0) { \
      *ptr++ = (char)(ch); \
      left--; \
    } \
  } while (0)

  for (const char *f = fmt; *f != '\0' && left > 0; f++) {
    if (*f != '%') {
      WRITE_CH(*f);
      continue;
    }

    f++;
    if (*f == '\0') break;

    if (*f == 's') {
      char *str = va_arg(ap, char *);
      if (str == NULL) str = "(null)";
      while (*str && left > 0) {
        WRITE_CH(*str++);
      }
    } else if (*f == 'd') {
      int num = va_arg(ap, int);
      unsigned int u;
      if (num < 0) {
        WRITE_CH('-');
        u = (unsigned int)(-num);
      } else {
        u = (unsigned int)num;
      }

      char buf[16];
      int i = 0;
      if (u == 0) {
        buf[i++] = '0';
      } else {
        while (u > 0 && i < (int)sizeof(buf)) {
          buf[i++] = (char)('0' + (u % 10));
          u /= 10;
        }
      }
      while (i > 0 && left > 0) {
        WRITE_CH(buf[--i]);
      }
    } else if (*f == 'x') {
      unsigned int u = va_arg(ap, unsigned int);
      char buf[16];
      int i = 0;
      if (u == 0) {
        buf[i++] = '0';
      } else {
        while (u > 0 && i < (int)sizeof(buf)) {
          int digit = u & 0xF;
          buf[i++] = (digit < 10) ? ('0' + digit) : ('a' + digit - 10);
          u >>= 4;
        }
      }
      while (i > 0 && left > 0) {
        WRITE_CH(buf[--i]);
      }
    } else if (*f == 'c') {
      int ch = va_arg(ap, int);
      WRITE_CH(ch);
    } else {
      WRITE_CH('%');
      WRITE_CH(*f);
    }
  }

  *ptr = '\0';
#undef WRITE_CH
  return ptr - out;
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  return kvsnprintf(out, n, fmt, ap);
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  return kvsnprintf(out, (size_t)-1 / 2, fmt, ap);
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int len = vsnprintf(out, n, fmt, ap);
  va_end(ap);
  return len;
}

int sprintf(char *out, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int len = vsprintf(out, fmt, ap);
  va_end(ap);
  return len;
}

int printf(const char *fmt, ...) {
  char buf[1024];
  va_list ap;
  va_start(ap, fmt);
  int len = vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);

  for (int i = 0; i < len; i++) {
    putch(buf[i]);
  }

  return len;
}

#endif
