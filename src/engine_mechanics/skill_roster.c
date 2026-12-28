#include "engine_mechanics/skill_roster.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

static s8 SkillRosterIsEligible(const struct SkillRosterUnit * unit, u8 activeFaction)
{
    if (!unit->isValid || unit->depId == 0)
        return 0;

    if (unit->faction != activeFaction)
        return 0;

    if (unit->state & SKILL_ROSTER_STATE_EXCLUDED)
        return 0;

    if (unit->currentHp <= 0 || unit->effectiveMaxHp <= 0)
        return 0;

    return 1;
}

static s8 SkillRosterFieldsAgree(
    const struct SkillRosterUnit * a, const struct SkillRosterUnit * b)
{
    return a->charId == b->charId
        && a->classId == b->classId
        && a->x == b->x
        && a->y == b->y
        && a->currentHp == b->currentHp
        && a->effectiveMaxHp == b->effectiveMaxHp
        && a->faction == b->faction
        && a->state == b->state
        && a->isValid == b->isValid;
}

static s32 SkillRosterPreviousDepId(
    SkillRosterUnitFill fill, void * fillContext,
    s32 index, u16 depId, u8 activeFaction)
{
    struct SkillRosterUnit previous;
    s32 i;

    for (i = 0; i < index; i++)
    {
        fill(i, &previous, fillContext);
        if (previous.depId == depId && SkillRosterIsEligible(&previous, activeFaction))
            return i;
    }

    return -1;
}

static void SkillRosterSortRoster(struct SkillTargetCandidate * roster, s32 count)
{
    s32 i;
    s32 j;

    for (i = 1; i < count; i++)
    {
        struct SkillTargetCandidate key = roster[i];

        j = i - 1;
        while (j >= 0 && roster[j].depId > key.depId)
        {
            roster[j + 1] = roster[j];
            j--;
        }
        roster[j + 1] = key;
    }
}

static void SkillRosterSortOwners(u16 * owners, s32 count)
{
    s32 i;
    s32 j;

    for (i = 1; i < count; i++)
    {
        u16 key = owners[i];

        j = i - 1;
        while (j >= 0 && owners[j] > key)
        {
            owners[j + 1] = owners[j];
            j--;
        }
        owners[j + 1] = key;
    }
}

static void SkillRosterFillFromArray(
    s32 index, struct SkillRosterUnit * out, void * context)
{
    *out = ((const struct SkillRosterUnit *)context)[index];
}

enum SkillRosterResult SkillBuildRoster(
    const struct SkillRosterUnit * units, s32 unitCount,
    const struct SkillGrant * grants, s32 grantCount,
    u16 skillId, u8 activeFaction,
    struct SkillTargetCandidate * roster, s32 rosterCapacity, s32 * outRosterCount,
    u16 * owners, s32 ownerCapacity, s32 * outOwnerCount)
{
    if (outRosterCount != NULL)
        *outRosterCount = 0;
    if (outOwnerCount != NULL)
        *outOwnerCount = 0;

    if (units == NULL && unitCount > 0)
        return SKILL_ROSTER_INVALID_ARG;

    return SkillBuildRosterFromSource(
        SkillRosterFillFromArray, (void *)units, unitCount,
        grants, grantCount, skillId, activeFaction,
        roster, rosterCapacity, outRosterCount,
        owners, ownerCapacity, outOwnerCount);
}

enum SkillRosterResult SkillBuildRosterFromSource(
    SkillRosterUnitFill fill, void * fillContext, s32 unitCount,
    const struct SkillGrant * grants, s32 grantCount,
    u16 skillId, u8 activeFaction,
    struct SkillTargetCandidate * roster, s32 rosterCapacity, s32 * outRosterCount,
    u16 * owners, s32 ownerCapacity, s32 * outOwnerCount)
{
    struct SkillRosterUnit current;
    struct SkillRosterUnit previous;
    s32 rosterCount;
    s32 ownerCount;
    u16 highestDepId;
    s32 i;

    if (outRosterCount != NULL)
        *outRosterCount = 0;
    if (outOwnerCount != NULL)
        *outOwnerCount = 0;

    if (outRosterCount == NULL || outOwnerCount == NULL)
        return SKILL_ROSTER_INVALID_ARG;

    if (unitCount < 0 || grantCount < 0 || rosterCapacity < 0 || ownerCapacity < 0)
        return SKILL_ROSTER_INVALID_ARG;

    if (skillId == 0)
        return SKILL_ROSTER_INVALID_ARG;

    if (fill == NULL && unitCount > 0)
        return SKILL_ROSTER_INVALID_ARG;
    if (grants == NULL && grantCount > 0)
        return SKILL_ROSTER_INVALID_ARG;
    if (roster == NULL && rosterCapacity > 0)
        return SKILL_ROSTER_INVALID_ARG;
    if (owners == NULL && ownerCapacity > 0)
        return SKILL_ROSTER_INVALID_ARG;

    rosterCount = 0;
    ownerCount = 0;
    highestDepId = 0;

    for (i = 0; i < unitCount; i++)
    {
        s32 previousIndex;

        fill(i, &current, fillContext);
        if (!SkillRosterIsEligible(&current, activeFaction))
            continue;

        if (current.depId <= highestDepId)
        {
            previousIndex = SkillRosterPreviousDepId(fill, fillContext, i, current.depId, activeFaction);
            if (previousIndex >= 0)
            {
                fill(previousIndex, &previous, fillContext);
                if (!SkillRosterFieldsAgree(&current, &previous))
                    return SKILL_ROSTER_ROSTER_CONFLICT;
                continue;
            }
        }

        if (current.depId > highestDepId)
            highestDepId = current.depId;
        rosterCount++;

        if (SkillUnitHasSkill(grants, grantCount, current.charId, current.classId, skillId))
            ownerCount++;
    }

    if (rosterCount > rosterCapacity || ownerCount > ownerCapacity)
        return SKILL_ROSTER_NO_CAPACITY;

    rosterCount = 0;
    ownerCount = 0;

    for (i = 0; i < unitCount; i++)
    {
        s32 j;

        fill(i, &current, fillContext);
        if (!SkillRosterIsEligible(&current, activeFaction))
            continue;

        for (j = 0; j < rosterCount; j++)
        {
            if (roster[j].depId == current.depId)
                break;
        }
        if (j < rosterCount)
            continue;

        {
            struct SkillTargetCandidate row;

            row.depId = current.depId;
            row.x = current.x;
            row.y = current.y;
            row.currentHp = current.currentHp;
            if (row.currentHp > current.effectiveMaxHp)
                row.currentHp = current.effectiveMaxHp;
            row.effectiveMaxHp = current.effectiveMaxHp;
            row.excluded = SKILL_TARGET_EXCL_NONE;
            roster[rosterCount] = row;
        }
        rosterCount++;

        if (SkillUnitHasSkill(grants, grantCount, current.charId, current.classId, skillId))
        {
            for (j = 0; j < ownerCount; j++)
            {
                if (owners[j] == current.depId)
                    break;
            }
            if (j >= ownerCount)
            {
                owners[ownerCount] = current.depId;
                ownerCount++;
            }
        }
    }

    SkillRosterSortRoster(roster, rosterCount);
    SkillRosterSortOwners(owners, ownerCount);

    *outRosterCount = rosterCount;
    *outOwnerCount = ownerCount;
    return SKILL_ROSTER_OK;
}
