#ifndef CLI_RT_H
#define CLI_RT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/* ================================
   Core Types
   ================================ */

typedef struct {
    const char* ptr;
    size_t len;
} cli_string;

typedef struct {
    FILE* fp;
} cli_file;

/* ================================
   String Helpers
   ================================ */

static inline cli_string cli_make_string(const char* c_str) {
    cli_string s;
    s.ptr = c_str;
    s.len = strlen(c_str);
    return s;
}

static inline int cli_string_eq(cli_string s, const char* c_str) {
    size_t n = strlen(c_str);
    if (s.len != n) return 0;
    return memcmp(s.ptr, c_str, n) == 0;
}

/* ================================
   Runtime I/O API
   ================================ */

cli_file   cli_open(cli_string path);
void       cli_close(cli_file f);

cli_string cli_read(cli_file f);
void       cli_write(cli_file f, cli_string s);

cli_string cli_cat(cli_string a, cli_string b);

/* ================================
   Builtin Output
   ================================ */

static inline void pl_s(cli_string s) {
    fwrite(s.ptr, 1, s.len, stdout);
    fputc('\n', stdout);
}

static inline int32_t cli_char_at(cli_string s, int32_t index) {
    if (index < 0 || (size_t)index >= s.len) return 0;
    return (int32_t)s.ptr[index];
}

#endif
