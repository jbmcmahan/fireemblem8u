#include "engine_mechanics/skill_adjacency.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

static s32 SkillAdjacencyDistance(s16 x1, s16 y1, s16 x2, s16 y2)
{
    s32 dx = (s32)x1 - (s32)x2;
    s32 dy = (s32)y1 - (s32)y2;

    if (dx < 0)
        dx = -dx;
    if (dy < 0)
        dy = -dy;

    return dx + dy;
}

static s8 SkillAdjacencyNeighborIsAvailable(const struct SkillAdjacencyContext * ctx, const struct SkillAdjacencyNeighbor * neighbor)
{
    if (neighbor == NULL || ctx == NULL)
        return 0;
    if (!neighbor->isValid || neighbor->depId == 0 || neighbor->depId == ctx->depId)
        return 0;
    if (neighbor->x < 0 || neighbor->y < 0 || ctx->x < 0 || ctx->y < 0)
        return 0;
    if ((neighbor->state & SKILL_ROSTER_STATE_EXCLUDED) != 0)
        return 0;
    if (neighbor->faction != ctx->faction)
        return 0;
    if (SkillAdjacencyDistance(ctx->x, ctx->y, neighbor->x, neighbor->y) != 1)
        return 0;

    return 1;
}

s32 SkillEvalAdjacencyRawCritBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillAdjacencyEffect * adjacencyEffects, s32 adjacencyEffectCount,
    const struct SkillAdjacencyContext * ctx,
    const struct SkillAdjacencyNeighbor * neighbors, s32 neighborCount)
{
    u16 seen[SKILL_MAX_UNIQUE_IDS];
    u8 seenCount;
    s32 delta;
    s32 i;
    s32 j;
    s32 k;

    if (grants == NULL || defs == NULL || adjacencyEffects == NULL || ctx == NULL)
        return 0;
    if (!ctx->isValid || ctx->depId == 0 || ctx->charId == 0)
        return 0;
    if (grantCount < 0)
        grantCount = 0;
    if (defCount < 0)
        defCount = 0;
    if (adjacencyEffectCount < 0)
        adjacencyEffectCount = 0;
    if (neighborCount < 0)
        neighborCount = 0;
    if (neighbors == NULL && neighborCount > 0)
        return 0;

    delta = 0;
    seenCount = 0;

    for (i = 0; i < adjacencyEffectCount; i++)
    {
        const struct SkillAdjacencyEffect * effect = &adjacencyEffects[i];
        const struct SkillDef * def;
        s8 beneficiaryOwns;
        s8 qualifies;

        if (effect->skillId == 0 || effect->partnerCharId == 0 || effect->rawCritBonus <= 0)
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
        if (def == NULL || def->effectKind != SKILL_EFFECT_ADJACENCY_CRIT)
            continue;

        beneficiaryOwns = SkillUnitHasSkill(grants, grantCount, ctx->charId, ctx->classId, effect->skillId);
        qualifies = 0;

        for (k = 0; k < neighborCount; k++)
        {
            const struct SkillAdjacencyNeighbor * neighbor = &neighbors[k];

            if (!SkillAdjacencyNeighborIsAvailable(ctx, neighbor))
                continue;

            if (beneficiaryOwns && neighbor->charId == effect->partnerCharId)
            {
                qualifies = 1;
                break;
            }

            if (ctx->charId == effect->partnerCharId
                && SkillUnitHasSkill(grants, grantCount, neighbor->charId, neighbor->classId, effect->skillId))
            {
                qualifies = 1;
                break;
            }
        }

        if (qualifies)
            delta += effect->rawCritBonus;
    }

    return delta;
}
