#ifndef ENGINE_MECHANICS_SKILL_CONDITION_H
#define ENGINE_MECHANICS_SKILL_CONDITION_H

#include "gba/types.h"
#include "engine_mechanics/skill_phase.h"

#define SKILL_SPECIAL_DANCE_BONUS 3

enum
{
    SKILL_GRANT_CHARACTER,
    SKILL_GRANT_CLASS,
};

enum
{
    SKILL_COND_ALWAYS,
    SKILL_COND_WOUNDED,
    SKILL_COND_RECENT_OPPONENT,
};

struct SkillGrant
{
    u8 source;  // SKILL_GRANT_*
    u16 ownerId;
    u16 skillId;
};

enum
{
    SKILL_EFFECT_RAW_CRIT,
    SKILL_EFFECT_PHASE_HEAL,
    SKILL_EFFECT_ADJACENCY_CRIT,
    SKILL_EFFECT_ISOLATION,
    SKILL_EFFECT_HEAL_RANGE,
    SKILL_EFFECT_INITIATOR_AVOID,
    SKILL_EFFECT_FOE_CRIT,
    SKILL_EFFECT_WAIT_DEFENSE,
    SKILL_EFFECT_FEMALE_PAIR_GUARD,
    SKILL_EFFECT_ADJACENCY_AVOID,
    SKILL_EFFECT_MALE_FOE_HIT,
    SKILL_EFFECT_ADJACENT_AURA,
    SKILL_EFFECT_SELF_HEAL_POWER,
    SKILL_EFFECT_CLASS_GROWTH,
    SKILL_EFFECT_INITIATOR_COUNTER_HIT,
    SKILL_EFFECT_MIXED_PAIR_ATTACK,
    SKILL_EFFECT_SHARED_ITEM_HEAL,
    SKILL_EFFECT_ITEM_HEAL_AURA,
    SKILL_EFFECT_ALLY_ATTACKED_POWER,
    SKILL_EFFECT_FEMALE_ALLY_HIT_AVOID,
    SKILL_EFFECT_DEFEAT_GOLD,
    SKILL_EFFECT_WAIT_RESISTANCE,
    SKILL_EFFECT_CHAIN_ATTACK_BONUS,
    SKILL_EFFECT_INITIATOR_HIT_PENALTY,
    SKILL_EFFECT_NEARBY_HIT_AVOID,
    SKILL_EFFECT_FOE_CRIT_AURA,
    SKILL_EFFECT_MEAL_REPLACEMENT,
    SKILL_EFFECT_WAIT_STRENGTH,
    SKILL_EFFECT_ADJACENT_ALLY_TRADEOFF,
    SKILL_EFFECT_RECENT_OPPONENT_HIT,
    SKILL_EFFECT_MALE_FOE_AVOID,
    SKILL_EFFECT_TERRAIN_AVOID_CRIT,
    SKILL_EFFECT_ADJACENCY_HIT,
    SKILL_EFFECT_LOWER_WEAPON_RANK_CRIT,
    SKILL_EFFECT_LOW_HP_HIT_AVOID,
    SKILL_EFFECT_IMPASSABLE_TERRAIN_SPEED,
    SKILL_EFFECT_ALLIED_LINE_DEFENSE,
    SKILL_EFFECT_COUNTER_DAMAGE_PERCENT,
    SKILL_EFFECT_FULL_HP_CHAIN_STRIKE,
    SKILL_EFFECT_STATIONARY_HIT,
    SKILL_EFFECT_OPPOSITE_STYLE_SPEED,
    SKILL_EFFECT_ALLY_MOVEMENT_COST,
    SKILL_EFFECT_CONVOY_ACCESS,
    SKILL_EFFECT_STAFF_HEAL_SHARE,
    SKILL_EFFECT_ENGAGE_METER_REDUCTION,
    SKILL_EFFECT_PHYSICAL_DAMAGE_REDUCTION,
    SKILL_EFFECT_TOME_FOE_POWER_PERCENT,
    SKILL_EFFECT_KNIFE_MOVEMENT_PENALTY,
    SKILL_EFFECT_OWN_POWER_PERCENT,
    SKILL_EFFECT_DEFENSE_PIERCE_PERCENT,
    SKILL_EFFECT_MERCILESS,
    SKILL_EFFECT_NO_DISTRACTIONS,
    SKILL_EFFECT_PASS,
    SKILL_EFFECT_PINCER_ATTACK,
    SKILL_EFFECT_PIVOT,
    SKILL_EFFECT_REFORGE,
    SKILL_EFFECT_RUN_THROUGH,
    SKILL_EFFECT_SANDSTORM,
    SKILL_EFFECT_SELF_HEALING,
    SKILL_EFFECT_SMASH_PLUS,
    SKILL_EFFECT_SOL,
    SKILL_EFFECT_SOULBLADE,
    SKILL_EFFECT_SPECIAL_DANCE,
    SKILL_EFFECT_SPELL_HARMONY,
    SKILL_EFFECT_SWAP,
    SKILL_EFFECT_WORLD_TREE,
    SKILL_EFFECT_COUNT,
};

/* Defeat-gold definitions store hundreds of gold in SkillDef.bonus. */
#define SKILL_DEFEAT_GOLD_FACTOR 100

struct SkillDef
{
    u16 skillId;
    u8 effectKind; // SKILL_EFFECT_*
    s8 bonus;
};

#define SKILL_HEAL_RANGE_MIN_BONUS 1
#define SKILL_HEAL_RANGE_MAX_BONUS 8
#define SKILL_SHARED_ITEM_HEAL_MIN_BONUS 1
#define SKILL_SHARED_ITEM_HEAL_MAX_BONUS 100
#define SKILL_ITEM_HEAL_AURA_MIN_BONUS 1
#define SKILL_ITEM_HEAL_AURA_MAX_BONUS 100

struct SkillItemHealAuraCandidate
{
    u16 charId;
    u16 classId;
};

struct SkillCritEffect
{
    u16 skillId;
    s8 rawCritBonus;
    u8 conditionKind; // SKILL_COND_*
};

struct SkillAdjacencyEffect
{
    u16 skillId;
    s8 bonus;
    u16 partnerCharId;
};

static inline s8 SkillIsAdjacencyEffect(u8 kind)
{
    return kind == SKILL_EFFECT_ADJACENCY_CRIT || kind == SKILL_EFFECT_ADJACENCY_AVOID
        || kind == SKILL_EFFECT_ADJACENCY_HIT;
}

struct SkillIsolationEffect
{
    u16 skillId;
    s8 hitBonus;
    s8 avoidBonus;
};

struct SkillInitiatorEffect
{
    u16 skillId;
    s8 foeAvoid;
};

struct SkillPairGuardEffect
{
    u16 skillId;
    u8 range;
    u8 reduction;
};

struct SkillPairAttackEffect
{
    u16 skillId;
    u8 range;
    s8 attackBonus;
};

struct SkillAuraEffect
{
    u16 skillId;
    s8 attackBonus;
    s8 defenseBonus;
};

struct SkillCritContext
{
    u16 charId;
    u16 classId;
    s8 currentHp;
    s8 effectiveMaxHp;
};

#define SKILL_MAX_UNIQUE_IDS 8

#define SKILL_TRACE_CAPACITY 16

enum
{
    SKILL_TRACE_GRANT_MATCH,
    SKILL_TRACE_CONDITION,
    SKILL_TRACE_DUPLICATE,
    SKILL_TRACE_INVALID_REF,
    SKILL_TRACE_RAW_DELTA,
};

struct SkillTraceEvent
{
    u8 kind;  // SKILL_TRACE_*
    u16 skillId;
    s32 value; // running raw delta at the moment of the event
};

struct SkillTraceBuffer
{
    u8 count;
    u8 overflow;
    struct SkillTraceEvent events[SKILL_TRACE_CAPACITY];
};

enum SkillCatalogError
{
    SKILL_CATALOG_OK,
    SKILL_CATALOG_BAD_REF,
    SKILL_CATALOG_DUP_DEF,
    SKILL_CATALOG_DUP_EFFECT,
    SKILL_CATALOG_BAD_ARG,
    SKILL_CATALOG_BAD_ID,
    SKILL_CATALOG_BAD_KIND,
    SKILL_CATALOG_BAD_CONFIG,
};


s8 SkillUnitHasSkill(const struct SkillGrant * grants, s32 grantCount, u16 charId, u16 classId, u16 skillId);
s32 SkillEvalRawCritBonus(const struct SkillGrant * grants, s32 grantCount, const struct SkillDef * defs, s32 defCount, const struct SkillCritEffect * critEffects, s32 critEffectCount, const struct SkillCritContext * ctx, struct SkillTraceBuffer * trace);
s32 SkillEffectiveMaxHp(s32 battleMaxHp, s32 equippedWeaponBonus, s32 combatWeaponBonus);
s8 SkillIsWounded(s32 currentHp, s32 effectiveMaxHp);

enum SkillCatalogError SkillValidateCatalog(const struct SkillGrant * grants, s32 grantCount, const struct SkillDef * defs, s32 defCount, const struct SkillCritEffect * critEffects, s32 critEffectCount);
enum SkillCatalogError SkillValidateCatalogWithPhase(const struct SkillGrant * grants, s32 grantCount, const struct SkillDef * defs, s32 defCount, const struct SkillCritEffect * critEffects, s32 critEffectCount, const struct SkillPhaseEffect * phaseEffects, s32 phaseEffectCount);
enum SkillCatalogError SkillValidateCatalogWithAdjacency(const struct SkillGrant * grants, s32 grantCount, const struct SkillDef * defs, s32 defCount, const struct SkillCritEffect * critEffects, s32 critEffectCount, const struct SkillPhaseEffect * phaseEffects, s32 phaseEffectCount, const struct SkillAdjacencyEffect * adjacencyEffects, s32 adjacencyEffectCount);
enum SkillCatalogError SkillValidateCatalogWithAdjacencyAndIsolation(const struct SkillGrant * grants, s32 grantCount, const struct SkillDef * defs, s32 defCount, const struct SkillCritEffect * critEffects, s32 critEffectCount, const struct SkillPhaseEffect * phaseEffects, s32 phaseEffectCount, const struct SkillAdjacencyEffect * adjacencyEffects, s32 adjacencyEffectCount, const struct SkillIsolationEffect * isolationEffects, s32 isolationEffectCount);

s32 SkillClassGrowthMultiplier(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId);

s32 SkillEnergizedBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 energized);

s32 SkillGetBehindMeBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 active);

s32 SkillKnightlyEscortBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId);

// For repeated lookups after full catalog validation and unit identity checks.
s32 SkillKnightlyEscortBonusFromValidCatalog(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId);

/* Returns the strongest matching defeat-gold bonus in hundreds of gold. */
s32 SkillMakeAKillingBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId);

s32 SkillSharedItemHealAmount(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 hpGain);

s32 SkillItemHealAuraAmount(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillItemHealAuraCandidate * candidates, s32 candidateCount,
    s32 baseAmount);

s32 SkillWaitDefenseBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 waited);

s32 SkillWaitResistanceBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 waited);

s32 SkillWaitStrengthBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 waited);

s32 SkillMovedToTearsBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 helperCount);

s32 SkillNotQuitePenalty(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 initiates);

s32 SkillPartyAnimalBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 otherCount);

s32 SkillRacketOfSolmPenalty(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId);

s32 SkillSecondsChance(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 luck);

s32 SkillShareSpoilsBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 allyCount);

s32 SkillSingleMindedBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 recentOpponent);

s32 SkillStunningSmilePenalty(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 foeIsFemale);

s32 SkillTrainedToKillBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 terrainAvoid);

s32 SkillWeaponInsightBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 holderRank, s32 foeRank);

s32 SkillWillToWinBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 hpInitial, s32 maxHP);

s32 SkillAirRaidBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 foeCanEnter);

s32 SkillAlliedDefenseBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 between);

s32 SkillBackAtYouBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 damageTaken);

enum { SKILL_HOBBLE_PENALTY = 2 };

s32 SkillHobblePenalty(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId);

s32 SkillGraspingVoidBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 foePower);

s32 SkillIgnisBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 power);

s32 SkillClassEffectBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, u8 kind);

s32 SkillLunaDefense(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 defense);

s32 SkillBraveAssistBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 curHp, s32 maxHp);

s32 SkillCarefulAimBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s8 moved);

enum
{
    SKILL_STYLE_NONE,
    SKILL_STYLE_PHYSICAL,
    SKILL_STYLE_MAGIC,
};

s32 SkillChaosStyleBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 actorStyle, s32 targetStyle);

s32 SkillClearTheWayCost(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 distance, s32 baseCost);
s32 SkillClearTheWayTerrainCost(s32 distance, s32 baseCost);

s32 SkillDivineSpiritCapacity(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId);

s8 SkillHasConvoy(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId);

s32 SkillDiffuseHealerAmount(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 hpGain);

s32 SkillGoldenLotusDamage(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 charId, u16 classId, s32 damage);

s32 SkillOpponentCrit(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillCritEffect * effects, s32 effectCount,
    u16 charId, u16 classId, s8 recentOpponent, s32 crit);

s32 SkillInitiatorCounterHitBonus(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 holderCharId, u16 holderClassId, s8 targetCanCounter, s8 targetHasWeapon);

s32 SkillMaleFoeHit(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    u16 holderCharId, u16 holderClassId, s8 foeFemale, s32 hit);

s32 SkillInitiatorTargetAvoid(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillInitiatorEffect * effects, s32 effectCount,
    u16 charId, u16 classId, s32 avoid);

enum SkillCatalogError SkillValidateAuraEffects(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillAuraEffect * auraEffects, s32 auraEffectCount);

enum SkillCatalogError SkillValidatePairGuards(
    const struct SkillDef * defs, s32 defCount,
    const struct SkillPairGuardEffect * guards, s32 guardCount);

enum SkillCatalogError SkillValidatePairAttacks(
    const struct SkillDef * defs, s32 defCount,
    const struct SkillPairAttackEffect * attacks, s32 attackCount);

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
    const struct SkillAuraEffect * auraEffects, s32 auraEffectCount);

enum SkillCatalogError SkillValidateFullCatalogWithPairGuardsAndAura(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillCritEffect * critEffects, s32 critEffectCount,
    const struct SkillPhaseEffect * phaseEffects, s32 phaseEffectCount,
    const struct SkillAdjacencyEffect * adjacencyEffects, s32 adjacencyEffectCount,
    const struct SkillIsolationEffect * isolationEffects, s32 isolationEffectCount,
    const struct SkillInitiatorEffect * initiatorEffects, s32 initiatorEffectCount,
    const struct SkillPairGuardEffect * guards, s32 guardCount,
    const struct SkillAuraEffect * auraEffects, s32 auraEffectCount);

enum SkillCatalogError SkillValidateFullCatalogWithPairGuards(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillCritEffect * critEffects, s32 critEffectCount,
    const struct SkillPhaseEffect * phaseEffects, s32 phaseEffectCount,
    const struct SkillAdjacencyEffect * adjacencyEffects, s32 adjacencyEffectCount,
    const struct SkillIsolationEffect * isolationEffects, s32 isolationEffectCount,
    const struct SkillInitiatorEffect * initiatorEffects, s32 initiatorEffectCount,
    const struct SkillPairGuardEffect * guards, s32 guardCount);

enum SkillCatalogError SkillValidateFullCatalog(
    const struct SkillGrant * grants, s32 grantCount,
    const struct SkillDef * defs, s32 defCount,
    const struct SkillCritEffect * critEffects, s32 critEffectCount,
    const struct SkillPhaseEffect * phaseEffects, s32 phaseEffectCount,
    const struct SkillAdjacencyEffect * adjacencyEffects, s32 adjacencyEffectCount,
    const struct SkillIsolationEffect * isolationEffects, s32 isolationEffectCount,
    const struct SkillInitiatorEffect * initiatorEffects, s32 initiatorEffectCount);

#endif