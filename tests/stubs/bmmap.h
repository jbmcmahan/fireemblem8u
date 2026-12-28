#ifndef FE8U_HOST_STUB_BMMAP_H
#define FE8U_HOST_STUB_BMMAP_H

#include "global.h"

struct Vec2
{
    short x;
    short y;
};

extern struct Vec2 gBmMapSize;
extern u8 ** gBmMapUnit;
extern u8 ** gBmMapHidden;

enum
{
    HIDDEN_BIT_UNIT = (1 << 0),
    HIDDEN_BIT_TRAP = (1 << 1),
};

#endif
