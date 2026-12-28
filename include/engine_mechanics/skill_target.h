#ifndef ENGINE_MECHANICS_SKILL_TARGET_H
#define ENGINE_MECHANICS_SKILL_TARGET_H

#include "gba/types.h"

enum
{
    SKILL_TARGET_EXCL_NONE = 0,
    SKILL_TARGET_EXCL_ENEMY = 1 << 0,
    SKILL_TARGET_EXCL_CARRIED = 1 << 1,
    SKILL_TARGET_EXCL_UNAVAILABLE = 1 << 2,
};

struct SkillTargetOwner
{
    u16 depId;
    s16 x;
    s16 y;
};

struct SkillTargetCandidate
{
    u16 depId;
    s16 x;
    s16 y;
    s16 currentHp;
    s16 effectiveMaxHp;
    u8 excluded;
};

enum
{
    SKILL_TARGET_POLICY_LOWEST_HP_FRACTION,
    SKILL_TARGET_POLICY_MOST_MISSING_HP,
};

struct SkillTargetConfig
{
    s8 rangeMin;
    s8 rangeMax;
    u8 policy;
};

enum SkillTargetResult
{
    SKILL_TARGET_OK = 0,
    SKILL_TARGET_NONE,
    SKILL_TARGET_INVALID_ARG,
    SKILL_TARGET_INVALID_CONFIG,
};

s8 SkillTargetIsEligible(
    const struct SkillTargetConfig * config,
    const struct SkillTargetOwner * owner,
    const struct SkillTargetCandidate * cand);

enum SkillTargetResult SkillSelectTarget(
    const struct SkillTargetConfig * config,
    const struct SkillTargetOwner * owner,
    const struct SkillTargetCandidate * candidates,
    s32 candidateCount,
    u16 * outDepId);

#endif
