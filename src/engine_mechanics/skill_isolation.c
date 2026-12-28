#include "engine_mechanics/skill_isolation.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

static s32 SkillIsolationDistance(s16 x1, s16 y1, s16 x2, s16 y2)
{
    s32 dx = (s32)x1 - (s32)x2;
    s32 dy = (s32)y1 - (s32)y2;

    if (dx < 0)
        dx = -dx;
    if (dy < 0)
        dy = -dy;

    return dx + dy;
}

static s8 SkillIsolationIsBlocked(
    const struct SkillIsolationContext * combatant,
    const struct SkillIsolationContext * other,
    const struct SkillIsolationNeighbor * neighbors, s32 neighborCount)
{
    s32 i;

    for (i = 0; i < neighborCount; i++)
    {
        const struct SkillIsolationNeighbor * neighbor = &neighbors[i];

        if (!neighbor->isValid || neighbor->depId == 0 || neighbor->depId == 0xFF)
            continue;
        if (neighbor->depId == combatant->depId || neighbor->depId == other->depId)
            continue;
        if (neighbor->x < 0 || neighbor->y < 0)
            continue;
        if ((neighbor->state & SKILL_ROSTER_STATE_EXCLUDED) != 0)
            continue;
        if (SkillIsolationDistance(combatant->x, combatant->y, neighbor->x, neighbor->y) == 1)
            return 1;
        if (SkillIsolationDistance(other->x, other->y, neighbor->x, neighbor->y) == 1)
            return 1;
    }

    return 0;
}

void SkillEvalIsolationDelta(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillIsolationEffect * isolationEffects, s32 isolationEffectCount,
    const struct SkillIsolationContext * combatant,
    const struct SkillIsolationContext * other,
    const struct SkillIsolationNeighbor * neighbors, s32 neighborCount,
    struct SkillIsolationDelta * outDelta)
{
    u16 seen[SKILL_MAX_UNIQUE_IDS];
    u8 seenCount;
    s32 i;
    s32 j;
    s8 blocked;

    if (outDelta != NULL)
    {
        outDelta->hitDelta = 0;
        outDelta->avoidDelta = 0;
    }

    if (grants == NULL || defs == NULL || isolationEffects == NULL || combatant == NULL || other == NULL || outDelta == NULL)
        return;
    if (!combatant->isValid || combatant->depId == 0 || combatant->depId == 0xFF || combatant->charId == 0 || combatant->x < 0 || combatant->y < 0)
        return;
    if ((combatant->state & SKILL_ROSTER_STATE_EXCLUDED) != 0)
        return;
    if (!other->isValid || other->depId == 0 || other->depId == 0xFF || other->charId == 0 || other->x < 0 || other->y < 0)
        return;
    if ((other->state & SKILL_ROSTER_STATE_EXCLUDED) != 0)
        return;
    if (other->depId == combatant->depId)
        return;
    if (other->x == combatant->x && other->y == combatant->y)
        return;
    if (grantCount < 0)
        grantCount = 0;
    if (defCount < 0)
        defCount = 0;
    if (isolationEffectCount < 0)
        isolationEffectCount = 0;
    if (neighborCount < 0)
        neighborCount = 0;
    if (neighbors == NULL && neighborCount > 0)
        return;

    blocked = SkillIsolationIsBlocked(combatant, other, neighbors, neighborCount);
    if (blocked)
        return;

    seenCount = 0;

    for (i = 0; i < isolationEffectCount; i++)
    {
        const struct SkillIsolationEffect * effect = &isolationEffects[i];
        const struct SkillDef * def;

        if (effect->skillId == 0 || effect->hitBonus == 0 || effect->avoidBonus == 0)
            continue;

        for (j = 0; j < seenCount; j++)
        {
            if (seen[j] == effect->skillId)
                break;
        }
        if (j < seenCount)
            continue;
        if (seenCount < SKILL_MAX_UNIQUE_IDS)
        {
            seen[seenCount] = effect->skillId;
            seenCount++;
        }

        def = NULL;
        for (j = 0; j < defCount; j++)
        {
            if (defs[j].skillId == effect->skillId)
            {
                def = &defs[j];
                break;
            }
        }
        if (def == NULL || def->effectKind != SKILL_EFFECT_ISOLATION)
            continue;

        if (!SkillUnitHasSkill(grants, grantCount, combatant->charId, combatant->classId, effect->skillId))
            continue;

        outDelta->hitDelta += effect->hitBonus;
        outDelta->avoidDelta += effect->avoidBonus;
    }
}
