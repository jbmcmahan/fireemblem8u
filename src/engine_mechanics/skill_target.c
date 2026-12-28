#include "engine_mechanics/skill_target.h"

#include "engine_mechanics/skill_condition.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

static s32 SkillTargetAbs(s32 value)
{
    return (value < 0) ? -value : value;
}

static s8 SkillTargetIsBetter(
    const struct SkillTargetConfig * config,
    const struct SkillTargetCandidate * cand,
    const struct SkillTargetCandidate * best)
{
    if (config->policy == SKILL_TARGET_POLICY_LOWEST_HP_FRACTION)
    {
        s32 candCross = (s32) cand->currentHp * best->effectiveMaxHp;
        s32 bestCross = (s32) best->currentHp * cand->effectiveMaxHp;

        if (candCross != bestCross)
            return candCross < bestCross;
    }
    else
    {
        s32 candMissing = (s32) cand->effectiveMaxHp - cand->currentHp;
        s32 bestMissing = (s32) best->effectiveMaxHp - best->currentHp;

        if (candMissing != bestMissing)
            return candMissing > bestMissing;
    }

    return cand->depId < best->depId;
}

s8 SkillTargetIsEligible(
    const struct SkillTargetConfig * config,
    const struct SkillTargetOwner * owner,
    const struct SkillTargetCandidate * cand)
{
    s32 distance;

    if (config == NULL || owner == NULL || cand == NULL)
        return 0;

    if (cand->depId == 0)
        return 0; // absence is not a recipient

    if (cand->excluded != SKILL_TARGET_EXCL_NONE)
        return 0;

    if (cand->depId == owner->depId)
        return 0; // identity is the deployment ID, never the character

    if (!SkillIsWounded(cand->currentHp, cand->effectiveMaxHp))
        return 0;

    distance = SkillTargetAbs((s32) cand->x - owner->x)
             + SkillTargetAbs((s32) cand->y - owner->y);

    return distance >= config->rangeMin && distance <= config->rangeMax;
}

enum SkillTargetResult SkillSelectTarget(
    const struct SkillTargetConfig * config,
    const struct SkillTargetOwner * owner,
    const struct SkillTargetCandidate * candidates,
    s32 candidateCount,
    u16 * outDepId)
{
    const struct SkillTargetCandidate * cand;
    s32 bestIndex;
    s32 i;

    if (config == NULL || owner == NULL || outDepId == NULL)
        return SKILL_TARGET_INVALID_ARG;

    if (candidateCount < 0)
        return SKILL_TARGET_INVALID_ARG;

    if (candidates == NULL && candidateCount > 0)
        return SKILL_TARGET_INVALID_ARG;

    if (owner->depId == 0)
        return SKILL_TARGET_INVALID_ARG;

    if (config->rangeMin < 0 || config->rangeMax < config->rangeMin)
        return SKILL_TARGET_INVALID_CONFIG;

    if (config->policy != SKILL_TARGET_POLICY_LOWEST_HP_FRACTION
        && config->policy != SKILL_TARGET_POLICY_MOST_MISSING_HP)
        return SKILL_TARGET_INVALID_CONFIG;

    bestIndex = -1;

    for (i = 0; i < candidateCount; i++)
    {
        cand = &candidates[i];

        if (!SkillTargetIsEligible(config, owner, cand))
            continue;

        if (bestIndex < 0
            || SkillTargetIsBetter(config, cand, &candidates[bestIndex]))
            bestIndex = i;
    }

    if (bestIndex < 0)
        return SKILL_TARGET_NONE;

    *outDepId = candidates[bestIndex].depId;
    return SKILL_TARGET_OK;
}
