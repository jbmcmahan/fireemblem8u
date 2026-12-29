#ifndef ENGINE_MECHANICS_TARGET_LIST_H
#define ENGINE_MECHANICS_TARGET_LIST_H

#include "gba/types.h"

struct SelectTarget
{
    /* 00 */ s8 x, y;
    /* 02 */ s8 uid;
    /* 03 */ s8 extra;

    /* 04 */ struct SelectTarget* next;
    /* 08 */ struct SelectTarget* prev;
};

s32 EngineTargetListAdd(
    struct SelectTarget * entries, s32 count, s32 capacity,
    s8 x, s8 y, s8 uid, s8 extra);

#endif
