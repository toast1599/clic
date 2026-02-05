#include <stdio.h>
#include <stdint.h>
#include "cli_rt.h"

int main() {
    cli_string name = cli_make_string("input.txt");
    cli_file in = cli_open ( name ) ;
    cli_string content = cli_read ( in ) ;
    pl_s(cli_make_string("File read successfully. Contents:"));
    pl_s(content );
    cli_close( in ) ;
    return 0 ;
}

