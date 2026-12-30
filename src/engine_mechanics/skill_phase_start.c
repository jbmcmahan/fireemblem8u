#include "engine_mechanics/skill_phase_start.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

static const struct SkillPhaseEffect * SkillPhaseStartNextEffect(const struct SkillPhaseEffect * phaseEffects, s32 phaseEffectCount, u16 greaterThan)
{
    const struct SkillPhaseEffect * best;
    s32 i;

    best = NULL;

    for (i = 0; i < phaseEffectCount; i++)
    {
        if (phaseEffects[i].skillId <= greaterThan)
            continue;

        if (best == NULL || phaseEffects[i].skillId < best->skillId)
            best = &phaseEffects[i];
    }

    return best;
}

static s8 SkillPhaseStartRecipientIsValid(const struct SkillPhaseStartUnit * unit, u8 activeFaction, s16 delta)
{
    if (unit == NULL || !unit->isValid)
        return 0;
    if (unit->faction != activeFaction)
        return 0;
    if (unit->state & SKILL_ROSTER_STATE_EXCLUDED)
        return 0;
    if (delta <= 0)
        return 0;
    if (unit->currentHp <= 0 || unit->effectiveMaxHp <= 0)
        return 0;
    if (unit->currentHp >= unit->effectiveMaxHp)
        return 0;
    if ((s32)unit->currentHp + (s32)delta > (s32)unit->effectiveMaxHp)
        return 0;

    return 1;
}

static s32 SkillPhaseStartPlannedDelta(const struct SkillPhaseChange * plan, s32 planCount, u16 depId)
{
    s32 i;

    for (i = 0; i < planCount; i++)
    {
        if (plan[i].depId == depId)
            return plan[i].delta;
    }

    return 0;
}

static s8 SkillPhaseStartChangeRangesOverlap(
    const struct SkillPhaseChange * first, s32 firstCapacity,
    const struct SkillPhaseChange * second, s32 secondCapacity)
{
    return SkillPhaseBuffersOverlap(
        first, firstCapacity, sizeof(struct SkillPhaseChange),
        second, secondCapacity, sizeof(struct SkillPhaseChange));
}

s8 SkillPhaseStartHealAllowed(s16 delta, s8 unitValid, u8 faction, s8 excluded, s16 currentHp, s16 effectiveMaxHp, u8 activeFaction)
{
    if (delta <= 0)
        return 0;
    if (!unitValid || excluded)
        return 0;
    if (faction != activeFaction)
        return 0;
    if (currentHp <= 0 || effectiveMaxHp <= 0)
        return 0;
    if (currentHp >= effectiveMaxHp)
        return 0;
    if ((s32)currentHp + (s32)delta > (s32)effectiveMaxHp)
        return 0;

    return 1;
}

static enum SkillPhaseStartResult SkillPhaseStartPlanAdd(struct SkillPhaseChange * plan, s32 * planCount, s32 planCapacity, u16 depId, s16 delta)
{
    s32 i;

    for (i = 0; i < *planCount; i++)
    {
        if (plan[i].depId != depId)
            continue;

        plan[i].delta = (s16)((s32)plan[i].delta + (s32)delta);
        return SKILL_PHASE_START_OK;
    }

    if (*planCount >= planCapacity)
        return SKILL_PHASE_START_NO_CAPACITY;

    plan[*planCount].depId = depId;
    plan[*planCount].delta = delta;
    (*planCount)++;

    return SKILL_PHASE_START_OK;
}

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
    struct SkillPhaseChange * plan, s32 planCapacity)
{
    u16 previousSkillId;
    const struct SkillPhaseEffect * effect;
    s32 planCount;
    enum SkillPhaseStartResult planResult;
    s32 i;

    if (phaseEffectCount < 0)
        return SKILL_PHASE_START_INVALID_CATALOG;
    if (phaseEffectCount == 0)
        return SKILL_PHASE_START_NO_EFFECT;
    if (phaseEffects == NULL)
        return SKILL_PHASE_START_INVALID_CATALOG;

    if (SkillValidateFullCatalogWithPairEffectsAndAura(
            grants, grantCount, defs, defCount,
            critEffects, critEffectCount,
            phaseEffects, phaseEffectCount,
            adjacencyEffects, adjacencyEffectCount,
            isolationEffects, isolationEffectCount,
            initiatorEffects, initiatorEffectCount,
            guards, guardCount,
            attacks, attackCount,
            auraEffects, auraEffectCount) != SKILL_CATALOG_OK)
        return SKILL_PHASE_START_INVALID_CATALOG;

    if (rosterCapacity < 0 || ownerCapacity < 0 || scratchCapacity < 0
        || changeCapacity < 0 || planCapacity < 0)
        return SKILL_PHASE_START_INVALID_ARG;

    if (roster == NULL && rosterCapacity > 0)
        return SKILL_PHASE_START_INVALID_ARG;
    if (owners == NULL && ownerCapacity > 0)
        return SKILL_PHASE_START_INVALID_ARG;
    if (scratch == NULL && scratchCapacity > 0)
        return SKILL_PHASE_START_INVALID_ARG;
    if (changes == NULL && changeCapacity > 0)
        return SKILL_PHASE_START_INVALID_ARG;
    if (plan == NULL && planCapacity > 0)
        return SKILL_PHASE_START_INVALID_ARG;

    if (SkillPhaseStartChangeRangesOverlap(changes, changeCapacity, plan, planCapacity))
        return SKILL_PHASE_START_INVALID_ARG;
    if (SkillPhaseBuffersOverlap(scratch, scratchCapacity, sizeof(*scratch), plan, planCapacity, sizeof(*plan)))
        return SKILL_PHASE_START_INVALID_ARG;
    if (SkillPhaseBuffersOverlap(roster, rosterCapacity, sizeof(*roster), plan, planCapacity, sizeof(*plan)))
        return SKILL_PHASE_START_INVALID_ARG;
    if (SkillPhaseBuffersOverlap(owners, ownerCapacity, sizeof(*owners), plan, planCapacity, sizeof(*plan)))
        return SKILL_PHASE_START_INVALID_ARG;

    if (rosterBuild == NULL || probe == NULL || applyCheck == NULL || commitHp == NULL)
        return SKILL_PHASE_START_ROSTER_FAILED;

    previousSkillId = 0;
    planCount = 0;

    while ((effect = SkillPhaseStartNextEffect(phaseEffects, phaseEffectCount, previousSkillId)) != NULL)
    {
        s32 rosterCount;
        s32 ownerCount;
        s32 changeCount;

        previousSkillId = effect->skillId;

        if (rosterBuild(rosterBuildContext, effect->skillId, activeFaction,
                        roster, rosterCapacity, &rosterCount,
                        owners, ownerCapacity, &ownerCount) != SKILL_ROSTER_OK)
            return SKILL_PHASE_START_ROSTER_FAILED;

        if (ownerCount <= 0 || rosterCount <= 0)
            continue;

        for (i = 0; i < rosterCount; i++)
        {
            roster[i].currentHp = (s16)((s32)roster[i].currentHp
                + SkillPhaseStartPlannedDelta(plan, planCount, roster[i].depId));
        }

        if (SkillResolvePhaseHealing(&effect->config, owners, ownerCount,
                                     roster, rosterCount,
                                     scratch, scratchCapacity,
                                     changes, changeCapacity, &changeCount) != SKILL_PHASE_OK)
            return SKILL_PHASE_START_RESOLUTION_FAILED;

        for (i = 0; i < changeCount; i++)
        {
            struct SkillPhaseStartUnit live;

            if (changes[i].depId == 0 || changes[i].delta <= 0)
                return SKILL_PHASE_START_INVALID_RECIPIENT;

            probe(changes[i].depId, &live, probeContext);
            if (!SkillPhaseStartRecipientIsValid(&live, activeFaction, changes[i].delta))
                return SKILL_PHASE_START_INVALID_RECIPIENT;
        }

        for (i = 0; i < changeCount; i++)
        {
            planResult = SkillPhaseStartPlanAdd(plan, &planCount, planCapacity,
                                                changes[i].depId, changes[i].delta);
            if (planResult != SKILL_PHASE_START_OK)
                return planResult;
        }
    }

    for (i = 0; i < planCount; i++)
    {
        if (plan[i].delta <= 0)
            return SKILL_PHASE_START_INVALID_RECIPIENT;

        if (!applyCheck(plan[i].depId, plan[i].delta, applyContext))
            return SKILL_PHASE_START_APPLY_FAILED;
    }

    for (i = 0; i < planCount; i++)
        commitHp(plan[i].depId, plan[i].delta, commitContext);

    return SKILL_PHASE_START_OK;
}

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
    struct SkillPhaseChange * plan, s32 planCapacity)
{
    return SkillRunPhaseHealingWithPairAttacks(
        grants, grantCount, defs, defCount, critEffects, critEffectCount,
        phaseEffects, phaseEffectCount, adjacencyEffects, adjacencyEffectCount,
        isolationEffects, isolationEffectCount, initiatorEffects, initiatorEffectCount,
        guards, guardCount, NULL, 0, auraEffects, auraEffectCount, activeFaction,
        rosterBuild, rosterBuildContext, probe, probeContext, applyCheck, applyContext,
        commitHp, commitContext, roster, rosterCapacity, owners, ownerCapacity,
        scratch, scratchCapacity, changes, changeCapacity, plan, planCapacity);
}
