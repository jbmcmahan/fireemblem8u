#ifndef ENGINE_MECHANICS_SKILL_PHASE_START_H
#define ENGINE_MECHANICS_SKILL_PHASE_START_H

#include "gba/types.h"
#include "engine_mechanics/skill_condition.h"
#include "engine_mechanics/skill_roster.h"
#include "engine_mechanics/skill_phase.h"

enum SkillPhaseStartResult
{
    SKILL_PHASE_START_OK = 0,
    SKILL_PHASE_START_NO_EFFECT,
    SKILL_PHASE_START_INVALID_CATALOG,
    SKILL_PHASE_START_ROSTER_FAILED,
    SKILL_PHASE_START_RESOLUTION_FAILED,
    SKILL_PHASE_START_INVALID_RECIPIENT,
    SKILL_PHASE_START_NO_CAPACITY,
    SKILL_PHASE_START_APPLY_FAILED,
    SKILL_PHASE_START_INVALID_ARG,
};

struct SkillPhaseStartUnit
{
    u8 isValid;
    u8 faction;
    u8 state;
    s16 currentHp;
    s16 effectiveMaxHp;
};

typedef enum SkillRosterResult (*SkillPhaseStartRosterBuild)(void * context, u16 skillId, u8 activeFaction, struct SkillTargetCandidate * roster, s32 rosterCapacity, s32 * outRosterCount, u16 * owners, s32 ownerCapacity, s32 * outOwnerCount);
typedef void (*SkillPhaseStartUnitProbe)(u16 depId, struct SkillPhaseStartUnit * out, void * context);
typedef s8 (*SkillPhaseStartApplyCheck)(u16 depId, s16 delta, void * context);
typedef void (*SkillPhaseStartCommitHp)(u16 depId, s16 delta, void * context);

enum SkillPhaseStartResult SkillRunPhaseHealingWithPairAttacks(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillCritEffect * critEffects, s32 critEffectCount,
    const struct SkillPhaseEffect * phaseEffects, s32 phaseEffectCount,
    const struct SkillAdjacencyEffect * adjacencyEffects, s32 adjacencyEffectCount,
    const struct SkillIsolationEffect * isolationEffects, s32 isolationEffectCount,
    const struct SkillInitiatorEffect * initiatorEffects, s32 initiatorEffectCount,
    const struct SkillPairGuardEffect * guards, s32 guardCount,
    const struct SkillPairAttackEffect * attacks, s32 attackCount,
    const struct SkillAuraEffect * auraEffects, s32 auraEffectCount,
    u8 activeFaction,
    SkillPhaseStartRosterBuild rosterBuild, void * rosterBuildContext,
    SkillPhaseStartUnitProbe probe, void * probeContext,
    SkillPhaseStartApplyCheck applyCheck, void * applyContext,
    SkillPhaseStartCommitHp commitHp, void * commitContext,
    struct SkillTargetCandidate * roster, s32 rosterCapacity,
    u16 * owners, s32 ownerCapacity,
    struct SkillPhaseOffer * scratch, s32 scratchCapacity,
    struct SkillPhaseChange * changes, s32 changeCapacity,
    struct SkillPhaseChange * plan, s32 planCapacity);

enum SkillPhaseStartResult SkillRunPhaseHealing(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillCritEffect * critEffects, s32 critEffectCount,
    const struct SkillPhaseEffect * phaseEffects, s32 phaseEffectCount,
    const struct SkillAdjacencyEffect * adjacencyEffects, s32 adjacencyEffectCount,
    const struct SkillIsolationEffect * isolationEffects, s32 isolationEffectCount,
    const struct SkillInitiatorEffect * initiatorEffects, s32 initiatorEffectCount,
    const struct SkillPairGuardEffect * guards, s32 guardCount,
    const struct SkillAuraEffect * auraEffects, s32 auraEffectCount,
    u8 activeFaction,
    SkillPhaseStartRosterBuild rosterBuild, void * rosterBuildContext,
    SkillPhaseStartUnitProbe probe, void * probeContext,
    SkillPhaseStartApplyCheck applyCheck, void * applyContext,
    SkillPhaseStartCommitHp commitHp, void * commitContext,
    struct SkillTargetCandidate * roster, s32 rosterCapacity,
    u16 * owners, s32 ownerCapacity,
    struct SkillPhaseOffer * scratch, s32 scratchCapacity,
    struct SkillPhaseChange * changes, s32 changeCapacity,
    struct SkillPhaseChange * plan, s32 planCapacity);

s8 SkillPhaseStartHealAllowed(s16 delta, s8 unitValid, u8 faction, s8 excluded, s16 currentHp, s16 effectiveMaxHp, u8 activeFaction);

#endif
