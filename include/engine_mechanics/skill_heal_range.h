#ifndef ENGINE_MECHANICS_SKILL_HEAL_RANGE_H
#define ENGINE_MECHANICS_SKILL_HEAL_RANGE_H

#include "gba/types.h"
#include "engine_mechanics/skill_condition.h"

s8 SkillHasHealRangeSkill(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 skillId, u16 charId, u16 classId);

s8 SkillHealRangeBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 skillId, u16 charId, u16 classId,
    u16 itemId,
    const u16 * eligibleItemIds, s32 eligibleItemCount);

s8 SkillComputeStaffRangeInterval(
    u8 encodedRange, s32 rangeBonus, s32 magBy2Range,
    s32 * outMinRange, s32 * outMaxRange);

struct SkillHealCandidate
{
    s32 x;
    s32 y;
    u16 unitId;
    s8 allied;
    s8 rescued;
    s32 curHp;
    s32 maxHp;
};

s8 SkillHealTargetEligible(struct SkillHealCandidate candidate, u16 subjectId);

s32 SkillCollectHealTarget(
    u16 * outUnitIds, s32 outCount, s32 outCapacity,
    struct SkillHealCandidate candidate, u16 subjectId,
    s32 originX, s32 originY, s32 minRange, s32 maxRange);

#endif
