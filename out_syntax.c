#include <stdio.h>
#include <stdint.h>
#include "cli_rt.h"

int32_t test_if(int32_t n) {
    if( n == 0 );
 {
    pl_s( cli_make_string("Zero!"));
}

    return n ;
}

