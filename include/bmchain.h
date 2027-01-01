#ifndef FE8U_BMCHAIN_H
#define FE8U_BMCHAIN_H

#include "gba/types.h"

struct BattleUnit;
struct BattleHit;

struct ChainAttackPlan
{
    u8 count; // Number of strikes. A Brave Assist helper can occupy two adjacent slots.
    u8 damage;
    u8 helpers[5];
};

void BuildChainAttackPlan(struct ChainAttackPlan * plan,
    const struct BattleUnit * actor, const struct BattleUnit * target,
    u16 config, s8 scripted);

s32 ResolveChainAttacks(const struct ChainAttackPlan * plan,
    struct BattleUnit * actor, struct BattleUnit * target,
    struct BattleHit * hits, s32 capacity, s8 simulate, s8 (*roll)(int));

#endif
