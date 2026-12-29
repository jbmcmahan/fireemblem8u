#include "engine_mechanics/skill_staff_range.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

s32 SkillStaffRangeAddInterval(
    struct SkillStaffRangeInterval * intervals, s32 count, s32 capacity,
    s32 minRange, s32 maxRange)
{
    s32 i;

    if (intervals == NULL || capacity <= 0 || count < 0 || count > capacity)
        return count;

    if (maxRange < minRange)
        return count;

    for (i = 0; i < count; )
    {
        if (intervals[i].minRange > maxRange || intervals[i].maxRange < minRange)
        {
            i++;
            continue;
        }

        if (intervals[i].minRange < minRange)
            minRange = intervals[i].minRange;
        if (intervals[i].maxRange > maxRange)
            maxRange = intervals[i].maxRange;

        intervals[i] = intervals[--count];
    }

    if (count == capacity)
        return count;

    intervals[count].minRange = minRange;
    intervals[count].maxRange = maxRange;
    return count + 1;
}
