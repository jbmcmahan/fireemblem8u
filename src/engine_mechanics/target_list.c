#include "engine_mechanics/target_list.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

s32 EngineTargetListAdd(
    struct SelectTarget * entries, s32 count, s32 capacity,
    s8 x, s8 y, s8 uid, s8 extra)
{
    if (entries == NULL || capacity <= 0 || count < 0 || count >= capacity)
        return count;

    entries[count].x = x;
    entries[count].y = y;
    entries[count].uid = uid;
    entries[count].extra = extra;
    return count + 1;
}
