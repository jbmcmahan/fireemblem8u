#include "engine_mechanics/skill_condition.h"
#include "engine_mechanics/engage_meter.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

s8 SkillIsWounded(s32 currentHp, s32 effectiveMaxHp)
{
    return (currentHp > 0) && (currentHp < effectiveMaxHp);
}

static s8 SkillConditionMet(const struct SkillCritEffect * effect, const struct SkillCritContext * ctx)
{
    switch (effect->conditionKind)
    {
    case SKILL_COND_ALWAYS:
        return 1;

    case SKILL_COND_WOUNDED:
        return SkillIsWounded(ctx->currentHp, ctx->effectiveMaxHp);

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

static s8 SkillGrantSourceMatches(const struct SkillGrant * grant, u16 charId, u16 classId)
{
    switch (grant->source)
    {
    case SKILL_GRANT_CHARACTER:
        return grant->ownerId == charId;

    case SKILL_GRANT_CLASS:
        return grant->ownerId == classId;

    default:
        return 0;
    }
}

s8 SkillUnitHasSkill(
    const struct SkillGrant * grants, s32 grantCount,
    u16 charId, u16 classId, u16 skillId)
{
    const struct SkillGrant * scan;

    if (grants == NULL || grantCount <= 0 || skillId == 0)
        return 0;

    for (scan = grants; scan < grants + grantCount; scan++)
    {
        if (scan->skillId == skillId && SkillGrantSourceMatches(scan, charId, classId))
            return 1;
    }

    return 0;
}

s32 SkillEvalRawCritBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillCritEffect * critEffects, s32 critEffectCount,
    const struct SkillCritContext * ctx,
    struct SkillTraceBuffer * trace)
{
    const struct SkillGrant * scan;
    const struct SkillDef * def;
    const struct SkillCritEffect * effect;
    struct SkillGrant seen[SKILL_MAX_UNIQUE_IDS];
    u8 seenCount;
    s32 delta;
    s32 i;
    s32 j;

    if (grants == NULL || defs == NULL || critEffects == NULL || ctx == NULL)
        return 0;
    if (grantCount < 0)
        grantCount = 0;
    if (defCount < 0)
        defCount = 0;
    if (critEffectCount < 0)
        critEffectCount = 0;

    delta = 0;
    seenCount = 0;

    for (scan = grants; scan < grants + grantCount; scan++)
    {
        if (!SkillGrantSourceMatches(scan, ctx->charId, ctx->classId))
            continue;

        if (scan->skillId == 0)
        {
            SkillTracePush(trace, SKILL_TRACE_INVALID_REF, scan->skillId, delta);
            continue;
        }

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

        if (def->effectKind != SKILL_EFFECT_RAW_CRIT)
            continue;

        effect = NULL;
        for (j = 0; j < critEffectCount; j++)
        {
            if (critEffects[j].skillId == scan->skillId)
            {
                effect = &critEffects[j];
                break;
            }
        }

        if (effect == NULL)
        {
            SkillTracePush(trace, SKILL_TRACE_INVALID_REF, scan->skillId, delta);
            continue;
        }

        SkillTracePush(trace, SKILL_TRACE_GRANT_MATCH, scan->skillId, delta);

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
        if (!SkillConditionMet(effect, ctx))
            continue;

        delta += effect->rawCritBonus;
        SkillTracePush(trace, SKILL_TRACE_RAW_DELTA, scan->skillId, delta);
    }

    return delta;
}

s32 SkillWaitDefenseBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 waited)
{
    s32 bonus = 0;
    s32 i;
    s32 j;

    if (!waited || grants == NULL || grantCount <= 0 || defs == NULL || defCount <= 0)
        return 0;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].effectKind != SKILL_EFFECT_WAIT_DEFENSE)
            continue;
        if (!SkillUnitHasSkill(grants, grantCount, charId, classId, defs[i].skillId))
            continue;
        if (defs[i].bonus <= 0)
            return 0;
        for (j = 0; j < defCount; j++)
        {
            if (j != i && defs[j].skillId == defs[i].skillId)
                return 0;
        }

        bonus += defs[i].bonus;
    }

    return bonus;
}

static s8 SkillGrantedBonusesValid(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount, u8 kind, s32 minimum);

static s32 SkillWaitStatBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 waited, u8 kind)
{
    s32 bonus = 0;
    s32 i;
    s32 j;

    if (!waited || charId == 0 || charId > 0xFF || classId == 0 || classId > 0xFF
        || grants == NULL || grantCount <= 0 || defs == NULL || defCount <= 0)
        return 0;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].skillId == 0 || defs[i].effectKind >= SKILL_EFFECT_COUNT)
            return 0;
        for (j = i + 1; j < defCount; j++)
            if (defs[i].skillId == defs[j].skillId)
                return 0;
    }

    for (i = 0; i < grantCount; i++)
    {
        if ((grants[i].source != SKILL_GRANT_CHARACTER && grants[i].source != SKILL_GRANT_CLASS)
            || grants[i].ownerId == 0 || grants[i].ownerId > 0xFF)
            return 0;
    }

    if (!SkillGrantedBonusesValid(grants, grantCount, defs, defCount, kind, 1))
        return 0;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].effectKind == kind
            && SkillUnitHasSkill(grants, grantCount, charId, classId, defs[i].skillId))
            bonus += defs[i].bonus;
    }

    return bonus;
}

s32 SkillWaitResistanceBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 waited)
{
    return SkillWaitStatBonus(grants, grantCount, defs, defCount,
        charId, classId, waited, SKILL_EFFECT_WAIT_RESISTANCE);
}

s32 SkillWaitStrengthBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 waited)
{
    return SkillWaitStatBonus(grants, grantCount, defs, defCount,
        charId, classId, waited, SKILL_EFFECT_WAIT_STRENGTH);
}

static s8 SkillClassEffectValid(u8 kind, s32 value)
{
    switch (kind)
    {
    case SKILL_EFFECT_MERCILESS:
        return value > 0 && value <= 100;
    case SKILL_EFFECT_NO_DISTRACTIONS:
        return value > 0 && value <= 30;
    case SKILL_EFFECT_PASS:
        return value == 1;
    case SKILL_EFFECT_PINCER_ATTACK:
        return value == 1;
    case SKILL_EFFECT_PIVOT:
        return value == 1;
    case SKILL_EFFECT_REFORGE:
        return value == 10;
    case SKILL_EFFECT_RUN_THROUGH:
        return value == 1;
    case SKILL_EFFECT_SANDSTORM:
        return value > 0 && value <= 100;
    case SKILL_EFFECT_SELF_HEALING:
        return value == 1;
    case SKILL_EFFECT_SMASH_PLUS:
        return value == 2;
    case SKILL_EFFECT_SOL:
        return value > 0 && value <= 100;
    case SKILL_EFFECT_SOULBLADE:
        return value == 1;
    case SKILL_EFFECT_SPECIAL_DANCE:
        return value == SKILL_SPECIAL_DANCE_BONUS;
    case SKILL_EFFECT_SPELL_HARMONY:
        return value > 0 && value <= 30;
    case SKILL_EFFECT_SWAP:
        return value == 1;
    case SKILL_EFFECT_WORLD_TREE:
        return value == 1;
    default:
        return 1;
    }
}

static s32 SkillStrongestGrantedBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, u8 kind)
{
    s32 bonus = 0;
    s32 i;
    s32 j;

    if (charId == 0 || charId > 0xFF || classId == 0 || classId > 0xFF
        || grants == NULL || grantCount <= 0 || defs == NULL || defCount <= 0)
        return 0;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].skillId == 0 || defs[i].effectKind >= SKILL_EFFECT_COUNT)
            return 0;
        for (j = i + 1; j < defCount; j++)
            if (defs[i].skillId == defs[j].skillId)
                return 0;
    }

    for (i = 0; i < grantCount; i++)
    {
        if ((grants[i].source != SKILL_GRANT_CHARACTER && grants[i].source != SKILL_GRANT_CLASS)
            || grants[i].ownerId == 0 || grants[i].ownerId > 0xFF)
            return 0;
    }

    if (!SkillGrantedBonusesValid(grants, grantCount, defs, defCount,
            kind, 1))
        return 0;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].effectKind == kind
            && defs[i].bonus > bonus
            && SkillUnitHasSkill(grants, grantCount, charId, classId, defs[i].skillId))
            bonus = defs[i].bonus;
    }

    return bonus;
}

s32 SkillClassEffectBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, u8 kind)
{
    if (kind < SKILL_EFFECT_MERCILESS || kind >= SKILL_EFFECT_COUNT)
        return 0;

    return SkillStrongestGrantedBonus(grants, grantCount, defs, defCount, charId, classId, kind);
}

s32 SkillMovedToTearsBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 helperCount)
{
    if (helperCount < 1 || helperCount > 5)
        return 0;

    return SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_CHAIN_ATTACK_BONUS);
}

s32 SkillNotQuitePenalty(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 initiates)
{
    if (!initiates)
        return 0;

    return SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_INITIATOR_HIT_PENALTY);
}

s32 SkillPartyAnimalBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 otherCount)
{
    if (otherCount < 1 || otherCount > 12)
        return 0;

    return otherCount * SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_NEARBY_HIT_AVOID);
}

s32 SkillRacketOfSolmPenalty(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId)
{
    return SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_FOE_CRIT_AURA);
}

s32 SkillSecondsChance(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 luck)
{
    s32 i;

    if (luck <= 0 || !defs || defCount <= 0)
        return 0;
    for (i = 0; i < defCount; i++)
        if (defs[i].effectKind == SKILL_EFFECT_MEAL_REPLACEMENT && defs[i].bonus != 1)
            return 0;

    if (!SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
            charId, classId, SKILL_EFFECT_MEAL_REPLACEMENT))
        return 0;

    return luck > 100 ? 100 : luck;
}

s32 SkillShareSpoilsBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 allyCount)
{
    if (allyCount < 1 || allyCount > 4)
        return 0;

    return SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_ADJACENT_ALLY_TRADEOFF);
}

s32 SkillSingleMindedBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 recentOpponent)
{
    if (!recentOpponent)
        return 0;

    return SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_RECENT_OPPONENT_HIT);
}

s32 SkillStunningSmilePenalty(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 foeIsFemale)
{
    if (foeIsFemale)
        return 0;

    return SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_MALE_FOE_AVOID);
}

s32 SkillTrainedToKillBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 terrainAvoid)
{
    if (terrainAvoid <= 0)
        return 0;

    return SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_TERRAIN_AVOID_CRIT);
}

s32 SkillWeaponInsightBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 holderRank, s32 foeRank)
{
    // FE8 rank tiers run from 1 (E) to 6 (S). Zero is unranked.
    if (holderRank < 1 || holderRank >= foeRank || foeRank > 6)
        return 0;

    return SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_LOWER_WEAPON_RANK_CRIT);
}

s32 SkillWillToWinBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 hpInitial, s32 maxHP)
{
    if (hpInitial <= 0 || maxHP <= 0 || hpInitial > maxHP / 2)
        return 0;

    return SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_LOW_HP_HIT_AVOID);
}

s32 SkillCarefulAimBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 moved)
{
    if (moved)
        return 0;

    return SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_STATIONARY_HIT);
}

s32 SkillAirRaidBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 foeCanEnter)
{
    if (foeCanEnter)
        return 0;

    return SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_IMPASSABLE_TERRAIN_SPEED);
}

s32 SkillAlliedDefenseBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 between)
{
    if (!between)
        return 0;

    return SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_ALLIED_LINE_DEFENSE);
}

s32 SkillChaosStyleBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 actorStyle, s32 targetStyle)
{
    if (!((actorStyle == SKILL_STYLE_PHYSICAL && targetStyle == SKILL_STYLE_MAGIC)
        || (actorStyle == SKILL_STYLE_MAGIC && targetStyle == SKILL_STYLE_PHYSICAL)))
        return 0;

    return SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_OPPOSITE_STYLE_SPEED);
}

s32 SkillBackAtYouBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 damageTaken)
{
    s32 percent;

    // A surviving unit can only have lost a positive, representable amount of HP.
    if (damageTaken <= 0 || damageTaken > 127)
        return 0;

    percent = SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_COUNTER_DAMAGE_PERCENT);
    return damageTaken * percent / 100;
}

s32 SkillDivineSpiritCapacity(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId)
{
    return ENGAGE_METER_CAPACITY - SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_ENGAGE_METER_REDUCTION);
}

s32 SkillHobblePenalty(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId)
{
    return SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_KNIFE_MOVEMENT_PENALTY);
}

static s32 SkillPowerBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 power, u8 kind)
{
    s32 percent;

    // FE8 uses a single signed Power stat for Strength and Magic.
    if (power <= 0 || power > 127)
        return 0;

    percent = SkillStrongestGrantedBonus(grants, grantCount, defs, defCount, charId, classId, kind);
    return power * percent / 100;
}

s32 SkillGraspingVoidBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 foePower)
{
    return SkillPowerBonus(grants, grantCount, defs, defCount, charId, classId,
        foePower, SKILL_EFFECT_TOME_FOE_POWER_PERCENT);
}

s32 SkillIgnisBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 power)
{
    return SkillPowerBonus(grants, grantCount, defs, defCount, charId, classId,
        power, SKILL_EFFECT_OWN_POWER_PERCENT);
}

s32 SkillLunaDefense(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 defense)
{
    s32 percent;

    // Battle defense includes terrain and bonuses. Drop only whole points.
    if (defense <= 0 || defense > 0x7FFF)
        return defense;

    percent = SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_DEFENSE_PIERCE_PERCENT);
    return defense - defense * percent / 100;
}

s8 SkillHasConvoy(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId)
{
    return SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_CONVOY_ACCESS) == 1;
}

s32 SkillDiffuseHealerAmount(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 hpGain)
{
    s32 percent;

    if (hpGain <= 0 || hpGain > 127)
        return 0;

    percent = SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_STAFF_HEAL_SHARE);
    return hpGain * percent / 100;
}

s32 SkillGoldenLotusDamage(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 damage)
{
    s32 percent;

    if (damage <= 0 || damage > 127)
        return damage;

    percent = SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_PHYSICAL_DAMAGE_REDUCTION);
    // Round the damage retained after reduction down, including a one-point hit.
    return damage * (100 - percent) / 100;
}

s32 SkillBraveAssistBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 curHp, s32 maxHp)
{
    if (curHp <= 0 || curHp > 127 || curHp != maxHp)
        return 0;

    return SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
        charId, classId, SKILL_EFFECT_FULL_HP_CHAIN_STRIKE);
}

// Shared by individual path steps and a flood with holders already resolved.
s32 SkillClearTheWayTerrainCost(s32 distance, s32 baseCost)
{
    if (distance < 0 || distance > 1 || baseCost <= 0 || baseCost > 127)
        return baseCost;

    return 1;
}

s32 SkillClearTheWayCost(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 distance, s32 baseCost)
{
    if (!SkillStrongestGrantedBonus(grants, grantCount, defs, defCount,
            charId, classId, SKILL_EFFECT_ALLY_MOVEMENT_COST))
        return baseCost;

    return SkillClearTheWayTerrainCost(distance, baseCost);
}

static enum SkillCatalogError SkillValidateGrantReferences(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount)
{
    s32 i;
    s32 j;

    for (i = 0; i < grantCount; i++)
    {
        if (grants[i].skillId == 0)
            return SKILL_CATALOG_BAD_ID;
        for (j = 0; j < defCount; j++)
        {
            if (defs[j].skillId == grants[i].skillId)
                break;
        }
        if (j == defCount)
            return SKILL_CATALOG_BAD_REF;
        if (defs[j].effectKind != SKILL_EFFECT_ADJACENT_AURA
            && defs[j].effectKind != SKILL_EFFECT_SELF_HEAL_POWER
            && defs[j].effectKind != SKILL_EFFECT_SHARED_ITEM_HEAL
            && defs[j].effectKind != SKILL_EFFECT_ITEM_HEAL_AURA
            && defs[j].effectKind != SKILL_EFFECT_ALLY_ATTACKED_POWER
            && defs[j].effectKind != SKILL_EFFECT_FEMALE_ALLY_HIT_AVOID
            && defs[j].effectKind != SKILL_EFFECT_DEFEAT_GOLD
            && defs[j].effectKind != SKILL_EFFECT_WAIT_RESISTANCE
            && defs[j].effectKind != SKILL_EFFECT_WAIT_STRENGTH
            && defs[j].effectKind != SKILL_EFFECT_CHAIN_ATTACK_BONUS
            && defs[j].effectKind != SKILL_EFFECT_INITIATOR_HIT_PENALTY
            && defs[j].effectKind != SKILL_EFFECT_NEARBY_HIT_AVOID
            && defs[j].effectKind != SKILL_EFFECT_FOE_CRIT_AURA
            && defs[j].effectKind != SKILL_EFFECT_MEAL_REPLACEMENT
            && defs[j].effectKind != SKILL_EFFECT_ADJACENT_ALLY_TRADEOFF
            && defs[j].effectKind != SKILL_EFFECT_RECENT_OPPONENT_HIT
            && defs[j].effectKind != SKILL_EFFECT_MALE_FOE_AVOID
            && defs[j].effectKind != SKILL_EFFECT_TERRAIN_AVOID_CRIT
            && defs[j].effectKind != SKILL_EFFECT_ADJACENCY_HIT
            && defs[j].effectKind != SKILL_EFFECT_LOWER_WEAPON_RANK_CRIT
            && defs[j].effectKind != SKILL_EFFECT_LOW_HP_HIT_AVOID
            && defs[j].effectKind != SKILL_EFFECT_IMPASSABLE_TERRAIN_SPEED
            && defs[j].effectKind != SKILL_EFFECT_ALLIED_LINE_DEFENSE
            && defs[j].effectKind != SKILL_EFFECT_COUNTER_DAMAGE_PERCENT
            && defs[j].effectKind != SKILL_EFFECT_FULL_HP_CHAIN_STRIKE
            && defs[j].effectKind != SKILL_EFFECT_ALLY_MOVEMENT_COST
            && defs[j].effectKind != SKILL_EFFECT_CONVOY_ACCESS
            && defs[j].effectKind != SKILL_EFFECT_ENGAGE_METER_REDUCTION
            && defs[j].effectKind != SKILL_EFFECT_KNIFE_MOVEMENT_PENALTY
            && defs[j].effectKind != SKILL_EFFECT_STATIONARY_HIT
            && defs[j].effectKind != SKILL_EFFECT_OPPOSITE_STYLE_SPEED
            && defs[j].effectKind != SKILL_EFFECT_STAFF_HEAL_SHARE
            && defs[j].effectKind != SKILL_EFFECT_PHYSICAL_DAMAGE_REDUCTION
            && defs[j].effectKind != SKILL_EFFECT_TOME_FOE_POWER_PERCENT
            && defs[j].effectKind != SKILL_EFFECT_OWN_POWER_PERCENT
            && defs[j].effectKind != SKILL_EFFECT_DEFENSE_PIERCE_PERCENT
            && (defs[j].effectKind < SKILL_EFFECT_MERCILESS || defs[j].effectKind >= SKILL_EFFECT_COUNT)
            && defs[j].effectKind != SKILL_EFFECT_CLASS_GROWTH
            && defs[j].effectKind != SKILL_EFFECT_INITIATOR_COUNTER_HIT
            && defs[j].effectKind != SKILL_EFFECT_FEMALE_PAIR_GUARD
            && defs[j].effectKind != SKILL_EFFECT_MIXED_PAIR_ATTACK)
            continue;
        if (grants[i].source != SKILL_GRANT_CHARACTER && grants[i].source != SKILL_GRANT_CLASS)
            return SKILL_CATALOG_BAD_CONFIG;
        if (grants[i].ownerId == 0 || grants[i].ownerId > 0xFF)
            return SKILL_CATALOG_BAD_ID;
    }

    return SKILL_CATALOG_OK;
}

static s8 SkillGrantedBonusesValid(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u8 kind, s32 minimum)
{
    s32 i;
    s32 j;

    if (grants == NULL || grantCount <= 0 || defs == NULL || defCount <= 0)
        return 0;
    if (SkillValidateGrantReferences(grants, grantCount, defs, defCount) != SKILL_CATALOG_OK)
        return 0;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].effectKind != kind)
            continue;
        if (defs[i].skillId == 0 || defs[i].bonus < minimum
            || (kind == SKILL_EFFECT_COUNTER_DAMAGE_PERCENT && defs[i].bonus > 100)
            || (kind == SKILL_EFFECT_STAFF_HEAL_SHARE && defs[i].bonus > 100)
            || (kind == SKILL_EFFECT_PHYSICAL_DAMAGE_REDUCTION && defs[i].bonus > 100)
            || (kind == SKILL_EFFECT_TOME_FOE_POWER_PERCENT && defs[i].bonus > 100)
            || (kind == SKILL_EFFECT_OWN_POWER_PERCENT && defs[i].bonus > 100)
            || !SkillClassEffectValid(kind, defs[i].bonus)
            || (kind == SKILL_EFFECT_DEFENSE_PIERCE_PERCENT && defs[i].bonus > 100)
            || (kind == SKILL_EFFECT_FULL_HP_CHAIN_STRIKE && defs[i].bonus != 1)
            || (kind == SKILL_EFFECT_ALLY_MOVEMENT_COST && defs[i].bonus != 1)
            || (kind == SKILL_EFFECT_CONVOY_ACCESS && defs[i].bonus != 1)
            || (kind == SKILL_EFFECT_ENGAGE_METER_REDUCTION && defs[i].bonus != 1)
            || (kind == SKILL_EFFECT_KNIFE_MOVEMENT_PENALTY && defs[i].bonus != SKILL_HOBBLE_PENALTY)
            || (kind == SKILL_EFFECT_SHARED_ITEM_HEAL
                && defs[i].bonus > SKILL_SHARED_ITEM_HEAL_MAX_BONUS)
            || (kind == SKILL_EFFECT_ITEM_HEAL_AURA
                && defs[i].bonus > SKILL_ITEM_HEAL_AURA_MAX_BONUS))
            return 0;
        for (j = 0; j < defCount; j++)
        {
            if (j != i && defs[j].skillId == defs[i].skillId)
                return 0;
        }

        for (j = 0; j < grantCount; j++)
        {
            if (grants[j].skillId == defs[i].skillId)
                break;
        }
        if (j == grantCount)
            return 0;
    }

    return 1;
}

s32 SkillClassGrowthMultiplier(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId)
{
    s32 multiplier = 1;
    s32 i;

    if (charId == 0 || charId > 0xFF || classId == 0 || classId > 0xFF)
        return 1;
    if (!SkillGrantedBonusesValid(grants, grantCount, defs, defCount, SKILL_EFFECT_CLASS_GROWTH, 2))
        return 1;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].effectKind == SKILL_EFFECT_CLASS_GROWTH && defs[i].bonus > multiplier
            && SkillUnitHasSkill(grants, grantCount, charId, classId, defs[i].skillId))
            multiplier = defs[i].bonus;
    }

    return multiplier;
}

s32 SkillEnergizedBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 energized)
{
    s32 bonus = 0;
    s32 i;

    if (!energized || !SkillGrantedBonusesValid(grants, grantCount, defs, defCount, SKILL_EFFECT_SELF_HEAL_POWER, 1))
        return 0;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].effectKind == SKILL_EFFECT_SELF_HEAL_POWER
            && SkillUnitHasSkill(grants, grantCount, charId, classId, defs[i].skillId))
            bonus += defs[i].bonus;
    }

    return bonus;
}

s32 SkillGetBehindMeBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 active)
{
    s32 best = 0;
    s32 i;
    s32 j;

    if (!active || charId == 0 || charId > 0xFF || classId == 0 || classId > 0xFF
        || grants == NULL || grantCount <= 0 || defs == NULL || defCount <= 0)
        return 0;

    // A malformed definition anywhere in the catalog must not leave a
    // partially-applied bonus. Duplicate grants are harmless: matching is a
    // boolean and the strongest definition is selected once below.
    for (i = 0; i < defCount; i++)
    {
        if (defs[i].skillId == 0)
            return 0;
        for (j = i + 1; j < defCount; j++)
            if (defs[i].skillId == defs[j].skillId)
                return 0;
    }

    if (!SkillGrantedBonusesValid(grants, grantCount, defs, defCount,
        SKILL_EFFECT_ALLY_ATTACKED_POWER, 1))
        return 0;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].effectKind == SKILL_EFFECT_ALLY_ATTACKED_POWER
            && defs[i].bonus > best
            && SkillUnitHasSkill(grants, grantCount, charId, classId, defs[i].skillId))
            best = defs[i].bonus;
    }

    return best;
}

s32 SkillKnightlyEscortBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId)
{
    s32 i;
    s32 j;

    if (charId == 0 || charId > 0xFF || classId == 0 || classId > 0xFF
        || grants == NULL || grantCount <= 0 || defs == NULL || defCount <= 0)
        return 0;

    // A malformed definition anywhere in the catalog must not leave a
    // partially-applied bonus. Duplicate grants are harmless: matching is a
    // boolean and the strongest definition is selected once below.
    for (i = 0; i < defCount; i++)
    {
        if (defs[i].skillId == 0)
            return 0;
        for (j = i + 1; j < defCount; j++)
            if (defs[i].skillId == defs[j].skillId)
                return 0;
    }

    if (!SkillGrantedBonusesValid(grants, grantCount, defs, defCount,
        SKILL_EFFECT_FEMALE_ALLY_HIT_AVOID, 1))
        return 0;

    return SkillKnightlyEscortBonusFromValidCatalog(grants, grantCount, defs, defCount, charId, classId);
}

s32 SkillKnightlyEscortBonusFromValidCatalog(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId)
{
    s32 best = 0;
    s32 i;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].effectKind == SKILL_EFFECT_FEMALE_ALLY_HIT_AVOID
            && defs[i].bonus > best
            && SkillUnitHasSkill(grants, grantCount, charId, classId, defs[i].skillId))
            best = defs[i].bonus;
    }

    return best;
}

s32 SkillMakeAKillingBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId)
{
    s32 best = 0;
    s32 i;
    s32 j;

    if (charId == 0 || charId > 0xFF || classId == 0 || classId > 0xFF
        || grants == NULL || grantCount <= 0 || defs == NULL || defCount <= 0)
        return 0;

    // Check the lookup inputs here. The combat adapter validates the full
    // catalog, including companion effect tables, before rolling.
    for (i = 0; i < defCount; i++)
    {
        if (defs[i].skillId == 0 || defs[i].effectKind >= SKILL_EFFECT_COUNT)
            return 0;
        for (j = i + 1; j < defCount; j++)
            if (defs[i].skillId == defs[j].skillId)
                return 0;
    }

    for (i = 0; i < grantCount; i++)
    {
        if ((grants[i].source != SKILL_GRANT_CHARACTER && grants[i].source != SKILL_GRANT_CLASS)
            || grants[i].ownerId == 0 || grants[i].ownerId > 0xFF)
            return 0;
    }

    if (!SkillGrantedBonusesValid(grants, grantCount, defs, defCount,
        SKILL_EFFECT_DEFEAT_GOLD, 1))
        return 0;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].effectKind == SKILL_EFFECT_DEFEAT_GOLD
            && defs[i].bonus > best
            && SkillUnitHasSkill(grants, grantCount, charId, classId, defs[i].skillId))
            best = defs[i].bonus;
    }

    return best;
}

s32 SkillSharedItemHealAmount(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 hpGain)
{
    s32 percent = 0;
    s32 i;
    s32 j;

    if (hpGain <= 0 || charId == 0 || charId > 0xFF || classId == 0 || classId > 0xFF)
        return 0;
    if (!SkillGrantedBonusesValid(grants, grantCount, defs, defCount,
        SKILL_EFFECT_SHARED_ITEM_HEAL, SKILL_SHARED_ITEM_HEAL_MIN_BONUS))
        return 0;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].skillId == 0)
            return 0;
        for (j = i + 1; j < defCount; j++)
        {
            if (defs[i].skillId == defs[j].skillId)
                return 0;
        }
        if (defs[i].effectKind == SKILL_EFFECT_SHARED_ITEM_HEAL && defs[i].bonus > percent
            && SkillUnitHasSkill(grants, grantCount, charId, classId, defs[i].skillId))
            percent = defs[i].bonus;
    }

    return (hpGain / 100) * percent + ((hpGain % 100) * percent) / 100;
}

s32 SkillItemHealAuraAmount(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillItemHealAuraCandidate * candidates, s32 candidateCount,
    s32 baseAmount)
{
    s32 percent = 0;
    s32 bonus;
    s32 i;
    s32 j;

    if (baseAmount <= 0 || candidateCount < 0
        || (candidateCount > 0 && candidates == NULL))
        return baseAmount;
    if (!SkillGrantedBonusesValid(grants, grantCount, defs, defCount,
        SKILL_EFFECT_ITEM_HEAL_AURA, SKILL_ITEM_HEAL_AURA_MIN_BONUS))
        return baseAmount;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].skillId == 0)
            return baseAmount;
        for (j = i + 1; j < defCount; j++)
        {
            if (defs[i].skillId == defs[j].skillId)
                return baseAmount;
        }
    }

    for (i = 0; i < candidateCount; i++)
    {
        if (candidates[i].charId == 0 || candidates[i].charId > 0xFF
            || candidates[i].classId == 0 || candidates[i].classId > 0xFF)
            return baseAmount;
        for (j = 0; j < defCount; j++)
        {
            if (defs[j].effectKind == SKILL_EFFECT_ITEM_HEAL_AURA
                && defs[j].bonus > percent
                && SkillUnitHasSkill(grants, grantCount,
                    candidates[i].charId, candidates[i].classId, defs[j].skillId))
                percent = defs[j].bonus;
        }
    }

    if (percent == 0)
        return baseAmount;
    bonus = (baseAmount / 100) * percent + ((baseAmount % 100) * percent) / 100;
    if (bonus > 0x7FFFFFFF - baseAmount)
        return 0x7FFFFFFF;
    return baseAmount + bonus;
}

static s8 SkillOpponentCritEffectValid(const struct SkillCritEffect * effect)
{
    return effect->conditionKind == SKILL_COND_RECENT_OPPONENT && effect->rawCritBonus < 0;
}

s32 SkillOpponentCrit(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillCritEffect * effects, s32 effectCount,
    u16 charId, u16 classId, s8 recentOpponent, s32 crit)
{
    s32 i;
    s32 j;
    s32 result = crit;

    if (!recentOpponent || crit <= 0 || defs == NULL || defCount <= 0 || effects == NULL || effectCount <= 0)
        return crit;

    for (i = 0; i < defCount; i++)
    {
        const struct SkillCritEffect * effect = NULL;

        if (defs[i].effectKind != SKILL_EFFECT_FOE_CRIT)
            continue;
        if (!SkillUnitHasSkill(grants, grantCount, charId, classId, defs[i].skillId))
            continue;
        if (defs[i].bonus != 0)
            return crit;
        for (j = 0; j < defCount; j++)
        {
            if (j != i && defs[j].skillId == defs[i].skillId)
                return crit;
        }
        for (j = 0; j < effectCount; j++)
        {
            if (effects[j].skillId != defs[i].skillId)
                continue;
            if (effect != NULL)
                return crit;
            effect = &effects[j];
        }

        if (effect == NULL || !SkillOpponentCritEffectValid(effect))
            return crit;

        if (result > 0)
            result += effect->rawCritBonus;
    }

    return result > 0 ? result : 0;
}

s32 SkillEffectiveMaxHp(s32 battleMaxHp, s32 equippedWeaponBonus, s32 combatWeaponBonus)
{
    return battleMaxHp - equippedWeaponBonus + combatWeaponBonus;
}

enum SkillCatalogError SkillValidateCatalog(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillCritEffect * critEffects, s32 critEffectCount)
{
    return SkillValidateCatalogWithPhase(
        grants, grantCount, defs, defCount,
        critEffects, critEffectCount, NULL, 0);
}

static enum SkillCatalogError SkillValidateIsolationEffects(const struct SkillIsolationEffect * isolationEffects, s32 isolationEffectCount, const struct SkillDef * defs, s32 defCount);

static enum SkillCatalogError SkillValidateInitiatorEffects(
    const struct SkillDef * defs, s32 defCount,
    const struct SkillInitiatorEffect * effects, s32 effectCount)
{
    s32 i;
    s32 j;

    if (effectCount < 0 || (effectCount > 0 && effects == NULL))
        return SKILL_CATALOG_BAD_ARG;

    for (i = 0; i < effectCount; i++)
    {
        const struct SkillDef * def = NULL;

        if (effects[i].skillId == 0)
            return SKILL_CATALOG_BAD_ID;
        if (effects[i].foeAvoid >= 0)
            return SKILL_CATALOG_BAD_CONFIG;

        for (j = 0; j < i; j++)
        {
            if (effects[j].skillId == effects[i].skillId)
                return SKILL_CATALOG_DUP_EFFECT;
        }

        for (j = 0; j < defCount; j++)
        {
            if (defs[j].skillId != effects[i].skillId)
                continue;
            if (def != NULL)
                return SKILL_CATALOG_DUP_DEF;
            def = &defs[j];
        }
        if (def == NULL || def->effectKind != SKILL_EFFECT_INITIATOR_AVOID)
            return SKILL_CATALOG_BAD_REF;
        if (def->bonus != 0)
            return SKILL_CATALOG_BAD_CONFIG;
    }

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].effectKind != SKILL_EFFECT_INITIATOR_AVOID)
            continue;

        for (j = 0; j < effectCount; j++)
        {
            if (effects[j].skillId == defs[i].skillId)
                break;
        }
        if (j == effectCount)
            return SKILL_CATALOG_BAD_REF;
    }

    return SKILL_CATALOG_OK;
}

s32 SkillInitiatorCounterHitBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 holderCharId, u16 holderClassId, s8 targetCanCounter, s8 targetHasWeapon)
{
    s32 i;
    s32 bonus = 0;

    if (!targetCanCounter || !targetHasWeapon || defs == NULL || defCount <= 0
        || holderCharId == 0 || holderCharId > 0xFF || holderClassId == 0 || holderClassId > 0xFF)
        return 0;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].effectKind != SKILL_EFFECT_INITIATOR_COUNTER_HIT
            || !SkillUnitHasSkill(grants, grantCount, holderCharId, holderClassId, defs[i].skillId))
            continue;
        if (bonus == 0 && !SkillGrantedBonusesValid(grants, grantCount, defs, defCount,
                SKILL_EFFECT_INITIATOR_COUNTER_HIT, 1))
            return 0;

        bonus += defs[i].bonus;
    }

    return bonus;
}

s32 SkillMaleFoeHit(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 holderCharId, u16 holderClassId, s8 foeFemale, s32 hit)
{
    s32 i;
    s32 j;
    s32 result = hit;

    if (grants == NULL || grantCount <= 0 || defs == NULL || defCount <= 0 || hit <= 0 || foeFemale)
        return hit;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].effectKind != SKILL_EFFECT_MALE_FOE_HIT)
            continue;
        if (!SkillUnitHasSkill(grants, grantCount, holderCharId, holderClassId, defs[i].skillId))
            continue;
        if (defs[i].bonus >= 0)
            return hit;
        for (j = 0; j < defCount; j++)
        {
            if (j != i && defs[j].skillId == defs[i].skillId)
                return hit;
        }
        if (result > 0)
            result += defs[i].bonus;
    }

    return result > 0 ? result : 0;
}

s32 SkillInitiatorTargetAvoid(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillInitiatorEffect * effects, s32 effectCount,
    u16 charId, u16 classId, s32 avoid)
{
    s32 i;

    if (avoid <= 0 || grants == NULL || grantCount <= 0 || defs == NULL || defCount <= 0 || effectCount <= 0)
        return avoid;
    if (SkillValidateInitiatorEffects(defs, defCount, effects, effectCount) != SKILL_CATALOG_OK)
        return avoid;

    for (i = 0; i < effectCount; i++)
    {
        if (!SkillUnitHasSkill(grants, grantCount, charId, classId, effects[i].skillId))
            continue;

        avoid += effects[i].foeAvoid;
        if (avoid <= 0)
            return 0;
    }

    return avoid;
}

enum SkillCatalogError SkillValidateAuraEffects(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillAuraEffect * auraEffects, s32 auraEffectCount)
{
    enum SkillCatalogError grantError;
    s32 i;
    s32 j;

    if (auraEffectCount < 0 || (auraEffectCount > 0 && auraEffects == NULL)
        || defCount < 0 || (defCount > 0 && defs == NULL)
        || grantCount < 0 || (grantCount > 0 && grants == NULL))
        return SKILL_CATALOG_BAD_ARG;

    grantError = SkillValidateGrantReferences(grants, grantCount, defs, defCount);
    if (grantError != SKILL_CATALOG_OK)
        return grantError;

    for (i = 0; i < auraEffectCount; i++)
    {
        const struct SkillDef * def = NULL;

        if (auraEffects[i].skillId == 0)
            return SKILL_CATALOG_BAD_ID;
        if (auraEffects[i].attackBonus <= 0 || auraEffects[i].defenseBonus <= 0)
            return SKILL_CATALOG_BAD_CONFIG;

        for (j = 0; j < i; j++)
        {
            if (auraEffects[j].skillId == auraEffects[i].skillId)
                return SKILL_CATALOG_DUP_EFFECT;
        }

        for (j = 0; j < defCount; j++)
        {
            if (defs[j].skillId != auraEffects[i].skillId)
                continue;
            if (def != NULL)
                return SKILL_CATALOG_DUP_DEF;
            def = &defs[j];
        }
        if (def == NULL || def->effectKind != SKILL_EFFECT_ADJACENT_AURA)
            return SKILL_CATALOG_BAD_REF;
        if (def->bonus != 0)
            return SKILL_CATALOG_BAD_CONFIG;
    }

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].effectKind != SKILL_EFFECT_ADJACENT_AURA)
            continue;

        for (j = 0; j < auraEffectCount; j++)
        {
            if (auraEffects[j].skillId == defs[i].skillId)
                break;
        }
        if (j == auraEffectCount)
            return SKILL_CATALOG_BAD_REF;

        for (j = 0; j < grantCount; j++)
        {
            if (grants[j].skillId == defs[i].skillId)
                break;
        }
        if (j == grantCount)
            return SKILL_CATALOG_BAD_REF;
    }

    return SKILL_CATALOG_OK;
}

enum SkillCatalogError SkillValidatePairGuards(
    const struct SkillDef * defs, s32 defCount,
    const struct SkillPairGuardEffect * guards, s32 guardCount)
{
    s32 i;
    s32 j;

    if (guardCount < 0 || (guardCount && !guards) || defCount < 0 || (defCount && !defs))
        return SKILL_CATALOG_BAD_ARG;

    for (i = 0; i < guardCount; i++)
    {
        const struct SkillDef * def = NULL;

        if (!guards[i].skillId)
            return SKILL_CATALOG_BAD_ID;
        if (guards[i].range < 2 || !guards[i].reduction)
            return SKILL_CATALOG_BAD_CONFIG;

        for (j = 0; j < i; j++)
        {
            if (guards[j].skillId == guards[i].skillId)
                return SKILL_CATALOG_DUP_EFFECT;
        }
        for (j = 0; j < defCount; j++)
        {
            if (defs[j].skillId != guards[i].skillId)
                continue;
            if (def != NULL)
                return SKILL_CATALOG_DUP_DEF;
            def = &defs[j];
        }
        if (def == NULL || def->effectKind != SKILL_EFFECT_FEMALE_PAIR_GUARD)
            return SKILL_CATALOG_BAD_REF;
        if (def->bonus != 0)
            return SKILL_CATALOG_BAD_CONFIG;
    }

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].effectKind != SKILL_EFFECT_FEMALE_PAIR_GUARD)
            continue;
        for (j = 0; j < guardCount; j++)
        {
            if (guards[j].skillId == defs[i].skillId)
                break;
        }
        if (j == guardCount)
            return SKILL_CATALOG_BAD_REF;
    }
    return SKILL_CATALOG_OK;
}

enum SkillCatalogError SkillValidatePairAttacks(
    const struct SkillDef * defs, s32 defCount,
    const struct SkillPairAttackEffect * attacks, s32 attackCount)
{
    s32 i;
    s32 j;

    if (attackCount < 0 || (attackCount && !attacks) || defCount < 0 || (defCount && !defs))
        return SKILL_CATALOG_BAD_ARG;

    for (i = 0; i < attackCount; i++)
    {
        const struct SkillDef * def = NULL;

        if (!attacks[i].skillId)
            return SKILL_CATALOG_BAD_ID;
        if (attacks[i].range < 2 || attacks[i].attackBonus <= 0)
            return SKILL_CATALOG_BAD_CONFIG;

        for (j = 0; j < i; j++)
        {
            if (attacks[j].skillId == attacks[i].skillId)
                return SKILL_CATALOG_DUP_EFFECT;
        }
        for (j = 0; j < defCount; j++)
        {
            if (defs[j].skillId != attacks[i].skillId)
                continue;
            if (def != NULL)
                return SKILL_CATALOG_DUP_DEF;
            def = &defs[j];
        }
        if (def == NULL || def->effectKind != SKILL_EFFECT_MIXED_PAIR_ATTACK)
            return SKILL_CATALOG_BAD_REF;
        if (def->bonus != 0)
            return SKILL_CATALOG_BAD_CONFIG;
    }

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].effectKind != SKILL_EFFECT_MIXED_PAIR_ATTACK)
            continue;
        for (j = 0; j < attackCount; j++)
        {
            if (attacks[j].skillId == defs[i].skillId)
                break;
        }
        if (j == attackCount)
            return SKILL_CATALOG_BAD_REF;
    }
    return SKILL_CATALOG_OK;
}

enum SkillCatalogError SkillValidateFullCatalog(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillCritEffect * critEffects, s32 critEffectCount,
    const struct SkillPhaseEffect * phaseEffects, s32 phaseEffectCount,
    const struct SkillAdjacencyEffect * adjacencyEffects, s32 adjacencyEffectCount,
    const struct SkillIsolationEffect * isolationEffects, s32 isolationEffectCount,
    const struct SkillInitiatorEffect * initiatorEffects, s32 initiatorEffectCount)
{
    return SkillValidateFullCatalogWithPairGuards(
        grants, grantCount, defs, defCount, critEffects, critEffectCount, phaseEffects, phaseEffectCount,
        adjacencyEffects, adjacencyEffectCount, isolationEffects, isolationEffectCount,
        initiatorEffects, initiatorEffectCount, NULL, 0);
}

enum SkillCatalogError SkillValidateFullCatalogWithPairGuards(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillCritEffect * critEffects, s32 critEffectCount,
    const struct SkillPhaseEffect * phaseEffects, s32 phaseEffectCount,
    const struct SkillAdjacencyEffect * adjacencyEffects, s32 adjacencyEffectCount,
    const struct SkillIsolationEffect * isolationEffects, s32 isolationEffectCount,
    const struct SkillInitiatorEffect * initiatorEffects, s32 initiatorEffectCount,
    const struct SkillPairGuardEffect * guards, s32 guardCount)
{
    return SkillValidateFullCatalogWithPairGuardsAndAura(
        grants, grantCount, defs, defCount, critEffects, critEffectCount,
        phaseEffects, phaseEffectCount, adjacencyEffects, adjacencyEffectCount,
        isolationEffects, isolationEffectCount, initiatorEffects, initiatorEffectCount,
        guards, guardCount, NULL, 0);
}

enum SkillCatalogError SkillValidateFullCatalogWithPairEffectsAndAura(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillCritEffect * critEffects, s32 critEffectCount,
    const struct SkillPhaseEffect * phaseEffects, s32 phaseEffectCount,
    const struct SkillAdjacencyEffect * adjacencyEffects, s32 adjacencyEffectCount,
    const struct SkillIsolationEffect * isolationEffects, s32 isolationEffectCount,
    const struct SkillInitiatorEffect * initiatorEffects, s32 initiatorEffectCount,
    const struct SkillPairGuardEffect * guards, s32 guardCount,
    const struct SkillPairAttackEffect * attacks, s32 attackCount,
    const struct SkillAuraEffect * auraEffects, s32 auraEffectCount)
{
    enum SkillCatalogError auraError;
    s32 i;
    s32 j;

    if (grantCount < 0 || defCount < 0 || critEffectCount < 0 || phaseEffectCount < 0
        || adjacencyEffectCount < 0 || isolationEffectCount < 0 || initiatorEffectCount < 0
        || guardCount < 0 || attackCount < 0 || auraEffectCount < 0)
        return SKILL_CATALOG_BAD_ARG;
    if (attacks == NULL && attackCount > 0)
        return SKILL_CATALOG_BAD_ARG;
    if (auraEffects == NULL && auraEffectCount > 0)
        return SKILL_CATALOG_BAD_ARG;
    if (grants == NULL && grantCount > 0)
        return SKILL_CATALOG_BAD_ARG;
    if (defs == NULL && defCount > 0)
        return SKILL_CATALOG_BAD_ARG;
    if (critEffects == NULL && critEffectCount > 0)
        return SKILL_CATALOG_BAD_ARG;
    if (phaseEffects == NULL && phaseEffectCount > 0)
        return SKILL_CATALOG_BAD_ARG;
    if (adjacencyEffects == NULL && adjacencyEffectCount > 0)
        return SKILL_CATALOG_BAD_ARG;
    if (isolationEffects == NULL && isolationEffectCount > 0)
        return SKILL_CATALOG_BAD_ARG;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].skillId == 0)
            return SKILL_CATALOG_BAD_ID;

        if (defs[i].effectKind != SKILL_EFFECT_RAW_CRIT
            && defs[i].effectKind != SKILL_EFFECT_PHASE_HEAL
            && !SkillIsAdjacencyEffect(defs[i].effectKind)
            && defs[i].effectKind != SKILL_EFFECT_FEMALE_PAIR_GUARD
            && defs[i].effectKind != SKILL_EFFECT_ISOLATION
            && defs[i].effectKind != SKILL_EFFECT_HEAL_RANGE
            && defs[i].effectKind != SKILL_EFFECT_INITIATOR_AVOID
            && defs[i].effectKind != SKILL_EFFECT_FOE_CRIT
            && defs[i].effectKind != SKILL_EFFECT_MALE_FOE_HIT
            && defs[i].effectKind != SKILL_EFFECT_ADJACENT_AURA
            && defs[i].effectKind != SKILL_EFFECT_WAIT_DEFENSE
            && defs[i].effectKind != SKILL_EFFECT_SELF_HEAL_POWER
            && defs[i].effectKind != SKILL_EFFECT_SHARED_ITEM_HEAL
            && defs[i].effectKind != SKILL_EFFECT_ITEM_HEAL_AURA
            && defs[i].effectKind != SKILL_EFFECT_ALLY_ATTACKED_POWER
            && defs[i].effectKind != SKILL_EFFECT_FEMALE_ALLY_HIT_AVOID
            && defs[i].effectKind != SKILL_EFFECT_DEFEAT_GOLD
            && defs[i].effectKind != SKILL_EFFECT_WAIT_RESISTANCE
            && defs[i].effectKind != SKILL_EFFECT_WAIT_STRENGTH
            && defs[i].effectKind != SKILL_EFFECT_CHAIN_ATTACK_BONUS
            && defs[i].effectKind != SKILL_EFFECT_INITIATOR_HIT_PENALTY
            && defs[i].effectKind != SKILL_EFFECT_NEARBY_HIT_AVOID
            && defs[i].effectKind != SKILL_EFFECT_FOE_CRIT_AURA
            && defs[i].effectKind != SKILL_EFFECT_MEAL_REPLACEMENT
            && defs[i].effectKind != SKILL_EFFECT_ADJACENT_ALLY_TRADEOFF
            && defs[i].effectKind != SKILL_EFFECT_RECENT_OPPONENT_HIT
            && defs[i].effectKind != SKILL_EFFECT_MALE_FOE_AVOID
            && defs[i].effectKind != SKILL_EFFECT_TERRAIN_AVOID_CRIT
            && defs[i].effectKind != SKILL_EFFECT_LOWER_WEAPON_RANK_CRIT
            && defs[i].effectKind != SKILL_EFFECT_LOW_HP_HIT_AVOID
            && defs[i].effectKind != SKILL_EFFECT_IMPASSABLE_TERRAIN_SPEED
            && defs[i].effectKind != SKILL_EFFECT_ALLIED_LINE_DEFENSE
            && defs[i].effectKind != SKILL_EFFECT_COUNTER_DAMAGE_PERCENT
            && defs[i].effectKind != SKILL_EFFECT_FULL_HP_CHAIN_STRIKE
            && defs[i].effectKind != SKILL_EFFECT_ALLY_MOVEMENT_COST
            && defs[i].effectKind != SKILL_EFFECT_CONVOY_ACCESS
            && defs[i].effectKind != SKILL_EFFECT_ENGAGE_METER_REDUCTION
            && defs[i].effectKind != SKILL_EFFECT_KNIFE_MOVEMENT_PENALTY
            && defs[i].effectKind != SKILL_EFFECT_STATIONARY_HIT
            && defs[i].effectKind != SKILL_EFFECT_OPPOSITE_STYLE_SPEED
            && defs[i].effectKind != SKILL_EFFECT_STAFF_HEAL_SHARE
            && defs[i].effectKind != SKILL_EFFECT_PHYSICAL_DAMAGE_REDUCTION
            && defs[i].effectKind != SKILL_EFFECT_TOME_FOE_POWER_PERCENT
            && defs[i].effectKind != SKILL_EFFECT_OWN_POWER_PERCENT
            && defs[i].effectKind != SKILL_EFFECT_DEFENSE_PIERCE_PERCENT
            && (defs[i].effectKind < SKILL_EFFECT_MERCILESS || defs[i].effectKind >= SKILL_EFFECT_COUNT)
            && defs[i].effectKind != SKILL_EFFECT_CLASS_GROWTH
            && defs[i].effectKind != SKILL_EFFECT_INITIATOR_COUNTER_HIT
            && defs[i].effectKind != SKILL_EFFECT_MIXED_PAIR_ATTACK)
            return SKILL_CATALOG_BAD_KIND;

        if (defs[i].effectKind == SKILL_EFFECT_COUNTER_DAMAGE_PERCENT && defs[i].bonus > 100)
            return SKILL_CATALOG_BAD_CONFIG;
        if (defs[i].effectKind == SKILL_EFFECT_STAFF_HEAL_SHARE && defs[i].bonus > 100)
            return SKILL_CATALOG_BAD_CONFIG;
        if (defs[i].effectKind == SKILL_EFFECT_PHYSICAL_DAMAGE_REDUCTION && defs[i].bonus > 100)
            return SKILL_CATALOG_BAD_CONFIG;
        if (defs[i].effectKind == SKILL_EFFECT_TOME_FOE_POWER_PERCENT && defs[i].bonus > 100)
            return SKILL_CATALOG_BAD_CONFIG;
        if (defs[i].effectKind == SKILL_EFFECT_OWN_POWER_PERCENT && defs[i].bonus > 100)
            return SKILL_CATALOG_BAD_CONFIG;
        if (!SkillClassEffectValid(defs[i].effectKind, defs[i].bonus))
            return SKILL_CATALOG_BAD_CONFIG;
        if (defs[i].effectKind == SKILL_EFFECT_DEFENSE_PIERCE_PERCENT && defs[i].bonus > 100)
            return SKILL_CATALOG_BAD_CONFIG;

        if (defs[i].effectKind == SKILL_EFFECT_HEAL_RANGE)
        {
            if (defs[i].bonus < SKILL_HEAL_RANGE_MIN_BONUS
                || defs[i].bonus > SKILL_HEAL_RANGE_MAX_BONUS)
                return SKILL_CATALOG_BAD_CONFIG;
        }
        else if (defs[i].effectKind == SKILL_EFFECT_SHARED_ITEM_HEAL)
        {
            if (defs[i].bonus < SKILL_SHARED_ITEM_HEAL_MIN_BONUS
                || defs[i].bonus > SKILL_SHARED_ITEM_HEAL_MAX_BONUS)
                return SKILL_CATALOG_BAD_CONFIG;
        }
        else if (defs[i].effectKind == SKILL_EFFECT_KNIFE_MOVEMENT_PENALTY)
        {
            if (defs[i].bonus != SKILL_HOBBLE_PENALTY)
                return SKILL_CATALOG_BAD_CONFIG;
        }
        else if (defs[i].effectKind == SKILL_EFFECT_MEAL_REPLACEMENT
            || defs[i].effectKind == SKILL_EFFECT_CONVOY_ACCESS
            || defs[i].effectKind == SKILL_EFFECT_ENGAGE_METER_REDUCTION
            || defs[i].effectKind == SKILL_EFFECT_FULL_HP_CHAIN_STRIKE
            || defs[i].effectKind == SKILL_EFFECT_ALLY_MOVEMENT_COST)
        {
            if (defs[i].bonus != 1)
                return SKILL_CATALOG_BAD_CONFIG;
        }
        else if (defs[i].effectKind == SKILL_EFFECT_ITEM_HEAL_AURA)
        {
            if (defs[i].bonus < SKILL_ITEM_HEAL_AURA_MIN_BONUS
                || defs[i].bonus > SKILL_ITEM_HEAL_AURA_MAX_BONUS)
                return SKILL_CATALOG_BAD_CONFIG;
        }
        else if (defs[i].effectKind == SKILL_EFFECT_WAIT_DEFENSE
            || defs[i].effectKind == SKILL_EFFECT_WAIT_RESISTANCE
            || defs[i].effectKind == SKILL_EFFECT_WAIT_STRENGTH
            || defs[i].effectKind == SKILL_EFFECT_CHAIN_ATTACK_BONUS
            || defs[i].effectKind == SKILL_EFFECT_INITIATOR_HIT_PENALTY
            || defs[i].effectKind == SKILL_EFFECT_NEARBY_HIT_AVOID
            || defs[i].effectKind == SKILL_EFFECT_FOE_CRIT_AURA
            || defs[i].effectKind == SKILL_EFFECT_ADJACENT_ALLY_TRADEOFF
            || defs[i].effectKind == SKILL_EFFECT_RECENT_OPPONENT_HIT
            || defs[i].effectKind == SKILL_EFFECT_MALE_FOE_AVOID
            || defs[i].effectKind == SKILL_EFFECT_TERRAIN_AVOID_CRIT
            || defs[i].effectKind == SKILL_EFFECT_LOWER_WEAPON_RANK_CRIT
            || defs[i].effectKind == SKILL_EFFECT_LOW_HP_HIT_AVOID
            || defs[i].effectKind == SKILL_EFFECT_IMPASSABLE_TERRAIN_SPEED
            || defs[i].effectKind == SKILL_EFFECT_ALLIED_LINE_DEFENSE
            || defs[i].effectKind == SKILL_EFFECT_COUNTER_DAMAGE_PERCENT
            || defs[i].effectKind == SKILL_EFFECT_STATIONARY_HIT
            || defs[i].effectKind == SKILL_EFFECT_OPPOSITE_STYLE_SPEED
            || defs[i].effectKind == SKILL_EFFECT_STAFF_HEAL_SHARE
            || defs[i].effectKind == SKILL_EFFECT_PHYSICAL_DAMAGE_REDUCTION
            || defs[i].effectKind == SKILL_EFFECT_TOME_FOE_POWER_PERCENT
            || defs[i].effectKind == SKILL_EFFECT_OWN_POWER_PERCENT
            || defs[i].effectKind == SKILL_EFFECT_DEFENSE_PIERCE_PERCENT
            || (defs[i].effectKind >= SKILL_EFFECT_MERCILESS && defs[i].effectKind < SKILL_EFFECT_COUNT)
            || defs[i].effectKind == SKILL_EFFECT_SELF_HEAL_POWER
            || defs[i].effectKind == SKILL_EFFECT_ALLY_ATTACKED_POWER
            || defs[i].effectKind == SKILL_EFFECT_FEMALE_ALLY_HIT_AVOID
            || defs[i].effectKind == SKILL_EFFECT_DEFEAT_GOLD)
        {
            if (defs[i].bonus <= 0)
                return SKILL_CATALOG_BAD_CONFIG;
        }
        else if (defs[i].effectKind == SKILL_EFFECT_CLASS_GROWTH)
        {
            if (defs[i].bonus <= 1)
                return SKILL_CATALOG_BAD_CONFIG;
        }
        else if (defs[i].effectKind == SKILL_EFFECT_MALE_FOE_HIT)
        {
            if (defs[i].bonus >= 0)
                return SKILL_CATALOG_BAD_CONFIG;
        }
        else if (defs[i].effectKind == SKILL_EFFECT_INITIATOR_COUNTER_HIT)
        {
            if (defs[i].bonus <= 0)
                return SKILL_CATALOG_BAD_CONFIG;
        }
        else if (defs[i].bonus != 0)
        {
            return SKILL_CATALOG_BAD_CONFIG;
        }

        for (j = i + 1; j < defCount; j++)
        {
            if (defs[i].skillId == defs[j].skillId)
                return SKILL_CATALOG_DUP_DEF;
        }
    }

    auraError = SkillValidateAuraEffects(grants, grantCount, defs, defCount, auraEffects, auraEffectCount);
    if (auraError != SKILL_CATALOG_OK)
        return auraError;

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].effectKind == SKILL_EFFECT_FEMALE_PAIR_GUARD
            || defs[i].effectKind == SKILL_EFFECT_ADJACENCY_AVOID
            || defs[i].effectKind == SKILL_EFFECT_ADJACENCY_HIT
            || defs[i].effectKind == SKILL_EFFECT_HEAL_RANGE || defs[i].effectKind == SKILL_EFFECT_INITIATOR_AVOID
            || defs[i].effectKind == SKILL_EFFECT_FOE_CRIT || defs[i].effectKind == SKILL_EFFECT_WAIT_DEFENSE
            || defs[i].effectKind == SKILL_EFFECT_MALE_FOE_HIT || defs[i].effectKind == SKILL_EFFECT_SELF_HEAL_POWER
            || defs[i].effectKind == SKILL_EFFECT_SHARED_ITEM_HEAL
            || defs[i].effectKind == SKILL_EFFECT_ITEM_HEAL_AURA
            || defs[i].effectKind == SKILL_EFFECT_ALLY_ATTACKED_POWER
            || defs[i].effectKind == SKILL_EFFECT_FEMALE_ALLY_HIT_AVOID
            || defs[i].effectKind == SKILL_EFFECT_DEFEAT_GOLD
            || defs[i].effectKind == SKILL_EFFECT_WAIT_RESISTANCE
            || defs[i].effectKind == SKILL_EFFECT_WAIT_STRENGTH
            || defs[i].effectKind == SKILL_EFFECT_CHAIN_ATTACK_BONUS
            || defs[i].effectKind == SKILL_EFFECT_INITIATOR_HIT_PENALTY
            || defs[i].effectKind == SKILL_EFFECT_NEARBY_HIT_AVOID
            || defs[i].effectKind == SKILL_EFFECT_FOE_CRIT_AURA
            || defs[i].effectKind == SKILL_EFFECT_MEAL_REPLACEMENT
            || defs[i].effectKind == SKILL_EFFECT_CONVOY_ACCESS
            || defs[i].effectKind == SKILL_EFFECT_KNIFE_MOVEMENT_PENALTY
            || defs[i].effectKind == SKILL_EFFECT_ENGAGE_METER_REDUCTION
            || defs[i].effectKind == SKILL_EFFECT_FULL_HP_CHAIN_STRIKE
            || defs[i].effectKind == SKILL_EFFECT_ALLY_MOVEMENT_COST
            || defs[i].effectKind == SKILL_EFFECT_ADJACENT_ALLY_TRADEOFF
            || defs[i].effectKind == SKILL_EFFECT_RECENT_OPPONENT_HIT
            || defs[i].effectKind == SKILL_EFFECT_MALE_FOE_AVOID
            || defs[i].effectKind == SKILL_EFFECT_TERRAIN_AVOID_CRIT
            || defs[i].effectKind == SKILL_EFFECT_LOWER_WEAPON_RANK_CRIT
            || defs[i].effectKind == SKILL_EFFECT_LOW_HP_HIT_AVOID
            || defs[i].effectKind == SKILL_EFFECT_IMPASSABLE_TERRAIN_SPEED
            || defs[i].effectKind == SKILL_EFFECT_ALLIED_LINE_DEFENSE
            || defs[i].effectKind == SKILL_EFFECT_COUNTER_DAMAGE_PERCENT
            || defs[i].effectKind == SKILL_EFFECT_STATIONARY_HIT
            || defs[i].effectKind == SKILL_EFFECT_OPPOSITE_STYLE_SPEED
            || defs[i].effectKind == SKILL_EFFECT_STAFF_HEAL_SHARE
            || defs[i].effectKind == SKILL_EFFECT_PHYSICAL_DAMAGE_REDUCTION
            || defs[i].effectKind == SKILL_EFFECT_TOME_FOE_POWER_PERCENT
            || defs[i].effectKind == SKILL_EFFECT_OWN_POWER_PERCENT
            || defs[i].effectKind == SKILL_EFFECT_DEFENSE_PIERCE_PERCENT
            || (defs[i].effectKind >= SKILL_EFFECT_MERCILESS && defs[i].effectKind < SKILL_EFFECT_COUNT)
            || defs[i].effectKind == SKILL_EFFECT_CLASS_GROWTH
            || defs[i].effectKind == SKILL_EFFECT_INITIATOR_COUNTER_HIT
            || defs[i].effectKind == SKILL_EFFECT_MIXED_PAIR_ATTACK)
        {
            for (j = 0; j < grantCount; j++)
            {
                if (grants[j].skillId == defs[i].skillId)
                    break;
            }
            if (j == grantCount)
                return SKILL_CATALOG_BAD_REF;
        }
    }

    if (critEffects != NULL && critEffectCount > 0)
    {
        for (i = 0; i < critEffectCount; i++)
        {
            if (critEffects[i].skillId == 0)
                return SKILL_CATALOG_BAD_ID;

            for (j = i + 1; j < critEffectCount; j++)
            {
                if (critEffects[i].skillId == critEffects[j].skillId)
                    return SKILL_CATALOG_DUP_EFFECT;
            }
        }

        for (i = 0; i < critEffectCount; i++)
        {
            for (j = 0; j < defCount; j++)
            {
                if (defs[j].skillId == critEffects[i].skillId)
                    break;
            }
            if (j == defCount)
                return SKILL_CATALOG_BAD_REF;
            if (defs[j].effectKind == SKILL_EFFECT_FOE_CRIT)
            {
                if (!SkillOpponentCritEffectValid(&critEffects[i]))
                    return SKILL_CATALOG_BAD_CONFIG;
            }
            else if (defs[j].effectKind != SKILL_EFFECT_RAW_CRIT)
                return SKILL_CATALOG_BAD_REF;
            else if (critEffects[i].conditionKind == SKILL_COND_RECENT_OPPONENT)
                return SKILL_CATALOG_BAD_CONFIG;
        }
    }

    for (i = 0; i < defCount; i++)
    {
        if (defs[i].effectKind == SKILL_EFFECT_RAW_CRIT || defs[i].effectKind == SKILL_EFFECT_FOE_CRIT)
        {
            for (j = 0; j < critEffectCount; j++)
            {
                if (critEffects != NULL && critEffects[j].skillId == defs[i].skillId)
                    break;
            }
            if (j == critEffectCount)
                return SKILL_CATALOG_BAD_REF;
        }
        else if (SkillIsAdjacencyEffect(defs[i].effectKind))
        {
            for (j = 0; j < adjacencyEffectCount; j++)
            {
                if (adjacencyEffects != NULL && adjacencyEffects[j].skillId == defs[i].skillId)
                    break;
            }
            if (j == adjacencyEffectCount)
                return SKILL_CATALOG_BAD_REF;
        }
        else if (defs[i].effectKind == SKILL_EFFECT_ISOLATION)
        {
            for (j = 0; j < isolationEffectCount; j++)
            {
                if (isolationEffects != NULL && isolationEffects[j].skillId == defs[i].skillId)
                    break;
            }
            if (j == isolationEffectCount)
                return SKILL_CATALOG_BAD_REF;
        }
    }

    if (adjacencyEffects != NULL && adjacencyEffectCount > 0)
    {
        for (i = 0; i < adjacencyEffectCount; i++)
        {
            if (adjacencyEffects[i].skillId == 0)
                return SKILL_CATALOG_BAD_ID;

            for (j = i + 1; j < adjacencyEffectCount; j++)
            {
                if (adjacencyEffects[i].skillId == adjacencyEffects[j].skillId)
                    return SKILL_CATALOG_DUP_EFFECT;
            }
        }

        for (i = 0; i < adjacencyEffectCount; i++)
        {
            for (j = 0; j < defCount; j++)
            {
                if (defs[j].skillId == adjacencyEffects[i].skillId)
                    break;
            }
            if (j == defCount || !SkillIsAdjacencyEffect(defs[j].effectKind))
                return SKILL_CATALOG_BAD_REF;
            if (defs[j].effectKind == SKILL_EFFECT_ADJACENCY_HIT && adjacencyEffects[i].partnerCharId > 0xFF)
                return SKILL_CATALOG_BAD_CONFIG;
        }

        for (i = 0; i < adjacencyEffectCount; i++)
        {
            if (adjacencyEffects[i].partnerCharId == 0 || adjacencyEffects[i].bonus <= 0)
                return SKILL_CATALOG_BAD_CONFIG;
        }
    }

    if (phaseEffects != NULL && phaseEffectCount > 0)
    {
        for (i = 0; i < phaseEffectCount; i++)
        {
            if (phaseEffects[i].skillId == 0)
                return SKILL_CATALOG_BAD_ID;

            for (j = i + 1; j < phaseEffectCount; j++)
            {
                if (phaseEffects[i].skillId == phaseEffects[j].skillId)
                    return SKILL_CATALOG_DUP_EFFECT;
            }
        }

        for (i = 0; i < phaseEffectCount; i++)
        {
            for (j = 0; j < defCount; j++)
            {
                if (defs[j].skillId == phaseEffects[i].skillId)
                    break;
            }
            if (j == defCount || defs[j].effectKind != SKILL_EFFECT_PHASE_HEAL)
                return SKILL_CATALOG_BAD_REF;
        }

        for (i = 0; i < phaseEffectCount; i++)
        {
            const struct SkillPhaseConfig * config = &phaseEffects[i].config;

            if (!SkillPhaseConfigIsValid(config))
                return SKILL_CATALOG_BAD_CONFIG;
        }

        for (i = 0; i < defCount; i++)
        {
            s8 granted;
            s32 k;

            if (defs[i].effectKind != SKILL_EFFECT_PHASE_HEAL)
                continue;

            granted = 0;
            for (k = 0; k < grantCount; k++)
            {
                if (grants != NULL && grants[k].skillId == defs[i].skillId)
                {
                    granted = 1;
                    break;
                }
            }
            if (!granted)
                continue;

            for (j = 0; j < phaseEffectCount; j++)
            {
                if (phaseEffects[j].skillId == defs[i].skillId)
                    break;
            }
            if (j == phaseEffectCount)
                return SKILL_CATALOG_BAD_REF;
        }
    }

    {
        enum SkillCatalogError isolationError = SkillValidateIsolationEffects(isolationEffects, isolationEffectCount, defs, defCount);
        if (isolationError != SKILL_CATALOG_OK)
            return isolationError;
    }

    {
        enum SkillCatalogError guardError = SkillValidatePairGuards(defs, defCount, guards, guardCount);
        if (guardError != SKILL_CATALOG_OK)
            return guardError;
    }

    {
        enum SkillCatalogError attackError = SkillValidatePairAttacks(defs, defCount, attacks, attackCount);
        if (attackError != SKILL_CATALOG_OK)
            return attackError;
    }

    return SkillValidateInitiatorEffects(defs, defCount, initiatorEffects, initiatorEffectCount);
}

enum SkillCatalogError SkillValidateFullCatalogWithPairGuardsAndAura(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillCritEffect * critEffects, s32 critEffectCount,
    const struct SkillPhaseEffect * phaseEffects, s32 phaseEffectCount,
    const struct SkillAdjacencyEffect * adjacencyEffects, s32 adjacencyEffectCount,
    const struct SkillIsolationEffect * isolationEffects, s32 isolationEffectCount,
    const struct SkillInitiatorEffect * initiatorEffects, s32 initiatorEffectCount,
    const struct SkillPairGuardEffect * guards, s32 guardCount,
    const struct SkillAuraEffect * auraEffects, s32 auraEffectCount)
{
    return SkillValidateFullCatalogWithPairEffectsAndAura(
        grants, grantCount, defs, defCount, critEffects, critEffectCount,
        phaseEffects, phaseEffectCount, adjacencyEffects, adjacencyEffectCount,
        isolationEffects, isolationEffectCount, initiatorEffects, initiatorEffectCount,
        guards, guardCount, NULL, 0, auraEffects, auraEffectCount);
}

static enum SkillCatalogError SkillValidateIsolationEffects(
    const struct SkillIsolationEffect * isolationEffects, s32 isolationEffectCount,
    const struct SkillDef * defs, s32 defCount)
{
    s32 i;
    s32 j;

    if (isolationEffects == NULL || isolationEffectCount <= 0)
        return SKILL_CATALOG_OK;

    for (i = 0; i < isolationEffectCount; i++)
    {
        if (isolationEffects[i].skillId == 0)
            return SKILL_CATALOG_BAD_ID;

        for (j = i + 1; j < isolationEffectCount; j++)
        {
            if (isolationEffects[i].skillId == isolationEffects[j].skillId)
                return SKILL_CATALOG_DUP_EFFECT;
        }
    }

    for (i = 0; i < isolationEffectCount; i++)
    {
        for (j = 0; j < defCount; j++)
        {
            if (defs[j].skillId == isolationEffects[i].skillId)
                break;
        }
        if (j == defCount || defs[j].effectKind != SKILL_EFFECT_ISOLATION)
            return SKILL_CATALOG_BAD_REF;
    }

    for (i = 0; i < isolationEffectCount; i++)
    {
        if (isolationEffects[i].hitBonus == 0 || isolationEffects[i].avoidBonus == 0)
            return SKILL_CATALOG_BAD_CONFIG;
    }

    return SKILL_CATALOG_OK;
}

enum SkillCatalogError SkillValidateCatalogWithPhase(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillCritEffect * critEffects, s32 critEffectCount,
    const struct SkillPhaseEffect * phaseEffects, s32 phaseEffectCount)
{
    return SkillValidateFullCatalog(
        grants, grantCount, defs, defCount,
        critEffects, critEffectCount, phaseEffects, phaseEffectCount, NULL, 0, NULL, 0, NULL, 0);
}

enum SkillCatalogError SkillValidateCatalogWithAdjacency(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillCritEffect * critEffects, s32 critEffectCount,
    const struct SkillPhaseEffect * phaseEffects, s32 phaseEffectCount,
    const struct SkillAdjacencyEffect * adjacencyEffects, s32 adjacencyEffectCount)
{
    return SkillValidateFullCatalog(
        grants, grantCount, defs, defCount,
        critEffects, critEffectCount, phaseEffects, phaseEffectCount,
        adjacencyEffects, adjacencyEffectCount, NULL, 0, NULL, 0);
}

enum SkillCatalogError SkillValidateCatalogWithAdjacencyAndIsolation(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillCritEffect * critEffects, s32 critEffectCount,
    const struct SkillPhaseEffect * phaseEffects, s32 phaseEffectCount,
    const struct SkillAdjacencyEffect * adjacencyEffects, s32 adjacencyEffectCount,
    const struct SkillIsolationEffect * isolationEffects, s32 isolationEffectCount)
{
    return SkillValidateFullCatalog(
        grants, grantCount, defs, defCount,
        critEffects, critEffectCount, phaseEffects, phaseEffectCount,
        adjacencyEffects, adjacencyEffectCount,
        isolationEffects, isolationEffectCount, NULL, 0);
}
