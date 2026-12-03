#include "chmod.h"

#include <ctype.h>
#include <stddef.h>
#include <string.h>

Mode mode_multiply(bitmap roles, bitmap perms) {
    Mode out = MODE_NULL;
    for (size_t rolepos = 0; rolepos < ROLES_COUNT; rolepos++) {
        if (!bitget(roles, rolepos)) continue;
        // need to reverse
        perms_by_index(out, ROLES_COUNT-1-rolepos) = perms;
    }
    return out;
}

Mode universal_convert(char *mode_string) {
    static const char PERM_FALSE = '-';
    Mode out = MODE_NULL;
    size_t pos = 0;
    // first try as number
    for (size_t rolepos = 0; rolepos < ROLES_COUNT; rolepos++) {
        if (mode_string[rolepos] == '\0' || !isdigit(mode_string[rolepos])) {
            goto as_letters;
        }
        perms_by_index(out, rolepos) = octal_to_perms(mode_string[rolepos]);
    }
    return out;
    as_letters:
        // okay basically non false
        for (size_t rolepos = 0; rolepos < ROLES_COUNT; rolepos++) {
            bitmap perms = PERMS_NONE;
            for (size_t permpos = PERMS_COUNT-1; permpos+1 > 0; permpos--) {
                if (mode_string[pos] == '\0') continue;
                if (mode_string[pos++] == PERM_FALSE) continue;
                perms |= 1<<permpos;
            }
            perms_by_index(out, rolepos) = perms;
        }
    return out;
}

Mode universal_operate(Mode mode, char *operation) {
    static const char * WHITELIST = "ugoa+-=rwx";
    bitmap roles = ROLES_NONE;
    bitmap perms = PERMS_NONE;
    // todo add octal edit
    operation = strpbrk(operation, WHITELIST);
    size_t span = strspn(operation, WHITELIST);
    size_t i = 0;
    for (; i < span; i++) {
        bitmap role = role_to_bit(operation[i]);
        if (role == ROLES_NONE) break;
        roles |= role;
    }
    if (i == 0) { // if no roles were specified
        roles = ROLES_ALL;
    }
    char change = operation[i++];
    for (; i < span; i++) {
        bitmap perm = perm_to_bit(operation[i]);
        if (perm == PERMS_NONE) break;
        perms |= perm;
    }
    Mode roles_mentioned = mode_multiply(roles, PERMS_ALL);
    switch (change) {
        case '+':
            mode = mode_operate(mode, MODE_ADD, mode_multiply(roles, perms));
            break;
        case '-':
            mode = mode_operate(mode, MODE_SUB, mode_multiply(roles, perms));
            break;
        case '=':
            // save only perms of other roles
            mode = mode_operate(mode, MODE_INTERSECTION, mode_invert(roles_mentioned));
            // add perms of mentioned roles
            mode = mode_operate(mode, MODE_ADD, mode_multiply(roles, perms));
            break;
        default:
            // todo consider reporting error
            break;
    }
    return mode;
}

static int perm_compare(bitmap perms1, bitmap perms2) {
    return (perms1 < perms2) ? -1 : (perms1 > perms2) ? 1 : 0;
}

int mode_compare(Mode mode1, Mode mode2) {
    for (size_t rolepos = 0; rolepos < ROLES_COUNT; rolepos++) {
        int res = perm_compare(perms_by_index(mode1, rolepos), perms_by_index(mode2, rolepos));
        if (res != 0) return res;
    }
    return 0;
}

Mode mode_invert(Mode mode) {
    for (size_t rolepos = 0; rolepos < ROLES_COUNT; rolepos++) {
        perms_by_index(mode, rolepos) = PERMS_ALL & ~perms_by_index(mode, rolepos);
    }
    return mode;
}

static Mode mode_intersection(Mode mode1, Mode mode2) {
    for (size_t rolepos = 0; rolepos < ROLES_COUNT; rolepos++) {
        perms_by_index(mode1, rolepos) &= perms_by_index(mode2, rolepos);
    }
    return mode1;
}

static Mode mode_union(Mode mode1, Mode mode2) {
    for (size_t rolepos = 0; rolepos < ROLES_COUNT; rolepos++) {
        perms_by_index(mode1, rolepos) |= perms_by_index(mode2, rolepos);
    }
    return mode1;
}

Mode mode_operate(Mode mode1, enum Mode_operation operation, Mode mode2) {
    if (operation == MODE_SUB) {
        mode2 = mode_invert(mode2);
        operation = MODE_INTERSECTION;
    }
    switch (operation) {
        case MODE_ADD:
        case MODE_UNION:
            mode1 = mode_union(mode1, mode2);
            break;
        case MODE_INTERSECTION:
            mode1 = mode_intersection(mode1, mode2);
            break;
        default:
            break;
    }
    return mode1;
}

bitmap octal_to_perms(char octal) {
    if (octal < '0' || octal > '7') return 0;
    return octal - '0';
}

char perms_to_octal(bitmap perms) {
    return '0' + perms;
}

char bit_to_role(bitmap bit) {
    switch (bit) {
        case ROLES_OWNER: return 'u'; break;
        case ROLES_GROUP: return 'g'; break;
        case ROLES_OTHER: return 'o'; break;
        case ROLES_ALL: return 'a'; break;
        default: return '\0';
    }
}

bitmap role_to_bit(char role) {
    switch (role) {
        case 'u': return ROLES_OWNER; break;
        case 'g': return ROLES_GROUP; break;
        case 'o': return ROLES_OTHER; break;
        case 'a': return ROLES_ALL; break;
        default: return 0;
    }
}

char bit_to_perm(bitmap bit) {
    switch (bit) {
        case PERMS_READ: return 'r'; break;
        case PERMS_WRITE: return 'w'; break;
        case PERMS_EXECUTE: return 'x'; break;
        default: return '\0';
    }
}

bitmap perm_to_bit(char perm) {
    switch (perm) {
        case 'r': return PERMS_READ; break;
        case 'w': return PERMS_WRITE; break;
        case 'x': return PERMS_EXECUTE; break;
        default: return '\0';
    }
}
