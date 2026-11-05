#ifndef INC_3_1_BITMAP_H
#define INC_3_1_BITMAP_H

typedef unsigned char bitmap;

#define bitget(bits, pos) ((bits) & (1 << (pos)))

#endif //INC_3_1_BITMAP_H
