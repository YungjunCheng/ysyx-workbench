#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <stdarg.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

static int kvsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  if (n == 0) return 0;            // 没地方写就直接返回

  char *ptr = out;
  size_t left = n - 1;             // 留一个位置给 '\0'

#define WRITE_CH(ch) do { \
    if (left > 0) { \
      *ptr++ = (char)(ch); \
      left--; \
    } \
  } while (0)

  for (const char *f = fmt; *f != '\0' && left > 0; f++) {
    if (*f != '%') {
      // 普通字符
      WRITE_CH(*f);
      continue;
    }

    // 遇到 '%'
    f++;
    if (*f == '\0') break;         // 格式串最后一个字符是 '%'，直接结束

    int width = 0;  // 宽度
    char fill = ' ';  // 填充字符，默认是空格

    // 解析宽度
    if (*f == '0') {
      fill = '0';   // 如果是0填充
      f++;  // 跳过 '0'
    }

    // 解析数字宽度
    while (*f >= '0' && *f <= '9') {
      width = width * 10 + (*f - '0');
      f++;
    }

    if (*f == 's') {
      // 字符串
      char *str = va_arg(ap, char *);
      if (str == NULL) str = "(null)";
      int len = strlen(str);
      while (*str && left > 0) {
        WRITE_CH(*str++);
      }
      while (len < width && left > 0) {  // 填充
        WRITE_CH(fill);
        len++;
      }
    } else if (*f == 'd') {
      // 十进制整数（有符号）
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

      // 如果有宽度要求，进行零填充
      while (i < width && left > 0) {
        WRITE_CH(fill);
        width--;
      }

      // 反向写回
      while (i > 0 && left > 0) {
        WRITE_CH(buf[--i]);
      }
    } else if (*f == 'u') {
      // 无符号十进制整数
      unsigned int u = va_arg(ap, unsigned int);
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

      // 如果有宽度要求，进行零填充
      while (i < width && left > 0) {
        WRITE_CH(fill);
        width--;
      }

      // 反向写回
      while (i > 0 && left > 0) {
        WRITE_CH(buf[--i]);
      }
    } else if (*f == 'x') {
      // 十六进制（小写）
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

      // 如果有宽度要求，进行零填充
      while (i < width && left > 0) {
        WRITE_CH(fill);
        width--;
      }

      // 反向写回
      while (i > 0 && left > 0) {
        WRITE_CH(buf[--i]);
      }
    } else if (*f == 'c') {
      // 单个字符
      int ch = va_arg(ap, int);
      WRITE_CH(ch);
    } else {
      // 不认识的格式，原样输出，比如 "%x" => "%x"
      WRITE_CH('%');
      WRITE_CH(*f);
    }
  }

  *ptr = '\0';
#undef WRITE_CH
  return ptr - out;  // 返回实际写入的长度（不含 '\0'）
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  // 真正的核心实现
  return kvsnprintf(out, n, fmt, ap);
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  // 给一个很大的 n，相当于"无限长"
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
  char buf[1024];                  // 简单起见，弄个临时缓冲区
  va_list ap;
  va_start(ap, fmt);
  int len = vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);

  for (int i = 0; i < len; i++) {
    putch(buf[i]);                 // AM 里已有的输出单字符接口
  }

  return len;
}

#endif
