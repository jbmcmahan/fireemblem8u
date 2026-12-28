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

s32 SkillEvalAdjacencyRawCritBonus(const struct SkillGrant * grants, s32 grantCount, const struct SkillDef * defs, s32 defCount, const struct SkillAdjacencyEffect * adjacencyEffects, s32 adjacencyEffectCount, const struct SkillAdjacencyContext * ctx, const struct SkillAdjacencyNeighbor * neighbors, s32 neighborCount);

#endif
