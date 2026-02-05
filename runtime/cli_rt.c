#include "cli_rt.h"

cli_file cli_open(cli_string path) {
    char buf[512];
    size_t n = path.len < sizeof(buf) - 1 ? path.len : sizeof(buf) - 1;
    memcpy(buf, path.ptr, n);
    buf[n] = 0;

    cli_file f;
    f.fp = fopen(buf, "rb+");
    if (!f.fp) f.fp = fopen(buf, "wb+");
    return f;
}

void cli_close(cli_file f) {
    if (f.fp) fclose(f.fp);
}

cli_string cli_read(cli_file f) {
    fseek(f.fp, 0, SEEK_END);
    long size = ftell(f.fp);
    rewind(f.fp);

    char* buf = malloc(size + 1);
    fread(buf, 1, size, f.fp);
    buf[size] = 0;

    cli_string s;
    s.ptr = buf;
    s.len = size;
    return s;
}

void cli_write(cli_file f, cli_string s) {
    fwrite(s.ptr, 1, s.len, f.fp);
}

cli_string cli_cat(cli_string a, cli_string b) {
    char* buf = malloc(a.len + b.len + 1);
    memcpy(buf, a.ptr, a.len);
    memcpy(buf + a.len, b.ptr, b.len);
    buf[a.len + b.len] = 0;

    cli_string r;
    r.ptr = buf;
    r.len = a.len + b.len;
    return r;
}
