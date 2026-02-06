#include "cli_rt.h"

/* ================================
   Arena Allocator
   ================================ */

typedef struct ArenaBlock {
  struct ArenaBlock *next;
  size_t capacity;
  size_t used;
  char data[];
} ArenaBlock;

static ArenaBlock *g_arena = NULL;
#define ARENA_CHUNK_SIZE (1024 * 1024) // 1MB chunks

void *cli_alloc(size_t sz) {
  // 8-byte alignment
  sz = (sz + 7) & ~7;

  if (!g_arena || g_arena->used + sz > g_arena->capacity) {
    size_t chunk = sz > ARENA_CHUNK_SIZE ? sz : ARENA_CHUNK_SIZE;
    ArenaBlock *b = malloc(sizeof(ArenaBlock) + chunk);
    b->capacity = chunk;
    b->used = 0;
    b->next = g_arena;
    g_arena = b;
  }

  void *ptr = &g_arena->data[g_arena->used];
  g_arena->used += sz;
  return ptr;
}

cli_string cli_make_string(const char *s) {
  size_t len = strlen(s);
  char *buf = cli_alloc(len + 1);
  memcpy(buf, s, len);
  buf[len] = 0;
  return (cli_string){buf, len};
}

cli_file cli_open(cli_string path) {
  char buf[512];
  size_t n = path.len < sizeof(buf) - 1 ? path.len : sizeof(buf) - 1;
  memcpy(buf, path.ptr, n);
  buf[n] = 0;

  cli_file f;
  f.fp = fopen(buf, "rb+");
  if (!f.fp)
    f.fp = fopen(buf, "wb+");
  return f;
}

void cli_close(cli_file *f) {
  if (f->fp)
    fclose(f->fp);
}

cli_string cli_read(cli_file *f) {
  fseek(f->fp, 0, SEEK_END);
  long size = ftell(f->fp);
  rewind(f->fp);

  char *buf = cli_alloc(size + 1);
  fread(buf, 1, size, f->fp);
  buf[size] = 0;

  return (cli_string){buf, (size_t)size};
}

cli_string cli_read_all(cli_file *f) {
  return cli_read(f); // Existing cli_read already does "all" conceptually
}

void cli_write(cli_file *f, cli_string s) { fwrite(s.ptr, 1, s.len, f->fp); }

cli_string cli_cat(cli_string a, cli_string b) {
  char *buf = cli_alloc(a.len + b.len + 1);
  memcpy(buf, a.ptr, a.len);
  memcpy(buf + a.len, b.ptr, b.len);
  buf[a.len + b.len] = 0;
  return (cli_string){buf, a.len + b.len};
}

cli_string cli_slice(cli_string s, size_t start, size_t len) {
  if (start >= s.len)
    return (cli_string){NULL, 0};
  if (start + len > s.len)
    len = s.len - start;

  char *buf = cli_alloc(len + 1);
  memcpy(buf, s.ptr + start, len);
  buf[len] = 0;
  return (cli_string){buf, len};
}

cli_string cli_unescape(cli_string s) {
  char *buf = cli_alloc(s.len + 1);
  size_t i = 0, p = 0;
  while (p < s.len) {
    if (s.ptr[p] == '\\' && p + 1 < s.len) {
      char next = s.ptr[p + 1];
      if (next == 'n')
        buf[i++] = '\n';
      else if (next == 'r')
        buf[i++] = '\r';
      else if (next == 't')
        buf[i++] = '\t';
      else if (next == '\"')
        buf[i++] = '\"';
      else if (next == '\\')
        buf[i++] = '\\';
      else
        buf[i++] = next;
      p += 2;
    } else {
      buf[i++] = s.ptr[p++];
    }
  }
  buf[i] = 0;
  return (cli_string){buf, i};
}
