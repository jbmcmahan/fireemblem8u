#include "engine_mechanics/skill_phase.h"
#include "engine_mechanics/skill_target.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

s8 SkillPhaseConfigIsValid(const struct SkillPhaseConfig * config)
{
    if (config == NULL)
        return 0;
    if (config->rangeMin < 0 || config->rangeMax < config->rangeMin)
        return 0;
    if (config->targetPolicy != SKILL_TARGET_POLICY_LOWEST_HP_FRACTION
        && config->targetPolicy != SKILL_TARGET_POLICY_MOST_MISSING_HP)
        return 0;
    if (config->combinePolicy != SKILL_PHASE_COMBINE_SUM
        && config->combinePolicy != SKILL_PHASE_COMBINE_HIGHEST)
        return 0;
    if (config->targetMode != SKILL_PHASE_TARGET_SINGLE
        && config->targetMode != SKILL_PHASE_TARGET_ALL_IN_RANGE)
        return 0;
    if (config->healMode != SKILL_PHASE_HEAL_FLAT
        && config->healMode != SKILL_PHASE_HEAL_PERCENT_MAX)
        return 0;
    if (config->healMode == SKILL_PHASE_HEAL_FLAT && config->healAmount <= 0)
        return 0;
    if (config->healMode == SKILL_PHASE_HEAL_PERCENT_MAX
        && (config->healPercent == 0 || config->healPercent > 100))
        return 0;

    return 1;
}

s8 SkillPhaseBuffersOverlap(
    const void * first, s32 firstCapacity, u32 firstElementSize,
    const void * second, s32 secondCapacity, u32 secondElementSize)
{
    uintptr_t firstAddress;
    uintptr_t secondAddress;
    uintptr_t leadingAddress;
    uintptr_t followingAddress;
    uintptr_t leadingCapacity;
    uintptr_t leadingElementSize;
    uintptr_t distance;

    if (first == NULL || second == NULL)
        return 0;
    if (firstCapacity <= 0 || secondCapacity <= 0)
        return 0;
    if (firstElementSize == 0 || secondElementSize == 0)
        return 0;

    firstAddress = (uintptr_t)first;
    secondAddress = (uintptr_t)second;

    if (firstAddress == secondAddress)
        return 1;

    if (firstAddress < secondAddress)
    {
        leadingAddress = firstAddress;
        followingAddress = secondAddress;
        leadingCapacity = (uintptr_t)firstCapacity;
        leadingElementSize = (uintptr_t)firstElementSize;
    }
    else
    {
        leadingAddress = secondAddress;
        followingAddress = firstAddress;
        leadingCapacity = (uintptr_t)secondCapacity;
        leadingElementSize = (uintptr_t)secondElementSize;
    }

    distance = followingAddress - leadingAddress;

    if (leadingCapacity > UINTPTR_MAX / leadingElementSize)
        return 1;

    return distance < leadingCapacity * leadingElementSize;
}

s32 SkillPhaseCombineAmount(s32 running, s32 incoming, u8 combinePolicy)
{
    if (combinePolicy == SKILL_PHASE_COMBINE_HIGHEST)
        return (running > incoming) ? running : incoming;
    return running + incoming;
}

static s8 SkillPhaseRowsAgree(
    const struct SkillTargetCandidate * a,
    const struct SkillTargetCandidate * b)
{
    return a->x == b->x
        && a->y == b->y
        && a->currentHp == b->currentHp
        && a->effectiveMaxHp == b->effectiveMaxHp
        && a->excluded == b->excluded;
}

static enum SkillPhaseResult SkillPhaseValidateRoster(
    const struct SkillTargetCandidate * roster,
    s32 rosterCount)
{
    s32 i;
    s32 j;

    for (i = 0; i < rosterCount; i++)
    {
        if (roster[i].depId == 0)
            continue;

        for (j = 0; j < i; j++)
        {
            if (roster[j].depId == roster[i].depId
                && !SkillPhaseRowsAgree(&roster[i], &roster[j]))
                return SKILL_PHASE_ROSTER_CONFLICT;
        }
    }

    return SKILL_PHASE_OK;
}

static const struct SkillTargetCandidate * SkillPhaseRosterFind(
    const struct SkillTargetCandidate * roster,
    s32 rosterCount,
    u16 depId)
{
    s32 i;

    for (i = 0; i < rosterCount; i++)
    {
        if (roster[i].depId == depId)
            return &roster[i];
    }

    return NULL;
}

static s32 SkillPhaseHealOfferAmount(
    const struct SkillPhaseConfig * config,
    const struct SkillTargetCandidate * recipient)
{
    if (config->healMode == SKILL_PHASE_HEAL_PERCENT_MAX)
        return ((s32) recipient->effectiveMaxHp * (s32) config->healPercent) / 100;

    return (s32) config->healAmount;
}

static s32 SkillPhaseOwnersInRange(
    const struct SkillTargetConfig * view,
    const struct SkillTargetCandidate * const * ownerRows,
    s32 ownerSlots,
    const struct SkillTargetCandidate * recipient)
{
    s32 inRange;
    s32 i;

    inRange = 0;

    for (i = 0; i < ownerSlots; i++)
    {
        struct SkillTargetOwner owner;

        owner.depId = ownerRows[i]->depId;
        owner.x = ownerRows[i]->x;
        owner.y = ownerRows[i]->y;

        if (SkillTargetIsEligible(view, &owner, recipient))
            inRange++;
    }

    return inRange;
}

static s8 SkillPhaseRosterIsDuplicate(
    const struct SkillTargetCandidate * roster,
    s32 index)
{
    s32 i;

    for (i = 0; i < index; i++)
    {
        if (roster[i].depId == roster[index].depId)
            return 1;
    }

    return 0;
}

static s32 SkillPhaseFoldOfferAmount(
    const struct SkillPhaseConfig * config,
    s32 base,
    s32 offers)
{
    s32 amount;
    s32 i;

    amount = base;

    for (i = 1; i < offers; i++)
    {
        amount = SkillPhaseCombineAmount(amount, base, config->combinePolicy);
        if (amount > 32767)
            amount = 32767;
    }

    return amount;
}

static void SkillPhaseSortChanges(struct SkillPhaseChange * rows, s32 count)
{
    s32 i;
    s32 j;

    for (i = 1; i < count; i++)
    {
        struct SkillPhaseChange key = rows[i];

        j = i - 1;
        while (j >= 0 && rows[j].depId > key.depId)
        {
            rows[j + 1] = rows[j];
            j--;
        }
        rows[j + 1] = key;
    }
}

static enum SkillPhaseResult SkillResolveAllTargetHealing(
    const struct SkillPhaseConfig * config,
    const struct SkillTargetConfig * view,
    const struct SkillPhaseOffer * owners,
    s32 ownerSlots,
    const struct SkillTargetCandidate * roster,
    s32 rosterCount,
    struct SkillPhaseChange * outChanges,
    s32 outCapacity,
    s32 * outCount)
{
    const struct SkillTargetCandidate * ownerRows[SKILL_PHASE_MAX_UNITS];
    s32 recipientCount;
    s32 changeCount;
    s32 i;

    if (ownerSlots > SKILL_PHASE_MAX_UNITS)
        return SKILL_PHASE_NO_CAPACITY;

    for (i = 0; i < ownerSlots; i++)
    {
        ownerRows[i] = SkillPhaseRosterFind(roster, rosterCount, owners[i].ownerDepId);
        if (ownerRows[i] == NULL)
            return SKILL_PHASE_OWNER_MISSING;
    }

    recipientCount = 0;

    for (i = 0; i < rosterCount; i++)
    {
        s32 offers;

        if (SkillPhaseRosterIsDuplicate(roster, i))
            continue;

        offers = SkillPhaseOwnersInRange(view, ownerRows, ownerSlots, &roster[i]);
        if (offers == 0)
            continue;

        if (SkillPhaseHealOfferAmount(config, &roster[i]) <= 0)
            continue;

        recipientCount++;
    }

    if (recipientCount > outCapacity)
        return SKILL_PHASE_NO_CAPACITY;

    changeCount = 0;

    for (i = 0; i < rosterCount; i++)
    {
        s32 base;
        s32 offers;
        s32 amount;

        if (SkillPhaseRosterIsDuplicate(roster, i))
            continue;

        offers = SkillPhaseOwnersInRange(view, ownerRows, ownerSlots, &roster[i]);
        if (offers == 0)
            continue;

        base = SkillPhaseHealOfferAmount(config, &roster[i]);
        if (base <= 0)
            continue;

        amount = SkillPhaseFoldOfferAmount(config, base, offers);

        outChanges[changeCount].depId = roster[i].depId;
        outChanges[changeCount].delta = (s16) amount;
        changeCount++;
    }

    SkillPhaseSortChanges(outChanges, changeCount);

    for (i = 0; i < changeCount; i++)
    {
        const struct SkillTargetCandidate * row;
        s32 missing;

        row = SkillPhaseRosterFind(roster, rosterCount, outChanges[i].depId);
        if (row == NULL)
            return SKILL_PHASE_ROSTER_CONFLICT;

        missing = (s32) row->effectiveMaxHp - (s32) row->currentHp;
        if (outChanges[i].delta > missing)
            outChanges[i].delta = (s16) missing;
    }

    *outCount = changeCount;

    return SKILL_PHASE_OK;
}

enum SkillPhaseResult SkillResolvePhaseHealing(
    const struct SkillPhaseConfig * config,
    const u16 * ownerDepIds, s32 ownerCount,
    const struct SkillTargetCandidate * roster, s32 rosterCount,
    struct SkillPhaseOffer * scratch, s32 scratchCapacity,
    struct SkillPhaseChange * outChanges, s32 outCapacity,
    s32 * outCount)
{
    struct SkillTargetConfig view;
    s32 ownerSlots;
    s32 offerCount;
    s32 combinedCount;
    s32 i;
    s32 j;

    if (outCount == NULL)
        return SKILL_PHASE_INVALID_ARG;
    *outCount = 0;

    if (config == NULL
        || ownerCount < 0 || rosterCount < 0
        || scratchCapacity < 0 || outCapacity < 0)
        return SKILL_PHASE_INVALID_ARG;

    if (ownerDepIds == NULL && ownerCount > 0)
        return SKILL_PHASE_INVALID_ARG;
    if (roster == NULL && rosterCount > 0)
        return SKILL_PHASE_INVALID_ARG;
    if (scratch == NULL && ownerCount > 0)
        return SKILL_PHASE_INVALID_ARG;
    if (outChanges == NULL && outCapacity > 0)
        return SKILL_PHASE_INVALID_ARG;

    if (SkillPhaseBuffersOverlap(scratch, scratchCapacity, sizeof(struct SkillPhaseOffer),
                                 outChanges, outCapacity, sizeof(struct SkillPhaseChange)))
        return SKILL_PHASE_INVALID_ARG;

    if (!SkillPhaseConfigIsValid(config))
        return SKILL_PHASE_INVALID_CONFIG;

    for (i = 0; i < ownerCount; i++)
    {
        if (ownerDepIds[i] == 0)
            return SKILL_PHASE_INVALID_ARG;
    }

    if (SkillPhaseValidateRoster(roster, rosterCount) != SKILL_PHASE_OK)
        return SKILL_PHASE_ROSTER_CONFLICT;

    view.rangeMin = config->rangeMin;
    view.rangeMax = config->rangeMax;
    view.policy = config->targetPolicy;

    ownerSlots = 0;

    for (i = 0; i < ownerCount; i++)
    {
        s8 known = 0;

        for (j = 0; j < ownerSlots; j++)
        {
            if (scratch[j].ownerDepId == ownerDepIds[i])
            {
                known = 1;
                break;
            }
        }

        if (known)
            continue;

        if (ownerSlots >= scratchCapacity)
            return SKILL_PHASE_NO_CAPACITY;

        scratch[ownerSlots].ownerDepId = ownerDepIds[i];
        scratch[ownerSlots].recipientDepId = 0;
        scratch[ownerSlots].amount = config->healAmount;
        ownerSlots++;
    }

    if (config->targetMode == SKILL_PHASE_TARGET_ALL_IN_RANGE)
        return SkillResolveAllTargetHealing(config, &view, scratch, ownerSlots,
                                            roster, rosterCount,
                                            outChanges, outCapacity, outCount);

    for (i = 0; i < ownerSlots; i++)
    {
        const struct SkillTargetCandidate * row;
        struct SkillTargetOwner owner;
        enum SkillTargetResult selected;

        row = SkillPhaseRosterFind(roster, rosterCount, scratch[i].ownerDepId);
        if (row == NULL)
            return SKILL_PHASE_OWNER_MISSING;

        owner.depId = row->depId;
        owner.x = row->x;
        owner.y = row->y;

        selected = SkillSelectTarget(&view, &owner, roster, rosterCount,
                                     &scratch[i].recipientDepId);
        if (selected == SKILL_TARGET_INVALID_ARG)
            return SKILL_PHASE_INVALID_ARG;
        if (selected != SKILL_TARGET_OK && selected != SKILL_TARGET_NONE)
            return SKILL_PHASE_INVALID_CONFIG;

        if (selected == SKILL_TARGET_OK
            && config->healMode == SKILL_PHASE_HEAL_PERCENT_MAX)
        {
            const struct SkillTargetCandidate * patient;

            patient = SkillPhaseRosterFind(roster, rosterCount,
                                           scratch[i].recipientDepId);
            if (patient == NULL)
                return SKILL_PHASE_ROSTER_CONFLICT;

            scratch[i].amount = SkillPhaseHealOfferAmount(config, patient);
            if (scratch[i].amount <= 0)
                scratch[i].recipientDepId = 0;
        }
    }

    offerCount = 0;

    for (i = 0; i < ownerSlots; i++)
    {
        if (scratch[i].recipientDepId == 0)
            continue;

        if (offerCount != i)
            scratch[offerCount] = scratch[i];
        offerCount++;
    }

    for (i = 1; i < offerCount; i++)
    {
        struct SkillPhaseOffer key = scratch[i];
        j = i - 1;

        while (j >= 0 && scratch[j].recipientDepId > key.recipientDepId)
        {
            scratch[j + 1] = scratch[j];
            j--;
        }
        scratch[j + 1] = key;
    }

    combinedCount = 0;

    for (i = 0; i < offerCount; i++)
    {
        if (combinedCount > 0
            && scratch[combinedCount - 1].recipientDepId == scratch[i].recipientDepId)
        {
            scratch[combinedCount - 1].amount = SkillPhaseCombineAmount(
                scratch[combinedCount - 1].amount,
                scratch[i].amount,
                config->combinePolicy);
            continue;
        }

        scratch[combinedCount] = scratch[i];
        combinedCount++;
    }

    if (combinedCount > outCapacity)
        return SKILL_PHASE_NO_CAPACITY;

    for (i = 0; i < combinedCount; i++)
    {
        const struct SkillTargetCandidate * row;
        s32 missing;

        row = SkillPhaseRosterFind(roster, rosterCount,
                                   scratch[i].recipientDepId);
        if (row == NULL)
            return SKILL_PHASE_ROSTER_CONFLICT;

        missing = (s32) row->effectiveMaxHp - (s32) row->currentHp;
        if (scratch[i].amount > missing)
            scratch[i].amount = missing;
    }

    for (i = 0; i < combinedCount; i++)
    {
        outChanges[i].depId = scratch[i].recipientDepId;
        outChanges[i].delta = (s16) scratch[i].amount;
    }
    *outCount = combinedCount;

    return SKILL_PHASE_OK;
}
