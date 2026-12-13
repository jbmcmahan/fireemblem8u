#include "engine_mechanics/skill_condition.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

static s8 SkillConditionMet(const struct SkillDef * def, const struct SkillCritContext * ctx)
{
    switch (def->conditionKind)
    {
    case SKILL_COND_ALWAYS:
        return 1;

    case SKILL_COND_WOUNDED:
        return (ctx->currentHp > 0) && (ctx->currentHp < ctx->effectiveMaxHp);

    default:
        return 0;
    }
}

static void SkillTracePush(struct SkillTraceBuffer * trace, u8 kind, u16 skillId, s32 value)
{
    if (trace == NULL)
        return;

    if (trace->count < SKILL_TRACE_CAPACITY)
    {
        trace->events[trace->count].kind = kind;
        trace->events[trace->count].skillId = skillId;
        trace->events[trace->count].value = value;
        trace->count++;
    }
    else
    {
        trace->overflow = 1;
    }
}

static s8 SkillGrantSourceMatches(const struct SkillGrant * grant, const struct SkillCritContext * ctx)
{
    switch (grant->source)
    {
    case SKILL_GRANT_CHARACTER:
        return grant->ownerId == ctx->charId;

    case SKILL_GRANT_CLASS:
        return grant->ownerId == ctx->classId;

    default:
        return 0;
    }
}

s32 SkillEvalRawCritBonus(
    const struct SkillGrant * grants, u8 grantCount,
    const struct SkillDef * defs, u8 defCount,
    const struct SkillCritContext * ctx,
    struct SkillTraceBuffer * trace)
{
    const struct SkillGrant * scan;
    const struct SkillDef * def;
    struct SkillGrant seen[SKILL_MAX_UNIQUE_IDS];
    u8 seenCount;
    s32 delta;
    s32 i;
    s32 j;

    if (grants == NULL || defs == NULL || ctx == NULL)
        return 0;

    delta = 0;
    seenCount = 0;

    for (scan = grants; scan < grants + grantCount; scan++)
    {
        if (!SkillGrantSourceMatches(scan, ctx))
            continue;

        SkillTracePush(trace, SKILL_TRACE_GRANT_MATCH, scan->skillId, delta);

        def = NULL;
        for (j = 0; j < defCount; j++)
        {
            if (defs[j].skillId == scan->skillId)
            {
                def = &defs[j];
                break;
            }
        }

        if (def == NULL)
        {
            SkillTracePush(trace, SKILL_TRACE_INVALID_REF, scan->skillId, delta);
            continue;
        }

        if (seenCount >= SKILL_MAX_UNIQUE_IDS)
        {
            SkillTracePush(trace, SKILL_TRACE_DUPLICATE, scan->skillId, delta);
            continue;
        }

        for (i = 0; i < seenCount; i++)
        {
            if (seen[i].skillId == scan->skillId)
            {
                SkillTracePush(trace, SKILL_TRACE_DUPLICATE, scan->skillId, delta);
                break;
            }
        }

        if (i < seenCount)
            continue;

        seen[seenCount] = *scan;
        seenCount++;

        SkillTracePush(trace, SKILL_TRACE_CONDITION, scan->skillId, delta);
        if (!SkillConditionMet(def, ctx))
            continue;

        delta += def->rawCritBonus;
        SkillTracePush(trace, SKILL_TRACE_RAW_DELTA, scan->skillId, delta);
    }

    return delta;
}

s32 SkillEffectiveMaxHp(s32 battleMaxHp, s32 equippedWeaponBonus, s32 combatWeaponBonus)
{
    return battleMaxHp - equippedWeaponBonus + combatWeaponBonus;
}

enum SkillCatalogError SkillValidateCatalog(
    const struct SkillGrant * grants, u8 grantCount,
    const struct SkillDef * defs, s32 defCount)
{
    const struct SkillGrant * scan;
    s32 i;
    s32 j;

    if (defs == NULL || defCount <= 0)
    {
        if (grants == NULL || grantCount == 0)
            return SKILL_CATALOG_OK;

        return SKILL_CATALOG_BAD_REF;
    }

    if (grants != NULL && grantCount > 0)
    {
        for (scan = grants; scan < grants + grantCount; scan++)
        {
            for (j = 0; j < defCount; j++)
            {
                if (defs[j].skillId == scan->skillId)
                    break;
            }

            if (j == defCount)
                return SKILL_CATALOG_BAD_REF;
        }
    }

    for (i = 0; i < defCount; i++)
    {
        for (j = i + 1; j < defCount; j++)
        {
            if (defs[i].skillId == defs[j].skillId)
                return SKILL_CATALOG_DUP_DEF;
        }
    }

    return SKILL_CATALOG_OK;
}