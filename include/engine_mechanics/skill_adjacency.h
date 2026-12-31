#ifndef ENGINE_MECHANICS_SKILL_ADJACENCY_H
#define ENGINE_MECHANICS_SKILL_ADJACENCY_H

#include "gba/types.h"
#include "engine_mechanics/skill_condition.h"
#include "engine_mechanics/skill_roster.h"

struct SkillAdjacencyContext
{
    u16 depId;
    u16 charId;
    u16 classId;
    s16 x;
    s16 y;
    u8 faction;
    u8 isValid;
};

struct SkillAdjacencyNeighbor
{
    u16 depId;
    u16 charId;
    u16 classId;
    s16 x;
    s16 y;
    u8 faction;
    u8 state;
    u8 isValid;
};

struct SkillAllyPosition
{
    u8 depId;
    s8 x;
    s8 y;
    u8 isFemale;
};

struct SkillAdjacencyBonuses
{
    s32 crit;
    s32 avoid;
    s32 hit;
};

void SkillEvalAdjacencyBonuses(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillAdjacencyEffect * adjacencyEffects, s32 adjacencyEffectCount,
    const struct SkillAdjacencyContext * ctx,
    const struct SkillAdjacencyNeighbor * neighbors, s32 neighborCount,
    struct SkillAdjacencyBonuses * out);

s8 SkillHasAdjacentAllyPair(u8 ownerId, s16 x, s16 y, u8 range, const struct SkillAllyPosition * allies, s32 count);
s8 SkillHasFemaleAllyPair(u8 ownerId, s16 x, s16 y, u8 range, const struct SkillAllyPosition * allies, s32 count);
s8 SkillHasMixedAllyPair(u8 ownerId, s16 x, s16 y, u8 range, const struct SkillAllyPosition * allies, s32 count);
s32 SkillEvalAdjacencyRawCritBonus(const struct SkillGrant * grants, s32 grantCount, const struct SkillDef * defs, s32 defCount, const struct SkillAdjacencyEffect * adjacencyEffects, s32 adjacencyEffectCount, const struct SkillAdjacencyContext * ctx, const struct SkillAdjacencyNeighbor * neighbors, s32 neighborCount);

#endif
