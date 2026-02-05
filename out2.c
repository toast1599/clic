#include <stdio.h>
#include <stdint.h>

typedef struct {
    cli_string src;
    int32_t pos;
} Lexer;

int32_t is_digit(int32_t c) {
    if (c < 48 )  {
    return 0 ;
}

    if (c > 57 )  {
    return 0 ;
}

    return 1 ;
}

int main() {
    cli_string source = cli_make_string("123");
    int32_t l_pos = 0 ;
    int32_t current_char = cli_char_at ( source , l_pos ) ;
    if (is_digit ( current_char ) )  {
    pl_s(cli_make_string("Found a digit!"));
}

    l.pos = l.pos + 1 ;
    return 0 ;
}

