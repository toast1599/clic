#ifndef CLI_RT_H
#define CLI_RT_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ================================
   Core Types
   ================================ */

typedef struct {
  const char *ptr;
  size_t len;
} cli_string;

#define CLI_STR(s) {(const char *){s}, sizeof(s) - 1}

typedef struct {
  FILE *fp;
} cli_file;

/* ================================
   String Helpers
   ================================ */

cli_string cli_make_string(const char *c_str);

static inline int cli_string_eq_c(cli_string s, const char *c_str) {
  size_t n = strlen(c_str);
  if (s.len != n)
    return 0;
  return memcmp(s.ptr, c_str, n) == 0;
}

static inline int cli_string_eq_s(cli_string a, cli_string b) {
  if (a.len != b.len)
    return 0;
  return memcmp(a.ptr, b.ptr, a.len) == 0;
}

#define cli_string_eq(a, b)                                                    \
  _Generic((b),                                                                \
      char *: cli_string_eq_c,                                                 \
      const char *: cli_string_eq_c,                                           \
      cli_string: cli_string_eq_s)(a, b)

/* ================================
   Runtime I/O API
   ================================ */

cli_file cli_open(cli_string path);
void cli_close(cli_file *f);

cli_string cli_read(cli_file *f);
cli_string cli_read_all(cli_file *f);
void cli_write(cli_file *f, cli_string s);

cli_string cli_cat(cli_string a, cli_string b);
cli_string cli_slice(cli_string s, size_t start, size_t len);
cli_string cli_unescape(cli_string s);

/* ================================
   Memory Management (Arena)
   ================================ */

void *cli_alloc(size_t sz);

/* ================================
   Builtin Output
   ================================ */

static inline void ps_s(cli_string s) { fwrite(s.ptr, 1, s.len, stdout); }
static inline void ps_i(int32_t i) { printf("%i", i); }
static inline void ps_c(int32_t c) { fputc(c, stdout); }
static inline void ps_l(long l) { printf("%ld", l); }
static inline void ps_sz(size_t sz) { printf("%zu", sz); }
static inline void ps_cs(const char *s) { fputs(s, stdout); }

// C11 Generic Selection for easy printing
#define ps(x)                                                                  \
  _Generic((x),                                                                \
      int32_t: ps_i,                                                           \
      cli_string: ps_s,                                                        \
      char *: ps_cs,                                                           \
      const char *: ps_cs,                                                     \
      long: ps_l,                                                              \
      unsigned long: ps_sz)(x)

#define pl(x)                                                                  \
  do {                                                                         \
    ps(x);                                                                     \
    fputc('\n', stdout);                                                       \
  } while (0)

/* ================================
   Character Helpers
   ================================ */

static inline int32_t cli_char_at(cli_string s, int32_t index) {
  if (index < 0 || (size_t)index >= s.len)
    return 0;
  return (uint8_t)s.ptr[index];
}

static inline cli_string cli_wrap_char(const char *s) {
  if (!s)
    return (cli_string){NULL, 0};
  return (cli_string){(char *)s, strlen(s)};
}

static inline int32_t is_digit(int32_t c) { return c >= '0' && c <= '9'; }
static inline int32_t is_alpha(int32_t c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}
static inline int32_t is_space(int32_t c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}
static inline int32_t is_alnum(int32_t c) { return is_alpha(c) || is_digit(c); }

#endif
