#ifndef INC_3_3_UTILITY_H
#define INC_3_3_UTILITY_H

#define SWAP(type, a, b) do { \
    type _swap_temp = (a);    \
    (a) = (b);                \
    (b) = _swap_temp;         \
} while (0)

#endif //INC_3_3_UTILITY_H
