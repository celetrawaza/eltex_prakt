#ifndef INC_3_1_CHMOD_H
#define INC_3_1_CHMOD_H
#include "bitmap.h"

#define PERMS_COUNT 3
#define PERMS_NONE (bitmap)0
#define PERMS_READ (bitmap)4
#define PERMS_WRITE (bitmap)2
#define PERMS_EXECUTE (bitmap)1
#define PERMS_ALL (PERMS_READ | PERMS_WRITE | PERMS_EXECUTE)

#define ROLES_COUNT 3
#define ROLES_NONE (bitmap)0
#define ROLES_OWNER (bitmap)4
#define ROLES_GROUP (bitmap)2
#define ROLES_OTHER (bitmap)1
#define ROLES_ALL (ROLES_OWNER | ROLES_GROUP | ROLES_OTHER)

typedef struct Mode {
    bitmap owner;
    bitmap group;
    bitmap other;
} Mode;
#define MODE_NULL ((Mode){0,0,0});
#define perms_by_index(mode, pos) ((&(mode).owner)[pos])

char bit_to_role(bitmap bit);
bitmap role_to_bit(char role);
char bit_to_perm(bitmap bit);
bitmap perm_to_bit(char perm);

bitmap octal_to_perms(char octal);
char perms_to_octal(bitmap perms);

Mode mode_multiply(bitmap roles, bitmap perms);
Mode mode_invert(Mode mode);

enum Mode_operation {
    MODE_ADD, MODE_UNION,
    MODE_SUB,
    MODE_INTERSECTION,
};
Mode mode_operate(Mode mode1, enum Mode_operation operation, Mode mode2);
int mode_compare(Mode mode1, Mode mode2);

Mode universal_convert(char * mode_string);
Mode universal_operate(Mode mode, char * operation);

#endif //INC_3_1_CHMOD_H
