#ifndef ENGINE_MECHANICS_SKILL_STAFF_RANGE_H
#define ENGINE_MECHANICS_SKILL_STAFF_RANGE_H

#include "gba/types.h"

struct SkillStaffRangeInterval
{
    s32 minRange;
    s32 maxRange;
};

s32 SkillStaffRangeAddInterval(
    struct SkillStaffRangeInterval * intervals, s32 count, s32 capacity,
    s32 minRange, s32 maxRange);

#endif
