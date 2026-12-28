#ifndef FE8U_HOST_STUB_VARIABLES_H
#define FE8U_HOST_STUB_VARIABLES_H

#include "global.h"
#include "bmunit.h"
#include "bmmap.h"

extern u8 gGenericBuffer[0x2000];
extern struct Unit * gActiveUnit;
extern u8 gActiveUnitId;
extern struct Vec2 gActiveUnitMoveOrigin;

struct BmSt
{
    u8 gameStateBits;
};

extern struct BmSt gBmSt;

enum
{
    BM_FLAG_PREPSCREEN = (1 << 4),
    BM_FLAG_LINKARENA = (1 << 6),
};

struct PlaySt
{
    u8 faction;
    u8 chapterVisionRange;
};

extern struct PlaySt gPlaySt;

#endif
