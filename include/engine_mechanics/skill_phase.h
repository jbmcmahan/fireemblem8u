#ifndef ENGINE_MECHANICS_SKILL_PHASE_H
#define ENGINE_MECHANICS_SKILL_PHASE_H

#include "gba/types.h"
#include "engine_mechanics/skill_target.h"

#define SKILL_PHASE_MAX_UNITS 62

enum
{
    SKILL_PHASE_COMBINE_SUM,
    SKILL_PHASE_COMBINE_HIGHEST,
};

enum
{
    SKILL_PHASE_TARGET_SINGLE,
    SKILL_PHASE_TARGET_ALL_IN_RANGE,
};

enum
{
    SKILL_PHASE_HEAL_FLAT,
    SKILL_PHASE_HEAL_PERCENT_MAX,
};

struct SkillPhaseConfig
{
    s8 rangeMin;
    s8 rangeMax;
    u8 targetPolicy;
    u8 combinePolicy;
    s16 healAmount;
    u8 targetMode;
    u8 healMode;
    u8 healPercent;
};

struct SkillPhaseEffect
{
    u16 skillId;
    struct SkillPhaseConfig config;
};

struct SkillPhaseOffer
{
    u16 ownerDepId;
    u16 recipientDepId;
    s32 amount;
};

struct SkillPhaseChange
{
    u16 depId;
    s16 delta;
};

enum SkillPhaseResult
{
    SKILL_PHASE_OK = 0,
    SKILL_PHASE_INVALID_ARG,
    SKILL_PHASE_INVALID_CONFIG,
    SKILL_PHASE_OWNER_MISSING,
    SKILL_PHASE_ROSTER_CONFLICT,
    SKILL_PHASE_NO_CAPACITY,
};

enum SkillPhaseResult SkillResolvePhaseHealing(
    const struct SkillPhaseConfig * config,
    const u16 * ownerDepIds, s32 ownerCount,
    const struct SkillTargetCandidate * roster, s32 rosterCount,
    struct SkillPhaseOffer * scratch, s32 scratchCapacity,
    struct SkillPhaseChange * outChanges, s32 outCapacity,
    s32 * outCount);

s8 SkillPhaseConfigIsValid(const struct SkillPhaseConfig * config);

s8 SkillPhaseBuffersOverlap(
    const void * first, s32 firstCapacity, u32 firstElementSize,
    const void * second, s32 secondCapacity, u32 secondElementSize);

#endif
