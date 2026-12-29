#ifndef ENGINE_MECHANICS_SKILL_AURA_H
#define ENGINE_MECHANICS_SKILL_AURA_H

#include "gba/types.h"
#include "engine_mechanics/skill_adjacency.h"

struct SkillAuraDelta
{
    s32 attack;
    s32 defense;
};

void SkillEvalAuraDelta(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillAuraEffect * auraEffects, s32 auraEffectCount,
    const struct SkillAdjacencyContext * beneficiary,
    const struct SkillAdjacencyNeighbor * neighbors, s32 neighborCount,
    u16 excludedDepId,
    struct SkillAuraDelta * out);

#endif
