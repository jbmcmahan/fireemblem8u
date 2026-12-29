#include "engine_mechanics/skill_aura.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

static s32 SkillAuraDistance(s16 x1, s16 y1, s16 x2, s16 y2)
{
    s32 dx = (s32)x1 - (s32)x2;
    s32 dy = (s32)y1 - (s32)y2;

    if (dx < 0)
        dx = -dx;
    if (dy < 0)
        dy = -dy;

    return dx + dy;
}

static s8 SkillAuraNeighborAvailable(const struct SkillAdjacencyContext * beneficiary,
    const struct SkillAdjacencyNeighbor * neighbor, u16 excludedDepId)
{
    if (neighbor == NULL || beneficiary == NULL)
        return 0;
    if (!neighbor->isValid || !beneficiary->isValid)
        return 0;
    if (neighbor->depId == 0 || neighbor->depId == 0xFF
        || neighbor->depId == beneficiary->depId || neighbor->depId == excludedDepId)
        return 0;
    if (beneficiary->depId == 0 || beneficiary->depId == 0xFF)
        return 0;
    if (neighbor->x < 0 || neighbor->y < 0 || beneficiary->x < 0 || beneficiary->y < 0)
        return 0;
    if ((neighbor->state & SKILL_ROSTER_STATE_EXCLUDED) != 0)
        return 0;
    if (neighbor->faction != beneficiary->faction)
        return 0;
    if (SkillAuraDistance(beneficiary->x, beneficiary->y, neighbor->x, neighbor->y) != 1)
        return 0;

    return 1;
}

void SkillEvalAuraDelta(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillAuraEffect * auraEffects, s32 auraEffectCount,
    const struct SkillAdjacencyContext * beneficiary,
    const struct SkillAdjacencyNeighbor * neighbors, s32 neighborCount,
    u16 excludedDepId,
    struct SkillAuraDelta * out)
{
    s32 i;
    s32 k;

    if (out == NULL)
        return;
    out->attack = 0;
    out->defense = 0;

    if (SkillValidateAuraEffects(grants, grantCount, defs, defCount, auraEffects, auraEffectCount) != SKILL_CATALOG_OK)
        return;
    if (beneficiary == NULL || neighbors == NULL || neighborCount <= 0)
        return;

    for (i = 0; i < auraEffectCount; i++)
    {
        s8 qualifies = 0;

        for (k = 0; k < neighborCount && !qualifies; k++)
        {
            const struct SkillAdjacencyNeighbor * neighbor = &neighbors[k];

            if (!SkillAuraNeighborAvailable(beneficiary, neighbor, excludedDepId))
                continue;
            if (SkillUnitHasSkill(grants, grantCount, neighbor->charId, neighbor->classId, auraEffects[i].skillId))
                qualifies = 1;
        }

        if (qualifies)
        {
            out->attack += auraEffects[i].attackBonus;
            out->defense += auraEffects[i].defenseBonus;
        }
    }
}
