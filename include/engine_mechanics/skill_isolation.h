#ifndef ENGINE_MECHANICS_SKILL_ISOLATION_H
#define ENGINE_MECHANICS_SKILL_ISOLATION_H

#include "gba/types.h"
#include "engine_mechanics/skill_condition.h"
#include "engine_mechanics/skill_roster.h"

struct SkillIsolationContext
{
    u16 depId;
    u16 charId;
    u16 classId;
    s16 x;
    s16 y;
    u8 state;
    u8 isValid;
};

struct SkillIsolationNeighbor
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

struct SkillIsolationDelta
{
    s32 hitDelta;
    s32 avoidDelta;
};

void SkillEvalIsolationDelta(const struct SkillGrant * grants, s32 grantCount, const struct SkillDef * defs, s32 defCount, const struct SkillIsolationEffect * isolationEffects, s32 isolationEffectCount, const struct SkillIsolationContext * combatant, const struct SkillIsolationContext * other, const struct SkillIsolationNeighbor * neighbors, s32 neighborCount, struct SkillIsolationDelta * outDelta);

#endif
