#ifndef BMSKILLS_H
#define BMSKILLS_H

#include "engine_mechanics/skill_roster.h"

struct BattleUnit;
struct BattleHit;
struct Unit;

s32 SkillUnitClassBonus(const struct Unit * unit, u8 kind);
s8 SkillClassCombatReady(const struct BattleUnit * actor, const struct BattleUnit * target, u8 kind);

s8 SkillBreakEnabled(void);
s8 SkillTryBreak(const struct BattleUnit * actor, struct BattleUnit * target, int damage, int advantage);
void ApplySkillMerciless(struct BattleUnit * actor, const struct BattleUnit * target);

void SkillApplyReforge(struct BattleUnit * target, int finalX, int finalY);

int SkillSmashDistance(struct BattleUnit * actor, struct BattleUnit * target,
    const struct BattleHit * hits, u8 ** terrain);

enum UnitGrowthStat
{
    UNIT_GROWTH_HP,
    UNIT_GROWTH_POW,
    UNIT_GROWTH_SKL,
    UNIT_GROWTH_SPD,
    UNIT_GROWTH_DEF,
    UNIT_GROWTH_RES,
    UNIT_GROWTH_LCK,
    UNIT_GROWTH_COUNT
};

void SkillGetLevelUpGrowths(const struct Unit * unit, s16 rates[UNIT_GROWTH_COUNT]);

static inline int SkillDeployIdIsLive(u16 depId)
{
    return depId != 0 && depId <= 0xFF;
}

void ApplySkillRawCritBonus(struct BattleUnit *bu);
void ApplySkillPairGuards(struct BattleUnit * actor, struct BattleUnit * target);
void ApplySkillPairCombatEffects(struct BattleUnit * actor, struct BattleUnit * target);
void ApplySkillRawCritBonusWithOther(struct BattleUnit *bu, const struct BattleUnit *other);
void ApplySkillInitiatorEffects(const struct BattleUnit * actor, struct BattleUnit * target);
s8 SkillUnitUsesOpponentHistory(const struct Unit * unit);
void ApplySkillOpponentEffects(struct BattleUnit * actor, struct BattleUnit * target, s8 realCombat);
void ApplySkillDisarmingSigh(struct BattleUnit * actor, struct BattleUnit * target);
void ApplySkillFairFight(struct BattleUnit * actor, struct BattleUnit * target);
void ApplySkillKnightlyEscort(struct BattleUnit * actor, struct BattleUnit * target);
s32 SkillMakeAKillingReward(const struct BattleUnit * actor, const struct BattleUnit * target,
    const struct BattleHit * hit, s8 (*roll)(int));
void ApplySkillDivinelyInspiring(struct BattleUnit * actor, struct BattleUnit * target);
void ApplySkillNotQuite(struct BattleUnit * actor, struct BattleUnit * target);
void ApplySkillPartyAnimal(struct BattleUnit * actor, struct BattleUnit * target);
void ApplySkillRacketOfSolm(struct BattleUnit * actor, struct BattleUnit * target);
void ApplySkillShareSpoils(struct BattleUnit * actor, struct BattleUnit * target);
void ApplySkillStunningSmile(struct BattleUnit * actor, struct BattleUnit * target);
void ApplySkillTrainedToKill(struct BattleUnit * actor, struct BattleUnit * target);
void ApplySkillVerdantFaith(struct BattleUnit * actor, struct BattleUnit * target);
void ApplySkillWeaponInsight(struct BattleUnit * actor, struct BattleUnit * target);
void ApplySkillWillToWin(struct BattleUnit * actor, struct BattleUnit * target);
void ApplySkillCarefulAim(struct BattleUnit * actor, struct BattleUnit * target, s8 moved);
void ApplySkillAirRaid(struct BattleUnit * actor, struct BattleUnit * target);
void ApplySkillChaosStyle(struct BattleUnit * actor, struct BattleUnit * target);
void ApplySkillAlliedDefense(struct BattleUnit * actor, struct BattleUnit * target);
s32 SkillBackAtYouDamage(const struct BattleUnit * actor, const struct BattleUnit * target,
    const struct BattleHit * hits, s32 current, s32 damage, s8 (*roll)(int));
s8 SkillEngageMeterEnabled(void);
int SkillEngageCapacity(const struct Unit * unit);
int SkillEngageCharge(const struct Unit * unit);
int SkillEngageTurns(const struct Unit * unit);
s8 SkillTryEngage(struct Unit * unit);
void SkillEngageStartPlayerPhase(void);
void SkillEngageAfterCombat(const struct BattleUnit * actor, const struct BattleUnit * target);
void SkillApplyHobble(const struct BattleUnit * actor, struct BattleUnit * target,
    const struct BattleHit * hits, s32 count);
void SkillExpireHobble(struct Unit * unit);
s32 SkillResolveGoldenLotus(const struct BattleUnit * attacker, const struct BattleUnit * defender,
    const struct BattleHit * hit, s32 damage, s8 (*roll)(int));
s32 SkillGraspingVoidDamage(const struct BattleUnit * attacker, const struct BattleUnit * defender,
    const struct BattleHit * hit, s32 damage, s8 (*roll)(int));
s32 SkillIgnisDamage(const struct BattleUnit * attacker, const struct BattleUnit * defender,
    const struct BattleHit * hit, s32 damage, s8 (*roll)(int));
s32 SkillLunaDamage(const struct BattleUnit * attacker, const struct BattleUnit * defender,
    const struct BattleHit * hit, s32 damage, s32 attack, s32 defense, s8 (*roll)(int));
s8 SkillUnitHasConvoy(const struct Unit * unit);
s32 SkillUnitBraveAssistBonus(struct Unit * helper);
enum { SKILL_ROSTER_MAX_SLOTS = 62 };
s32 SkillCollectClearTheWayHolders(const struct Unit * mover, u8 * ids, s32 capacity);
s32 SkillMovementCostAt(const struct Unit * mover, int x, int y, s32 baseCost);
void ApplySkillMovedToTears(struct BattleUnit * actor, s32 helperCount);
void SkillOnUnitWait(struct Unit * unit);
void SkillExpireWaitDefense(struct Unit * unit);
s32 SkillUnitWaitDefenseBonus(const struct Unit * unit);
s32 SkillUnitWaitResistanceBonus(const struct Unit * unit);
void SkillOnPackedMealConsumed(struct BattleUnit * bu, s8 (*roll)(int));
s32 SkillUnitWaitStrengthBonus(const struct Unit * unit);
s32 SkillBattleUnitWaitStrengthBonus(const struct BattleUnit * bu, s8 uiStats);
void SkillOnBattleUnitSelfHeal(struct BattleUnit * bu);
void SkillApplyDiffuseHealer(struct BattleUnit * caster, const u8 gains[0x100]);
s32 SkillBattleUnitItemHealAmount(const struct BattleUnit * bu, s32 baseAmount);
void SkillExpireEnergized(struct Unit * unit);
s32 SkillUnitEnergizedBonus(const struct Unit * unit);
s32 SkillBattleUnitEnergizedBonus(const struct BattleUnit * bu, s8 uiStats);
void SkillOnAllyAttacked(const struct BattleUnit * actor, const struct BattleUnit * target, s8 realCombat);
void SkillExpireGetBehindMe(struct Unit * unit);
s32 SkillUnitGetBehindMeBonus(const struct Unit * unit);
s32 SkillBattleUnitGetBehindMeBonus(const struct BattleUnit * bu, s8 uiStats);
s8 StartPhaseSkillHealDisplay(void * proc);

enum SkillRosterResult SkillRosterBuildForFaction(int faction, u16 skillId, struct SkillTargetCandidate * outRoster, s32 rosterCapacity, s32 * outRosterCount, u16 * outOwners, s32 ownerCapacity, s32 * outOwnerCount);

// Big Personality adapters. SkillUnitHasBigPersonality reports whether the
// unit's character or class grants the skill; SkillStaffEffectiveMaxRange
// returns the same effective maximum Manhattan range used by target lists,
// overlays, and AI for one carried item (durability bits included).
s8 SkillUnitHasBigPersonality(struct Unit *unit);
s32 SkillStaffRangeBonus(struct Unit *unit, u16 item);
s32 SkillStaffEffectiveMaxRange(struct Unit *unit, u16 item);

s8 SkillUnitHasPass(const struct Unit * unit);
struct Vec2;
s8 SkillCanUseMoveCommand(struct Unit * actor, u8 kind);
s8 SkillRunThroughCanFinish(struct Unit * actor, u8 ** terrain, int x, int y);
s8 SkillMoveDestination(struct Unit * actor, struct Unit * target, u8 kind, u8 ** terrain, struct Vec2 * dest);

// Reserved on the battle copy only. Remains valid when the forecast has
// consumed the last use or simulated a lethal opening hit.
#define BATTLE_WEAPON_PINCER (1 << 24)

void ApplySkillNoDistractions(struct BattleUnit * actor, const struct BattleUnit * target);
void ApplySkillPincerAttack(struct BattleUnit * actor, const struct BattleUnit * target);
s32 SkillSandstormAttack(const struct BattleUnit * attacker, const struct BattleUnit * defender,
    const struct BattleHit * hit, s32 attack, s32 defense, s8 (*roll)(int));
s32 SkillSolHealing(const struct Unit * unit, s32 damage);
void SkillResolveSol(struct BattleUnit * attacker, const struct BattleUnit * defender,
    struct BattleHit * hit, s32 damage, s8 (*roll)(int));
s32 SkillSoulbladeDefense(const struct BattleUnit * attacker, const struct BattleUnit * defender,
    s8 counter, int itemType, s32 base);
void ApplySkillSpellHarmony(struct BattleUnit * actor, const struct BattleUnit * target);

s8 SkillCanSelfHeal(struct Unit * unit, u16 item);

void SkillApplySpecialDance(struct Unit * user, struct Unit * target);
s32 SkillSpecialDanceBonus(const struct Unit * unit);

s8 SkillWorldTreeSavesUse(const struct BattleUnit * caster, s8 (*roll)(int));

#endif
