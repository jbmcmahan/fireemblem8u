#ifndef ENGINE_MECHANICS_SKILL_HEAL_RANGE_ITEMS_H
#define ENGINE_MECHANICS_SKILL_HEAL_RANGE_ITEMS_H

#include "gba/types.h"
#include "constants/items.h"

#define SKILL_HEAL_RANGE_ELIGIBLE_STAFF_COUNT 5

static const u16 gSkillHealRangeEligibleStaffIds[] =
{
    ITEM_STAFF_HEAL,
    ITEM_STAFF_MEND,
    ITEM_STAFF_RECOVER,
    ITEM_STAFF_PHYSIC,
    ITEM_STAFF_FORTIFY,
};

#endif
