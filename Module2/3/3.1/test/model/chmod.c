#include "model/chmod.h"

#include <assert.h>

#include "tests.h"

int test_convert_octal() {
    Mode mode = MODE_NULL;
    assert(0==mode_compare(universal_convert("777"), (Mode){7,7,7}));
    assert(0==mode_compare(universal_convert("000"), (Mode){0,0,0}));
    // x
    assert(0==mode_compare(universal_convert("001"), (Mode){0,0,1}));
    assert(0==mode_compare(universal_convert("010"), (Mode){0,1,0}));
    assert(0==mode_compare(universal_convert("100"), (Mode){1,0,0}));
    // w
    assert(0==mode_compare(universal_convert("002"), (Mode){0,0,2}));
    assert(0==mode_compare(universal_convert("020"), (Mode){0,2,0}));
    assert(0==mode_compare(universal_convert("200"), (Mode){2,0,0}));
    // r
    assert(0==mode_compare(universal_convert("004"), (Mode){0,0,4}));
    assert(0==mode_compare(universal_convert("040"), (Mode){0,4,0}));
    assert(0==mode_compare(universal_convert("400"), (Mode){4,0,0}));
    return 0;
}

int test_convert_letter() {
    Mode mode = MODE_NULL;
    assert(0==mode_compare(universal_convert("rwxrwxrwx"), (Mode){7,7,7}));
    assert(0==mode_compare(universal_convert("---------"), (Mode){0,0,0}));
    // x
    assert(0==mode_compare(universal_convert("--------x"), (Mode){0,0,1}));
    assert(0==mode_compare(universal_convert("-----x---"), (Mode){0,1,0}));
    assert(0==mode_compare(universal_convert("--x------"), (Mode){1,0,0}));
    // w
    assert(0==mode_compare(universal_convert("-------w-"), (Mode){0,0,2}));
    assert(0==mode_compare(universal_convert("----w----"), (Mode){0,2,0}));
    assert(0==mode_compare(universal_convert("-w-------"), (Mode){2,0,0}));
    // r
    assert(0==mode_compare(universal_convert("------r--"), (Mode){0,0,4}));
    assert(0==mode_compare(universal_convert("---r-----"), (Mode){0,4,0}));
    assert(0==mode_compare(universal_convert("r--------"), (Mode){4,0,0}));
    return 0;
}

int test_operate_add() {
    Mode mode = MODE_NULL;
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "ugo+rwx"), (Mode){7,7,7}));
    // single
    // x
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "o+x"), (Mode){0,0,1}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "g+x"), (Mode){0,1,0}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "u+x"), (Mode){1,0,0}));
    // w
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "o+w"), (Mode){0,0,2}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "g+w"), (Mode){0,2,0}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "u+w"), (Mode){2,0,0}));
    // r
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "o+r"), (Mode){0,0,4}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "g+r"), (Mode){0,4,0}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "u+r"), (Mode){4,0,0}));
    // double roles
    // x
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "go+x"), (Mode){0,1,1}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "ug+x"), (Mode){1,1,0}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "uo+x"), (Mode){1,0,1}));
    // w
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "go+w"), (Mode){0,2,2}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "ug+w"), (Mode){2,2,0}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "uo+w"), (Mode){2,0,2}));
    // r
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "go+r"), (Mode){0,4,4}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "ug+r"), (Mode){4,4,0}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "uo+r"), (Mode){4,0,4}));
    // triple roles
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "ugo+x"), (Mode){1,1,1}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "ugo+w"), (Mode){2,2,2}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "ugo+r"), (Mode){4,4,4}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "+x"), (Mode){1,1,1}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "+w"), (Mode){2,2,2}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "+r"), (Mode){4,4,4}));
    // double perms
    // u
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "u+wx"), (Mode){3,0,0}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "u+rx"), (Mode){5,0,0}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "u+rw"), (Mode){6,0,0}));
    // g
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "g+wx"), (Mode){0,3,0}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "g+rx"), (Mode){0,5,0}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "g+rw"), (Mode){0,6,0}));
    // o
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "o+wx"), (Mode){0,0,3}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "o+rx"), (Mode){0,0,5}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "o+rw"), (Mode){0,0,6}));
    // triple perms
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "u+rwx"), (Mode){7,0,0}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "g+rwx"), (Mode){0,7,0}));
    assert(0==mode_compare(universal_operate((Mode){0,0,0}, "o+rwx"), (Mode){0,0,7}));
    return 0;
}

int test_operate_sub() {
    Mode mode = MODE_NULL;
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "ugo-rwx"), (Mode){0,0,0}));
    // single
    // x
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "o-x"), (Mode){7,7,6}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "g-x"), (Mode){7,6,7}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "u-x"), (Mode){6,7,7}));
    // w
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "o-w"), (Mode){7,7,5}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "g-w"), (Mode){7,5,7}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "u-w"), (Mode){5,7,7}));
    // r
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "o-r"), (Mode){7,7,3}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "g-r"), (Mode){7,3,7}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "u-r"), (Mode){3,7,7}));
    // double roles
    // x
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "go-x"), (Mode){7,6,6}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "ug-x"), (Mode){6,6,7}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "uo-x"), (Mode){6,7,6}));
    // w
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "go-w"), (Mode){7,5,5}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "ug-w"), (Mode){5,5,7}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "uo-w"), (Mode){5,7,5}));
    // r
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "go-r"), (Mode){7,3,3}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "ug-r"), (Mode){3,3,7}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "uo-r"), (Mode){3,7,3}));
    // triple roles
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "ugo-x"), (Mode){6,6,6}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "ugo-w"), (Mode){5,5,5}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "ugo-r"), (Mode){3,3,3}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "-x"), (Mode){6,6,6}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "-w"), (Mode){5,5,5}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "-r"), (Mode){3,3,3}));
    // double perms
    // u
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "u-wx"), (Mode){4,7,7}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "u-rx"), (Mode){2,7,7}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "u-rw"), (Mode){1,7,7}));
    // g
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "g-wx"), (Mode){7,4,7}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "g-rx"), (Mode){7,2,7}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "g-rw"), (Mode){7,1,7}));
    // o
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "o-wx"), (Mode){7,7,4}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "o-rx"), (Mode){7,7,2}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "o-rw"), (Mode){7,7,1}));
    // triple perms
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "u-rwx"), (Mode){0,7,7}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "g-rwx"), (Mode){7,0,7}));
    assert(0==mode_compare(universal_operate((Mode){7,7,7}, "o-rwx"), (Mode){7,7,0}));
    return 0;
}

// int test_operate_set();
