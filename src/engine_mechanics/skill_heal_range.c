#include "engine_mechanics/skill_heal_range.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

static s8 SkillHealRangeDefMatches(const struct SkillDef * defs, s32 defCount, u16 skillId)
{
    s32 i;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].skillId == skillId)
            return defs[i].effectKind == SKILL_EFFECT_HEAL_RANGE;
    }

    return 0;
}

static const struct SkillDef * SkillHealRangeFindDef(const struct SkillDef * defs, s32 defCount, u16 skillId)
{
    s32 i;

    if (defs == NULL)
        return NULL;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].skillId == skillId)
            return &defs[i];
    }

    return NULL;
}

s8 SkillHasHealRangeSkill(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 skillId, u16 charId, u16 classId)
{
    if (defs == NULL && defCount > 0)
        return 0;

    if (skillId == 0)
        return 0;

    if (!SkillHealRangeDefMatches(defs, defCount, skillId))
        return 0;

    return SkillUnitHasSkill(grants, grantCount, charId, classId, skillId);
}

s8 SkillHealRangeBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 skillId, u16 charId, u16 classId,
    u16 itemId,
    const u16 * eligibleItemIds, s32 eligibleItemCount)
{
    const struct SkillDef * def;
    s32 i;

    if (eligibleItemIds == NULL && eligibleItemCount > 0)
        return 0;

    if (!SkillHasHealRangeSkill(grants, grantCount, defs, defCount, skillId, charId, classId))
        return 0;

    def = SkillHealRangeFindDef(defs, defCount, skillId);
    if (def == NULL || def->rangeBonus <= 0)
        return 0;

    for (i = 0; i < eligibleItemCount; i++)
    {
        if (eligibleItemIds[i] == itemId)
            return def->rangeBonus;
    }

    return 0;
}

s8 SkillComputeStaffRangeInterval(
    u8 encodedRange, s32 rangeBonus, s32 magBy2Range,
    s32 * outMinRange, s32 * outMaxRange)
{
    s32 minRange;
    s32 rawMaxRange;
    s32 maxRange;

    if (outMinRange == NULL || outMaxRange == NULL)
        return 0;

    if (encodedRange == 0xFF)
    {
        *outMinRange = 15;
        *outMaxRange = 15;
        return 1;
    }

    minRange = (encodedRange >> 4) & 0xF;
    rawMaxRange = encodedRange & 0xF;

    if (rawMaxRange == 0)
        maxRange = magBy2Range + rangeBonus;
    else
        maxRange = rawMaxRange + rangeBonus;

    if (maxRange < minRange)
        maxRange = minRange;

    *outMinRange = minRange;
    *outMaxRange = maxRange;
    return 0;
}

s8 SkillHealTargetEligible(struct SkillHealCandidate candidate, u16 subjectId)
{
    if (candidate.unitId == subjectId)
        return 0;

    if (!candidate.allied)
        return 0;

    if (candidate.rescued)
        return 0;

    if (candidate.curHp >= candidate.maxHp)
        return 0;

    return 1;
}

s32 SkillCollectHealTarget(
    u16 * outUnitIds, s32 outCount, s32 outCapacity,
    struct SkillHealCandidate candidate, u16 subjectId,
    s32 originX, s32 originY, s32 minRange, s32 maxRange)
{
    s32 distance;
    s32 i;

    if (outUnitIds == NULL || outCapacity <= 0 || outCount < 0 || outCount >= outCapacity)
        return outCount;

    if (!SkillHealTargetEligible(candidate, subjectId))
        return outCount;

    distance = (originX > candidate.x ? originX - candidate.x : candidate.x - originX)
        + (originY > candidate.y ? originY - candidate.y : candidate.y - originY);

    if (distance < minRange || distance > maxRange)
        return outCount;

    for (i = 0; i < outCount; i++)
    {
        if (outUnitIds[i] == candidate.unitId)
            return outCount;
    }

    outUnitIds[outCount] = candidate.unitId;
    return outCount + 1;
}
