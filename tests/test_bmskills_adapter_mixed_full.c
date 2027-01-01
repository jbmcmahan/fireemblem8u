#define MIXED_FULL_TEST_HACK

#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"

#include "fixtures/skill_adapter.h"

static short CritDelta(int depId, s8 x, s8 y)
{
    struct BattleUnit bu = {0};
    bu.unit = sUnits[depId];
    bu.unit.xPos = x;
    bu.unit.yPos = y;
    bu.weapon = 0;
    bu.battleCritRate = 0;
    bu.hpInitial = sUnits[depId].curHP;
    ApplySkillRawCritBonus(&bu);
    return bu.battleCritRate;
}

static short CritDeltaWithOther(int depId, s8 x, s8 y, int otherDepId, s8 otherX, s8 otherY)
{
    struct BattleUnit bu;
    struct BattleUnit other;
    bu.unit = sUnits[depId];
    bu.unit.xPos = x;
    bu.unit.yPos = y;
    bu.weapon = 0;
    bu.battleHitRate = 70;
    bu.battleAvoidRate = 25;
    bu.battleCritRate = 0;
    bu.hpInitial = sUnits[depId].curHP;
    other.unit = sUnits[otherDepId];
    other.unit.xPos = otherX;
    other.unit.yPos = otherY;
    other.weapon = 0;
    other.battleHitRate = 80;
    other.battleAvoidRate = 20;
    other.battleCritRate = 0;
    other.hpInitial = sUnits[otherDepId].curHP;
    ApplySkillRawCritBonusWithOther(&bu, &other);
    return bu.battleCritRate;
}

static void StatsDeltaWithOther(int depId, s8 x, s8 y, int otherDepId, s8 otherX, s8 otherY, short * outHit, short * outAvoid, short * outCrit)
{
    struct BattleUnit bu;
    struct BattleUnit other;
    bu.unit = sUnits[depId];
    bu.unit.xPos = x;
    bu.unit.yPos = y;
    bu.weapon = 0;
    bu.battleHitRate = 70;
    bu.battleAvoidRate = 25;
    bu.battleCritRate = 0;
    bu.hpInitial = sUnits[depId].curHP;
    other.unit = sUnits[otherDepId];
    other.unit.xPos = otherX;
    other.unit.yPos = otherY;
    other.weapon = 0;
    other.battleHitRate = 80;
    other.battleAvoidRate = 20;
    other.battleCritRate = 0;
    other.hpInitial = sUnits[otherDepId].curHP;
    ApplySkillRawCritBonusWithOther(&bu, &other);
    *outHit = bu.battleHitRate;
    *outAvoid = bu.battleAvoidRate;
    *outCrit = bu.battleCritRate;
}

static void HitAvoidDeltaWithOther(int depId, s8 x, s8 y, int otherDepId, s8 otherX, s8 otherY, short * outHit, short * outAvoid)
{
    struct BattleUnit bu;
    struct BattleUnit other;
    bu.unit = sUnits[depId];
    bu.unit.xPos = x;
    bu.unit.yPos = y;
    bu.weapon = 0;
    bu.battleHitRate = 70;
    bu.battleAvoidRate = 25;
    bu.battleCritRate = 0;
    bu.hpInitial = sUnits[depId].curHP;
    other.unit = sUnits[otherDepId];
    other.unit.xPos = otherX;
    other.unit.yPos = otherY;
    other.weapon = 0;
    other.battleHitRate = 80;
    other.battleAvoidRate = 20;
    other.battleCritRate = 0;
    other.hpInitial = sUnits[otherDepId].curHP;
    ApplySkillRawCritBonusWithOther(&bu, &other);
    *outHit = bu.battleHitRate;
    *outAvoid = bu.battleAvoidRate;
}

static void test_mixed_full_isolated_eirika_gets_hit_and_avoid_modifiers(void)
{
    short hit;
    short avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, 20, 20, 0);
    HitAvoidDeltaWithOther(1, 4, 5, 0x82, 4, 7, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(15, avoid);
    HitAvoidDeltaWithOther(0x82, 4, 7, 1, 4, 5, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
}

static void test_mixed_full_blocked_eirika_keeps_raw_stats(void)
{
    short hit;
    short avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, 20, 20, 0);
    SetupUnit(2, CHARACTER_FRANZ, CLASS_CAVALIER, 4, 4, 30, 30, 0);
    HitAvoidDeltaWithOther(1, 4, 5, 0x82, 4, 7, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
}

static void test_mixed_full_adjacency_adds_avoid_and_crit_without_isolation(void)
{
    short hit;
    short avoid;
    short crit;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, 20, 20, 0);
    SetupUnit(2, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 30, 30, 0);
    StatsDeltaWithOther(1, 4, 5, 0x82, 4, 7, &hit, &avoid, &crit);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(32, avoid);
    TEST_ASSERT_EQUAL_INT(5, crit);
    TEST_ASSERT_EQUAL_INT(5, CritDeltaWithOther(1, 4, 5, 0x82, 4, 7));

    StatsDeltaWithOther(2, 4, 4, 0x82, 4, 7, &hit, &avoid, &crit);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(32, avoid);
    TEST_ASSERT_EQUAL_INT(5, crit);
    sCharacterData[2].number = CHARACTER_FRANZ;
    StatsDeltaWithOther(2, 4, 4, 0x82, 4, 7, &hit, &avoid, &crit);
    TEST_ASSERT_EQUAL_INT(32, avoid);
    TEST_ASSERT_EQUAL_INT(0, crit);
}

void setUp(void) {}
void tearDown(void) {}

static void test_mixed_meditation_character_class_and_contemplative_coexist(void)
{
    TEST_ASSERT_EQUAL_INT(23, SKILL_MEDITATION);
    TEST_ASSERT_EQUAL_INT(4, SkillWaitResistanceBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, TRUE));
    TEST_ASSERT_EQUAL_INT(4, SkillWaitResistanceBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_SETH, CLASS_EIRIKA_LORD, TRUE));
    TEST_ASSERT_EQUAL_INT(4, SkillWaitResistanceBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitResistanceBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_SETH, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitResistanceBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, FALSE));

    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, US_HIDDEN);
    SkillOnUnitWait(&sUnits[2]);
    TEST_ASSERT_EQUAL_INT(4, SkillUnitWaitResistanceBonus(&sUnits[2]));
    TEST_ASSERT_EQUAL_INT(2, SkillUnitWaitDefenseBonus(&sUnits[2]));
    SetupUnit(1, CHARACTER_SETH, CLASS_EIRIKA_LORD, 4, 4, 20, 20, 0);
    SkillOnUnitWait(&sUnits[1]);
    TEST_ASSERT_EQUAL_INT(4, SkillUnitWaitResistanceBonus(&sUnits[1]));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitDefenseBonus(&sUnits[1]));
}

static void test_mixed_self_improver_uses_one_wait_for_three_stats(void)
{
    TEST_ASSERT_EQUAL_INT(29, SKILL_SELF_IMPROVER);
    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitStrengthBonus(&sUnits[2]));
    SkillOnUnitWait(&sUnits[2]);
    TEST_ASSERT_EQUAL_INT(4, SkillUnitWaitStrengthBonus(&sUnits[2]));
    TEST_ASSERT_EQUAL_INT(4, SkillUnitWaitResistanceBonus(&sUnits[2]));
    TEST_ASSERT_EQUAL_INT(2, SkillUnitWaitDefenseBonus(&sUnits[2]));
    SkillExpireWaitDefense(&sUnits[2]);
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitStrengthBonus(&sUnits[2]));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitResistanceBonus(&sUnits[2]));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitDefenseBonus(&sUnits[2]));

    SetupUnit(1, CHARACTER_SETH, CLASS_EIRIKA_LORD, 4, 4, 20, 20, 0);
    SkillOnUnitWait(&sUnits[1]);
    TEST_ASSERT_EQUAL_INT(4, SkillUnitWaitStrengthBonus(&sUnits[1]));
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_PALADIN, 4, 5, 16, 16, 0);
    SkillOnUnitWait(&sUnits[2]);
    TEST_ASSERT_EQUAL_INT(4, SkillUnitWaitStrengthBonus(&sUnits[2]));
}

static void test_mixed_meditation_malformed_companion_disables_resistance(void)
{
    struct SkillGrant saved;
    s32 i;
    s32 order;

    for (order = 0; order < 2; order++)
    {
        i = order ? SKILL_MIXED_FULL_GRANTS_COUNT - 1 : 0;
        ResetWorld();
        SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
        saved = sMixedFullGrants[i];
        sMixedFullGrants[i].source = 254;
        SkillOnUnitWait(&sUnits[2]);
        TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitResistanceBonus(&sUnits[2]));
        TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitStrengthBonus(&sUnits[2]));
        sMixedFullGrants[i] = saved;
        SkillExpireWaitDefense(&sUnits[2]);
        SkillOnUnitWait(&sUnits[2]);
        TEST_ASSERT_EQUAL_INT(4, SkillUnitWaitResistanceBonus(&sUnits[2]));
    }
}

static void test_mixed_full_catalog_validates_with_all_effect_tables(void)
{
    TEST_ASSERT_EQUAL_INT(67, SKILL_MIXED_FULL_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(2, SKILL_MIXED_FULL_AURA_COUNT);
    TEST_ASSERT_EQUAL_INT(122, SKILL_MIXED_FULL_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairEffectsAndAura(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        sMixedFullCritEffects, SKILL_MIXED_FULL_CRIT_COUNT,
        sMixedFullPhaseEffects, SKILL_MIXED_FULL_PHASE_COUNT,
        sMixedFullAdjacencyEffects, SKILL_MIXED_FULL_ADJACENCY_COUNT,
        sMixedFullIsolationEffects, SKILL_MIXED_FULL_ISOLATION_COUNT,
        sMixedFullInitiatorEffects, SKILL_MIXED_FULL_INITIATOR_COUNT,
        sMixedFullPairGuardEffects, SKILL_MIXED_FULL_PAIR_GUARD_COUNT,
        sMixedFullPairAttackEffects, SKILL_MIXED_FULL_PAIR_ATTACK_COUNT,
        sMixedFullAuraEffects, SKILL_MIXED_FULL_AURA_COUNT));
}

static void test_mixed_pair_guard_uses_catalog_range_and_reduction_alongside_blood_fury(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 5, 15, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 2, 5, 16, 16, 0);
    SetupUnit(3, CHARACTER_VANESSA, CLASS_PEGASUS_KNIGHT, 1, 5, 16, 16, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 5, 20, 20, 0);
    sCharacterData[2].attributes = CA_FEMALE;
    sClassData[3].attributes = CA_FEMALE;
    actor.unit = sUnits[1];
    target.unit = sUnits[0x82];
    actor.hpInitial = 15;
    target.hpInitial = 20;

    ApplySkillRawCritBonusWithOther(&actor, &target);
    ApplySkillPairGuards(&actor, &target);
    TEST_ASSERT_EQUAL_INT(10, actor.battleCritRate);
    TEST_ASSERT_EQUAL_INT(4, actor.battleDefense);
    TEST_ASSERT_EQUAL_INT(0, target.battleDefense);

    actor.battleDefense = 0;
    actor.unit.yPos++;
    ApplySkillPairGuards(&actor, &target);
    TEST_ASSERT_EQUAL_INT(0, actor.battleDefense);
}

static void test_mixed_full_phase_heals_wounded_seth_once_in_prologue_setup(void)
{
    u16 depId;
    u8 delta;

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);

    TEST_ASSERT_EQUAL_INT(0, StartPhaseSkillHealDisplay((ProcPtr)&sProcDummy));

    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);
    TEST_ASSERT_EQUAL_UINT16(1, sAddHpDepIds[0]);
    TEST_ASSERT_EQUAL_INT(3, sAddHpAmounts[0]);
    TEST_ASSERT_EQUAL_INT(16, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(30, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(1, sProcStartBlockingCalls);
    TEST_ASSERT_EQUAL_INT(1, sDisplayHandoffCount);
    TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayCount(&sCapturedQueue));
    TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayPeekNext(&sCapturedQueue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(1, depId);
    TEST_ASSERT_EQUAL_INT(3, delta);
}

static void test_mixed_full_wounded_seth_adjacent_to_eirika_gets_blood_fury_plus_adjacency(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);

    TEST_ASSERT_EQUAL_INT(15, CritDelta(1, 4, 4));
    TEST_ASSERT_EQUAL_INT(15, CritDeltaWithOther(1, 4, 4, 2, 4, 5));
}

static void test_mixed_full_eirika_adjacent_to_seth_gets_adjacency_only(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);

    TEST_ASSERT_EQUAL_INT(5, CritDelta(2, 4, 5));
    TEST_ASSERT_EQUAL_INT(5, CritDeltaWithOther(2, 4, 5, 1, 4, 4));
}

static void test_mixed_full_full_health_and_distant_seth_get_no_blood_fury(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(5, CritDelta(1, 4, 4));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 5, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(10, CritDelta(1, 4, 4));
}

static void test_mixed_full_rescued_beneficiary_keeps_blood_fury_without_adjacency(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, US_RESCUED | US_HIDDEN);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);

    TEST_ASSERT_EQUAL_INT(10, CritDelta(1, 4, 4));
    TEST_ASSERT_EQUAL_INT(10, CritDeltaWithOther(1, 4, 4, 2, 4, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, US_RESCUED | US_HIDDEN);
    TEST_ASSERT_EQUAL_INT(0, CritDelta(2, 4, 5));
}

static void test_mixed_full_hidden_and_acted_beneficiaries_still_qualify(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, US_HIDDEN);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritDelta(1, 4, 4));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, US_CANTOING);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritDelta(1, 4, 4));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, US_UNSELECTABLE);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritDelta(1, 4, 4));
}

static void test_mixed_full_link_arena_keeps_blood_fury_without_adjacency(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritDelta(1, 4, 4));
    TEST_ASSERT_EQUAL_INT(15, CritDeltaWithOther(1, 4, 4, 2, 4, 5));
    TEST_ASSERT_EQUAL_INT(5, CritDelta(2, 4, 5));
    TEST_ASSERT_EQUAL_INT(5, CritDeltaWithOther(2, 4, 5, 1, 4, 4));

    gBmSt.gameStateBits |= BM_FLAG_LINKARENA;
    TEST_ASSERT_EQUAL_INT(10, CritDelta(1, 4, 4));
    TEST_ASSERT_EQUAL_INT(10, CritDeltaWithOther(1, 4, 4, 2, 4, 5));
    TEST_ASSERT_EQUAL_INT(0, CritDelta(2, 4, 5));
    TEST_ASSERT_EQUAL_INT(0, CritDeltaWithOther(2, 4, 5, 1, 4, 4));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritDelta(1, 4, 4));
    TEST_ASSERT_EQUAL_INT(5, CritDelta(2, 4, 5));
}

static void test_mixed_initiator_penalty_stacks_with_target_isolation(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};
    int blocked;

    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, 20, 20, 0);
    for (blocked = 0; blocked <= 1; blocked++)
    {
        if (blocked)
            SetupUnit(2, CHARACTER_MOULDER, CLASS_MONK, 4, 4, 20, 20, 0);
        actor.unit = sUnits[0x82];
        target.unit = sUnits[1];
        actor.battleAvoidRate = 22;
        target.battleHitRate = 70;
        target.battleAvoidRate = 15;
        ApplySkillRawCritBonusWithOther(&actor, &target);
        ApplySkillRawCritBonusWithOther(&target, &actor);
        ApplySkillInitiatorEffects(&actor, &target);
        TEST_ASSERT_EQUAL_INT(blocked ? 5 : 0, target.battleAvoidRate);
        TEST_ASSERT_EQUAL_INT(blocked ? 70 : 90, target.battleHitRate);
        TEST_ASSERT_EQUAL_INT(22, actor.battleAvoidRate);
    }
    TEST_ASSERT_EQUAL_INT(2, SkillStaffEffectiveMaxRange(&sUnits[2], ITEM_STAFF_HEAL));
}

static void test_charmer_reduces_crit_after_owner_and_adjacency_bonuses(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};

    ResetWorld();
    SkillHistoryReset();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_SETH, CLASS_PALADIN, 4, 6, 12, 30, 0);
    SetupUnit(0x83, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 7, 16, 16, 0);
    actor.unit = sUnits[1];
    target.unit = sUnits[0x82];
    actor.hpInitial = 30;
    target.hpInitial = 12;
    TEST_ASSERT_FALSE(SkillUnitUsesOpponentHistory(&target.unit));
    SkillHistoryRecord(1, 0x82);
    ApplySkillRawCritBonusWithOther(&target, &actor);
    TEST_ASSERT_EQUAL_INT(15, target.battleCritRate);
    ApplySkillOpponentEffects(&actor, &target, FALSE);
    TEST_ASSERT_EQUAL_INT(5, target.battleCritRate);
}

static void test_wait_defense_expires_independently_of_charmer_history(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};

    ResetWorld();
    SkillHistoryReset();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 5, 20, 20, 0);
    SkillHistoryRecord(2, 0x82);
    SkillOnUnitWait(&sUnits[2]);
    actor.unit = sUnits[0x82];
    actor.battleCritRate = 18;
    target.unit = sUnits[2];
    ApplySkillOpponentEffects(&actor, &target, FALSE);
    TEST_ASSERT_EQUAL_INT(8, actor.battleCritRate);
    TEST_ASSERT_EQUAL_INT(2, SkillUnitWaitDefenseBonus(&target.unit));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitDefenseBonus(&actor.unit));
    SkillExpireWaitDefense(&sUnits[2]);
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitDefenseBonus(&sUnits[2]));
    TEST_ASSERT_TRUE(SkillHistoryMatches(2, 0x82));
}

static void test_disarming_sigh_mixed_uses_catalog_amount(void)
{
    struct BattleUnit holder = {0};
    struct BattleUnit foe = {0};

    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 6, 20, 20, 0);
    holder.unit = sUnits[1];
    foe.unit = sUnits[0x82];
    holder.battleHitRate = 80;
    holder.battleAvoidRate = 25;
    holder.battleCritRate = 6;
    foe.battleHitRate = 80;
    foe.battleAvoidRate = 25;
    foe.battleCritRate = 6;
    ApplySkillDisarmingSigh(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(73, foe.battleHitRate);
    TEST_ASSERT_EQUAL_INT(80, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(25, foe.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(6, foe.battleCritRate);
    sCharacterData[0x82].attributes = CA_FEMALE;
    foe.battleHitRate = 80;
    ApplySkillDisarmingSigh(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(80, foe.battleHitRate);
}

static void test_disarming_sigh_mixed_with_charmer_first_and_repeat(void)
{
    struct BattleUnit holder = {0};
    struct BattleUnit foe = {0};

    ResetWorld();
    SkillHistoryReset();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_SETH, CLASS_PALADIN, 4, 6, 20, 20, 0);
    holder.unit = sUnits[1];
    foe.unit = sUnits[0x82];
    holder.battleHitRate = 80;
    foe.battleHitRate = 80;
    foe.battleCritRate = 25;
    ApplySkillOpponentEffects(&holder, &foe, FALSE);
    ApplySkillDisarmingSigh(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(73, foe.battleHitRate);
    TEST_ASSERT_EQUAL_INT(25, foe.battleCritRate);
    TEST_ASSERT_FALSE(SkillHistoryMatches(1, 0x82));
    foe.battleHitRate = 80;
    ApplySkillOpponentEffects(&holder, &foe, TRUE);
    ApplySkillDisarmingSigh(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(73, foe.battleHitRate);
    TEST_ASSERT_EQUAL_INT(25, foe.battleCritRate);
    TEST_ASSERT_TRUE(SkillHistoryMatches(1, 0x82));
    foe.battleHitRate = 80;
    foe.battleCritRate = 25;
    ApplySkillOpponentEffects(&holder, &foe, FALSE);
    ApplySkillDisarmingSigh(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(73, foe.battleHitRate);
    TEST_ASSERT_EQUAL_INT(15, foe.battleCritRate);
}

static void test_malformed_aura_grants_disable_all_companion_bonuses(void)
{
    static const struct SkillDef defs[] =
    {
        { 42, SKILL_EFFECT_ADJACENT_AURA, 0 },
        { 43, SKILL_EFFECT_ADJACENT_AURA, 0 },
    };
    static const struct SkillAuraEffect effects[] = { { 42, 4, 2 }, { 43, 1, 3 } };
    static const struct SkillGrant badGrants[] =
    {
        { 254, CLASS_EIRIKA_LORD, 43 },
        { SKILL_GRANT_CLASS, CLASS_NONE, 43 },
        { SKILL_GRANT_CHARACTER, 0, 43 },
        { SKILL_GRANT_CHARACTER, 0x100, 43 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 44 },
    };
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 },
        { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 43 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 43 },
    };
    struct SkillAdjacencyContext ctx = { 1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, FACTION_BLUE, 1 };
    struct SkillAdjacencyNeighbor ally = { 2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, FACTION_BLUE, 0, 1 };
    struct SkillAuraDelta delta;
    unsigned i;

    SkillEvalAuraDelta(grants, 3, defs, 2, effects, 2, &ctx, &ally, 1, 0, &delta);
    TEST_ASSERT_EQUAL_INT(5, delta.attack);
    TEST_ASSERT_EQUAL_INT(5, delta.defense);
    for (i = 0; i < ARRAY_COUNT(badGrants); i++)
    {
        grants[2] = badGrants[i];
        TEST_ASSERT_NOT_EQUAL(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairGuardsAndAura(
            grants, 3, defs, 2, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, effects, 2));
        SkillEvalAuraDelta(grants, 3, defs, 2, effects, 2, &ctx, &ally, 1, 0, &delta);
        TEST_ASSERT_EQUAL_INT(0, delta.attack);
        TEST_ASSERT_EQUAL_INT(0, delta.defense);
    }

    grants[1] = badGrants[0];
    SkillEvalAuraDelta(grants, 2, defs, 2, effects, 2, &ctx, &ally, 1, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.attack);
    TEST_ASSERT_EQUAL_INT(0, delta.defense);
}

static void EvalMixedAuraDelta(struct SkillAuraDelta * delta)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};
    struct SkillAdjacencyContext ctx;
    struct SkillAdjacencyNeighbor neighbors[6];
    s32 neighborCount;

    actor.unit = sUnits[1];
    target.unit = sUnits[0x81];
    ctx.depId = (u16)(u8)actor.unit.index;
    ctx.charId = UNIT_CHAR_ID(&actor.unit);
    ctx.classId = UNIT_CLASS_ID(&actor.unit);
    ctx.x = actor.unit.xPos;
    ctx.y = actor.unit.yPos;
    ctx.faction = (u8)UNIT_FACTION(&actor.unit);
    ctx.isValid = TRUE;
    SkillAdjacencyCollectNeighbors(&actor, &target, neighbors, 6, &neighborCount);
    SkillEvalAuraDelta(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        sMixedFullAuraEffects, SKILL_MIXED_FULL_AURA_COUNT,
        &ctx, neighbors, neighborCount, (u8)target.unit.index, delta);
}

static void CheckMixedAuraDelta(short attack, short defense)
{
    struct SkillAuraDelta delta;

    EvalMixedAuraDelta(&delta);
    TEST_ASSERT_EQUAL_INT(attack, delta.attack);
    TEST_ASSERT_EQUAL_INT(defense, delta.defense);
}

static void GetMixedAuraBattle(short * attack, short * defense)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};

    actor.unit = sUnits[1];
    actor.battleAttack = 20;
    actor.battleDefense = 10;
    actor.hpInitial = actor.unit.curHP;
    actor.weapon = 1;
    actor.canCounter = 1;
    target.unit = sUnits[0x81];
    target.battleAttack = 12;
    target.battleDefense = 5;
    target.hpInitial = target.unit.curHP;
    ApplySkillDivinelyInspiring(&actor, &target);
    *attack = actor.battleAttack;
    *defense = actor.battleDefense;
}

static void CheckMixedAuraBattle(short attack, short defense)
{
    short actualAttack;
    short actualDefense;

    GetMixedAuraBattle(&actualAttack, &actualDefense);
    TEST_ASSERT_EQUAL_INT(attack, actualAttack);
    TEST_ASSERT_EQUAL_INT(defense, actualDefense);
}

static void test_mixed_fell_protection_character_class_and_duplicate_sources(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 30, 30, 0);
    SetupUnit(0x81, CHARACTER_LYON, CLASS_MAGE, 5, 4, 30, 30, 0);
    SetupUnit(2, CHARACTER_KNOLL, CLASS_SHAMAN, 3, 4, 16, 16, 0);
    CheckMixedAuraDelta(2, 4);
    CheckMixedAuraBattle(22, 14);

    sCharacterData[2].number = CHARACTER_FRANZ;
    CheckMixedAuraDelta(2, 4);
    CheckMixedAuraBattle(22, 14);
    sClassData[2].number = CLASS_CAVALIER;
    CheckMixedAuraDelta(0, 0);
    CheckMixedAuraBattle(20, 10);
    sCharacterData[2].number = CHARACTER_KNOLL;
    CheckMixedAuraDelta(2, 4);
    CheckMixedAuraBattle(22, 14);

    SetupUnit(3, CHARACTER_FRANZ, CLASS_SHAMAN, 4, 3, 16, 16, 0);
    CheckMixedAuraDelta(2, 4);
    CheckMixedAuraBattle(22, 14);
}

static void test_mixed_divinely_inspiring_and_fell_protection_stack_once(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 30, 30, 0);
    SetupUnit(0x81, CHARACTER_LYON, CLASS_MAGE, 5, 4, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    CheckMixedAuraDelta(5, 2);
    CheckMixedAuraBattle(25, 12);

    SetupUnit(3, CHARACTER_KNOLL, CLASS_SHAMAN, 3, 4, 16, 16, 0);
    CheckMixedAuraDelta(7, 6);
    CheckMixedAuraBattle(27, 16);
    SetupUnit(4, CHARACTER_FRANZ, CLASS_SHAMAN, 4, 3, 16, 16, 0);
    CheckMixedAuraDelta(7, 6);
    CheckMixedAuraBattle(27, 16);
}

static void test_mixed_aura_malformed_companion_grants_are_atomic_in_both_orders(void)
{
    struct SkillGrant saved[ARRAY_COUNT(sMixedFullGrants)];
    struct SkillAuraDelta delta;
    enum SkillCatalogError error;
    unsigned i;
    unsigned end;
    unsigned kind;

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 30, 30, 0);
    SetupUnit(0x81, CHARACTER_LYON, CLASS_MAGE, 5, 4, 30, 30, 0);
    SetupUnit(2, CHARACTER_KNOLL, CLASS_SHAMAN, 3, 4, 16, 16, 0);
    SetupUnit(4, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    memcpy(saved, sMixedFullGrants, sizeof(saved));
    CheckMixedAuraDelta(7, 6);

    for (i = 0; i < ARRAY_COUNT(saved); i++)
    {
        if (saved[i].skillId != SKILL_MIXED_FULL_DIVINELY_INSPIRING
            && saved[i].skillId != SKILL_MIXED_FULL_FELL_PROTECTION)
            continue;
        for (end = 0; end < 2; end++)
        {
            unsigned pos = end ? ARRAY_COUNT(saved) - 1 : 0;

            for (kind = 0; kind < 3; kind++)
            {
                struct SkillGrant invalid = saved[i];
                short attack;
                short defense;

                if (kind == 0)
                    invalid.source = 254;
                else
                    invalid.ownerId = kind == 1 ? 0 : 256;
                sMixedFullGrants[i] = saved[pos];
                sMixedFullGrants[pos] = invalid;
                EvalMixedAuraDelta(&delta);
                GetMixedAuraBattle(&attack, &defense);
                error = SkillValidateAuraEffects(
                    sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
                    sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
                    sMixedFullAuraEffects, SKILL_MIXED_FULL_AURA_COUNT);
                memcpy(sMixedFullGrants, saved, sizeof(saved));
                TEST_ASSERT_NOT_EQUAL(SKILL_CATALOG_OK, error);
                TEST_ASSERT_EQUAL_INT(0, delta.attack);
                TEST_ASSERT_EQUAL_INT(0, delta.defense);
                TEST_ASSERT_EQUAL_INT(20, attack);
                TEST_ASSERT_EQUAL_INT(10, defense);
            }
        }
    }
    CheckMixedAuraDelta(7, 6);
    CheckMixedAuraBattle(27, 16);
}

static void test_divinely_inspiring_mixed_uses_catalog_amounts_with_other_skills(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(3, CHARACTER_VANESSA, CLASS_PEGASUS_KNIGHT, 4, 6, 16, 16, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 4, 20, 20, 0);
    sCharacterData[2].attributes = CA_FEMALE;
    sClassData[3].attributes = CA_FEMALE;
    actor.unit = sUnits[1];
    actor.battleAttack = 20;
    actor.battleDefense = 10;
    actor.battleAvoidRate = 25;
    actor.hpInitial = 30;
    target.unit = sUnits[0x82];
    target.battleAttack = 20;
    target.battleDefense = 10;
    target.hpInitial = 20;
    ApplySkillRawCritBonusWithOther(&actor, &target);
    ApplySkillPairGuards(&actor, &target);
    ApplySkillDivinelyInspiring(&actor, &target);
    TEST_ASSERT_EQUAL_INT(25, actor.battleAttack);
    TEST_ASSERT_EQUAL_INT(16, actor.battleDefense);
    TEST_ASSERT_EQUAL_INT(32, actor.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(20, target.battleAttack);
    TEST_ASSERT_EQUAL_INT(10, target.battleDefense);

    actor.battleAttack = 20;
    actor.battleDefense = 10;
    sUnits[3].state = US_RESCUED;
    ApplySkillPairGuards(&target, &actor);
    ApplySkillDivinelyInspiring(&target, &actor);
    TEST_ASSERT_EQUAL_INT(20, target.battleAttack);
    TEST_ASSERT_EQUAL_INT(12, actor.battleDefense);
    TEST_ASSERT_EQUAL_INT(25, actor.battleAttack);
}

static void test_disarming_sigh_mixed_with_isolation_modifier(void)
{
    struct BattleUnit target = {0};
    struct BattleUnit holder = {0};

    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_EIRIKA, CLASS_MAGE, 4, 7, 20, 20, 0);
    target.unit = sUnits[1];
    target.battleHitRate = 70;
    target.battleAvoidRate = 25;
    target.battleCritRate = 0;
    target.hpInitial = 30;
    holder.unit = sUnits[0x82];
    holder.battleHitRate = 80;
    ApplySkillRawCritBonusWithOther(&target, &holder);
    TEST_ASSERT_EQUAL_INT(90, target.battleHitRate);
    TEST_ASSERT_EQUAL_INT(15, target.battleAvoidRate);
    ApplySkillDisarmingSigh(&holder, &target);
    TEST_ASSERT_EQUAL_INT(83, target.battleHitRate);
    TEST_ASSERT_EQUAL_INT(15, target.battleAvoidRate);
}

static void test_energized_rejects_invalid_grants_in_either_order(void)
{
    static const struct SkillDef defs[] =
    {
        { 42, SKILL_EFFECT_SELF_HEAL_POWER, 4 },
        { 43, SKILL_EFFECT_SELF_HEAL_POWER, 1 },
    };
    static const struct SkillGrant invalid[] =
    {
        { 254, CLASS_PALADIN, 43 },
        { SKILL_GRANT_CLASS, CLASS_NONE, 43 },
        { SKILL_GRANT_CHARACTER, 0, 43 },
        { SKILL_GRANT_CHARACTER, 0x100, 43 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 44 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 0 },
    };
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 42 },
        { SKILL_GRANT_CLASS, CLASS_PALADIN, 43 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 43 },
    };
    unsigned i;

    TEST_ASSERT_EQUAL_INT(5, SkillEnergizedBonus(grants, 3, defs, 2, CHARACTER_SETH, CLASS_PALADIN, TRUE));
    for (i = 0; i < ARRAY_COUNT(invalid); i++)
    {
        grants[2] = invalid[i];
        TEST_ASSERT_NOT_EQUAL(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 3, defs, 2, NULL, 0));
        TEST_ASSERT_EQUAL_INT(0, SkillEnergizedBonus(grants, 3, defs, 2, CHARACTER_SETH, CLASS_PALADIN, TRUE));
        grants[2] = grants[0];
        grants[0] = invalid[i];
        TEST_ASSERT_EQUAL_INT(0, SkillEnergizedBonus(grants, 3, defs, 2, CHARACTER_SETH, CLASS_PALADIN, TRUE));
        grants[0] = grants[2];
    }
}

static void test_energized_requires_valid_companion_definitions_and_grants(void)
{
    struct SkillDef defs[] =
    {
        { 42, SKILL_EFFECT_SELF_HEAL_POWER, 4 },
        { 43, SKILL_EFFECT_SELF_HEAL_POWER, 1 },
    };
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 42 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 43 },
    };

    TEST_ASSERT_EQUAL_INT(4, SkillEnergizedBonus(grants, 2, defs, 2, CHARACTER_SETH, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillEnergizedBonus(grants, 1, defs, 2, CHARACTER_SETH, CLASS_PALADIN, TRUE));
    defs[1].bonus = -1;
    TEST_ASSERT_EQUAL_INT(0, SkillEnergizedBonus(grants, 2, defs, 2, CHARACTER_SETH, CLASS_PALADIN, TRUE));
}

static void test_energized_mixed_uses_catalog_amount_alongside_contemplative(void)
{
    struct BattleUnit bu = {0};

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);

    sUnits[1].curHP = 23;
    bu.unit = sUnits[1];
    bu.hpInitial = 13;
    bu.weapon = ITEM_VULNERARY;
    SkillOnBattleUnitSelfHeal(&bu);
    TEST_ASSERT_EQUAL_HEX32(US_ENERGIZED, bu.unit.state);
    sUnits[1].state = bu.unit.state;
    TEST_ASSERT_EQUAL_INT(4, SkillUnitEnergizedBonus(&sUnits[1]));
    bu.unit = sUnits[1];
    bu.weapon = ITEM_SWORD_IRON;
    bu.weaponAttributes = IA_WEAPON;
    TEST_ASSERT_EQUAL_INT(4, SkillBattleUnitEnergizedBonus(&bu, FALSE));

    SkillOnUnitWait(&sUnits[2]);
    TEST_ASSERT_EQUAL_INT(2, SkillUnitWaitDefenseBonus(&sUnits[2]));
    SkillExpireEnergized(&sUnits[1]);
    TEST_ASSERT_EQUAL_INT(0, SkillUnitEnergizedBonus(&sUnits[1]));
    TEST_ASSERT_EQUAL_INT(2, SkillUnitWaitDefenseBonus(&sUnits[2]));
    SkillExpireWaitDefense(&sUnits[2]);
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitDefenseBonus(&sUnits[2]));
}

static void test_mixed_generosity_shares_once_and_preserves_energized(void)
{
    struct BattleUnit bu = {0};

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 14, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 3, 16, 0);
    sUnits[1].curHP = 23;
    bu.unit = sUnits[1];
    bu.hpInitial = 14;
    bu.weapon = ITEM_VULNERARY;
    SkillOnBattleUnitSelfHeal(&bu);
    TEST_ASSERT_EQUAL_INT(7, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(4, sAddHpAmounts[0]);
    TEST_ASSERT_EQUAL_HEX32(US_ENERGIZED, bu.unit.state);
    sUnits[1].state = bu.unit.state;
    TEST_ASSERT_EQUAL_INT(4, SkillUnitEnergizedBonus(&sUnits[1]));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 29, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 3, 16, 0);
    sUnits[1].curHP = 30;
    bu.unit = sUnits[1];
    bu.hpInitial = 29;
    bu.weapon = ITEM_VULNERARY;
    SkillOnBattleUnitSelfHeal(&bu);
    TEST_ASSERT_EQUAL_INT(3, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);
    TEST_ASSERT_EQUAL_HEX32(US_ENERGIZED, bu.unit.state);

    ResetWorld();
    SetupUnit(1, CHARACTER_FRANZ, CLASS_PALADIN, 4, 4, 14, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 3, 16, 0);
    sUnits[1].curHP = 23;
    bu.unit = sUnits[1];
    bu.hpInitial = 14;
    bu.weapon = ITEM_VULNERARY;
    SkillOnBattleUnitSelfHeal(&bu);
    TEST_ASSERT_EQUAL_INT(7, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(4, sAddHpAmounts[0]);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_CAVALIER, 4, 4, 14, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 3, 16, 0);
    sUnits[1].curHP = 23;
    bu.unit = sUnits[1];
    bu.hpInitial = 14;
    bu.weapon = ITEM_VULNERARY;
    SkillOnBattleUnitSelfHeal(&bu);
    TEST_ASSERT_EQUAL_INT(7, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(4, sAddHpAmounts[0]);
}

static struct BattleUnit MixedItemUnit(int depId, int hpBefore, u16 item)
{
    struct BattleUnit bu = {0};

    sUnits[depId].curHP = (s8)hpBefore;
    bu.unit = sUnits[depId];
    bu.hpInitial = (s8)hpBefore;
    bu.weapon = item;
    return bu;
}

static void SetupMixedGentleFlower(int holderChar, int holderClass, int holderX, int holderY, int userHp)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, userHp, 30, US_HAS_MOVED);
    SetupUnit(2, holderChar, holderClass, holderX, holderY, 3, 16, US_UNSELECTABLE);
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 1;
    gActiveUnitMoveOrigin.x = 1;
    gActiveUnitMoveOrigin.y = 1;
    sUnits[1].pow = 17;
    sUnits[2].pow = 11;
}

static void ApplyMixedCappedHeal(struct BattleUnit * bu, int depId, s32 amount)
{
    struct Unit * live = GetUnit(depId);
    s32 missing = GetUnitMaxHp(live) - live->curHP;

    if (amount > missing)
        amount = missing;
    live->curHP = (s8)(live->curHP + amount);
    bu->unit.curHP = live->curHP;
}

static s32 UseMixedGentleFlower(struct BattleUnit * bu, int userHp, int holderX, int holderY)
{
    s32 amount;

    SetupMixedGentleFlower(CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, holderX, holderY, userHp);
    *bu = MixedItemUnit(1, userHp, ITEM_VULNERARY);
    amount = SkillBattleUnitItemHealAmount(bu, 10);
    ApplyMixedCappedHeal(bu, 1, amount);
    SkillOnBattleUnitSelfHeal(bu);
    sUnits[1].state = bu->unit.state;
    return amount;
}

static void test_mixed_gentle_flower_character_class_and_duplicate_grants(void)
{
    struct BattleUnit bu;

    SetupMixedGentleFlower(CHARACTER_EIRIKA, CLASS_CAVALIER, 4, 5, 13);
    bu = MixedItemUnit(1, 13, ITEM_VULNERARY);
    TEST_ASSERT_EQUAL_INT(12, SkillBattleUnitItemHealAmount(&bu, 10));

    SetupMixedGentleFlower(CHARACTER_FRANZ, CLASS_EIRIKA_LORD, 4, 5, 13);
    bu = MixedItemUnit(1, 13, ITEM_VULNERARY);
    TEST_ASSERT_EQUAL_INT(12, SkillBattleUnitItemHealAmount(&bu, 10));

    SetupMixedGentleFlower(CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 13);
    bu = MixedItemUnit(1, 13, ITEM_VULNERARY);
    TEST_ASSERT_EQUAL_INT(12, SkillBattleUnitItemHealAmount(&bu, 10));
    SetupUnit(3, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 4, 12, 16, 0);
    bu = MixedItemUnit(1, 13, ITEM_VULNERARY);
    TEST_ASSERT_EQUAL_INT(12, SkillBattleUnitItemHealAmount(&bu, 10));

    SetupMixedGentleFlower(CHARACTER_FRANZ, CLASS_CAVALIER, 4, 5, 13);
    bu = MixedItemUnit(1, 13, ITEM_VULNERARY);
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
}

static void test_mixed_gentle_flower_preserves_cap_sharing_and_energized(void)
{
    struct BattleUnit bu;
    s32 amount;

    amount = UseMixedGentleFlower(&bu, 13, 4, 5);
    TEST_ASSERT_EQUAL_INT(12, amount);
    TEST_ASSERT_EQUAL_INT(25, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(9, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(6, sAddHpAmounts[0]);
    TEST_ASSERT_EQUAL_HEX32(US_HAS_MOVED | US_ENERGIZED, bu.unit.state);
    TEST_ASSERT_EQUAL_HEX32(US_HAS_MOVED | US_ENERGIZED, sUnits[1].state);
    TEST_ASSERT_EQUAL_INT(4, SkillUnitEnergizedBonus(&sUnits[1]));
    TEST_ASSERT_EQUAL_INT(17, sUnits[1].pow);
    TEST_ASSERT_EQUAL_INT(11, sUnits[2].pow);
    TEST_ASSERT_EQUAL_HEX32(US_UNSELECTABLE, sUnits[2].state);
    bu.unit = sUnits[1];
    bu.weapon = ITEM_SWORD_IRON;
    bu.weaponAttributes = IA_WEAPON;
    TEST_ASSERT_EQUAL_INT(4, SkillBattleUnitEnergizedBonus(&bu, FALSE));

    amount = UseMixedGentleFlower(&bu, 23, 4, 5);
    TEST_ASSERT_EQUAL_INT(12, amount);
    TEST_ASSERT_EQUAL_INT(30, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(6, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(3, sAddHpAmounts[0]);
    TEST_ASSERT_EQUAL_HEX32(US_HAS_MOVED | US_ENERGIZED, sUnits[1].state);

    amount = UseMixedGentleFlower(&bu, 29, 4, 5);
    TEST_ASSERT_EQUAL_INT(12, amount);
    TEST_ASSERT_EQUAL_INT(30, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(3, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);
    TEST_ASSERT_EQUAL_HEX32(US_HAS_MOVED | US_ENERGIZED, sUnits[1].state);

    amount = UseMixedGentleFlower(&bu, 13, 4, 6);
    TEST_ASSERT_EQUAL_INT(12, amount);
    TEST_ASSERT_EQUAL_INT(25, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(3, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);
    TEST_ASSERT_EQUAL_HEX32(US_HAS_MOVED | US_ENERGIZED, sUnits[1].state);
}

static void test_mixed_growth_multiplier_uses_only_the_matching_class(void)
{
    s16 rates[UNIT_GROWTH_COUNT];

    TEST_ASSERT_EQUAL_INT(3, SkillClassGrowthMultiplier(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_SETH, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(1, SkillClassGrowthMultiplier(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_EIRIKA, CLASS_PALADIN));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_EIRIKA_LORD, 4, 4, 13, 30, US_ENERGIZED);
    sCharacterData[1].growthPow = 35;
    sClassData[1].growthPow = 45;
    SkillGetLevelUpGrowths(&sUnits[1], rates);
    TEST_ASSERT_EQUAL_INT(125, rates[UNIT_GROWTH_POW]);
    TEST_ASSERT_EQUAL_INT(4, SkillUnitEnergizedBonus(&sUnits[1]));
    sClassData[1].number = CLASS_PALADIN;
    SkillGetLevelUpGrowths(&sUnits[1], rates);
    TEST_ASSERT_EQUAL_INT(35, rates[UNIT_GROWTH_POW]);
}

static void test_fair_fight_mixed_uses_catalog_amount(void)
{
    struct BattleUnit holder = {0};
    struct BattleUnit foe = {0};

    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 6, 20, 20, 0);
    holder.unit = sUnits[1];
    foe.unit = sUnits[0x82];
    holder.weapon = 1;
    holder.canCounter = 1;
    foe.weapon = 2;
    foe.canCounter = 1;
    holder.battleHitRate = 80;
    holder.battleAvoidRate = 25;
    holder.battleCritRate = 6;
    foe.battleHitRate = 80;
    foe.battleAvoidRate = 25;
    foe.battleCritRate = 6;
    ApplySkillFairFight(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(89, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(89, foe.battleHitRate);
    TEST_ASSERT_EQUAL_INT(25, holder.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(6, holder.battleCritRate);
    foe.canCounter = 0;
    holder.battleHitRate = 80;
    foe.battleHitRate = 80;
    ApplySkillFairFight(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(80, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(80, foe.battleHitRate);
}

static void test_fair_fight_mixed_applies_before_disarming_sigh(void)
{
    struct BattleUnit holder = {0};
    struct BattleUnit foe = {0};

    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 6, 20, 20, 0);
    holder.unit = sUnits[1];
    foe.unit = sUnits[0x82];
    holder.weapon = 1;
    holder.canCounter = 1;
    foe.weapon = 2;
    foe.canCounter = 1;
    holder.battleHitRate = 3;
    foe.battleHitRate = 3;
    ApplySkillFairFight(&holder, &foe);
    ApplySkillDisarmingSigh(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(12, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(5, foe.battleHitRate);
}

static void test_fair_fight_stacks_with_isolation_and_blinding_flash_for_one_initiator(void)
{
    struct BattleUnit holder = {0};
    struct BattleUnit foe = {0};

    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, 20, 20, 0);
    holder.unit = sUnits[1];
    foe.unit = sUnits[0x82];
    holder.hpInitial = holder.unit.curHP;
    foe.hpInitial = foe.unit.curHP;
    holder.weapon = 1;
    holder.canCounter = 1;
    foe.weapon = 2;
    foe.canCounter = 1;
    holder.battleHitRate = 70;
    holder.battleAvoidRate = 25;
    foe.battleHitRate = 80;
    foe.battleAvoidRate = 25;

    ApplySkillRawCritBonusWithOther(&holder, &foe);
    ApplySkillRawCritBonusWithOther(&foe, &holder);
    ApplySkillInitiatorEffects(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(90, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(15, holder.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(80, foe.battleHitRate);
    TEST_ASSERT_EQUAL_INT(15, foe.battleAvoidRate);

    ApplySkillFairFight(&holder, &foe);
    ApplySkillDisarmingSigh(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(99, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(82, foe.battleHitRate);
    TEST_ASSERT_EQUAL_INT(15, holder.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(15, foe.battleAvoidRate);
}

static void SetupPairFormation(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 3, 4, 16, 16, 0);
    SetupUnit(3, CHARACTER_VANESSA, CLASS_PEGASUS_KNIGHT, 2, 4, 16, 16, 0);
    SetupUnit(4, CHARACTER_FRANZ, CLASS_CAVALIER, 2, 3, 16, 16, 0);
    SetupUnit(0x81, CHARACTER_LYON, CLASS_MAGE, 5, 4, 20, 20, 0);
    sCharacterData[2].attributes = CA_FEMALE;
    sCharacterData[3].attributes = CA_FEMALE;
}

static struct BattleUnit ResolvePairFormation(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};

    actor.unit = sUnits[1];
    actor.weapon = 1;
    actor.weaponAttributes = IA_WEAPON | IA_MAGIC;
    actor.canCounter = 1;
    actor.battleAttack = 20;
    actor.battleDefense = 10;
    target.unit = sUnits[0x81];
    target.battleAttack = 0xFF;
    target.battleDefense = 5;
    ApplySkillPairCombatEffects(&actor, &target);
    TEST_ASSERT_EQUAL_INT(0xFF, target.battleAttack);
    TEST_ASSERT_EQUAL_INT(5, target.battleDefense);
    return actor;
}

static void test_three_allies_enable_both_pair_effects_once_with_duplicate_grants(void)
{
    struct BattleUnit actor;
    struct BattleUnit target = {0};

    SetupPairFormation();
    actor = ResolvePairFormation();
    TEST_ASSERT_EQUAL_INT(25, actor.battleAttack);
    TEST_ASSERT_EQUAL_INT(14, actor.battleDefense);

    target.unit = sUnits[0x81];
    ApplySkillDivinelyInspiring(&actor, &target);
    TEST_ASSERT_EQUAL_INT(30, actor.battleAttack);
    TEST_ASSERT_EQUAL_INT(16, actor.battleDefense);

    sUnits[4].state = US_DEAD;
    actor = ResolvePairFormation();
    TEST_ASSERT_EQUAL_INT(20, actor.battleAttack);
    TEST_ASSERT_EQUAL_INT(14, actor.battleDefense);

    sUnits[4].state = 0;
    sUnits[2].state = US_RESCUED;
    actor = ResolvePairFormation();
    TEST_ASSERT_EQUAL_INT(25, actor.battleAttack);
    TEST_ASSERT_EQUAL_INT(10, actor.battleDefense);
}

static void test_class_only_pair_attack_uses_configured_range_and_amount(void)
{
    struct BattleUnit actor;

    SetupPairFormation();
    sCharacterData[1].number = CHARACTER_KYLE;
    actor = ResolvePairFormation();
    TEST_ASSERT_EQUAL_INT(25, actor.battleAttack);
    TEST_ASSERT_EQUAL_INT(10, actor.battleDefense);

    sMapRows[4][4] = 0;
    sUnits[1].yPos = 5;
    sMapRows[5][4] = 1;
    actor = ResolvePairFormation();
    TEST_ASSERT_EQUAL_INT(20, actor.battleAttack);
    TEST_ASSERT_EQUAL_INT(10, actor.battleDefense);
}

static void test_invalid_pair_grant_disables_both_bonuses(void)
{
    unsigned i;
    unsigned checked = 0;

    SetupPairFormation();
    for (i = 0; i < ARRAY_COUNT(sMixedFullGrants); i++)
    {
        struct SkillGrant * grant = &sMixedFullGrants[i];
        struct SkillGrant saved = *grant;
        struct BattleUnit actor;

        if (grant->skillId != SKILL_MIXED_FULL_ADMIRATION
            && grant->skillId != SKILL_MIXED_FULL_FAIRY_TALE_FOLK)
            continue;

        grant->ownerId = 0;
        actor = ResolvePairFormation();
        *grant = saved;
        TEST_ASSERT_EQUAL_INT(20, actor.battleAttack);
        TEST_ASSERT_EQUAL_INT(10, actor.battleDefense);
        checked++;
    }
    TEST_ASSERT_EQUAL_INT(3, checked);
}

static void test_get_behind_me_mixed_character_class_and_duplicate_sources(void)
{
    struct BattleUnit bu = {0};

    TEST_ASSERT_EQUAL_INT(20, SKILL_GET_BEHIND_ME);
    TEST_ASSERT_EQUAL_INT(5, SkillGetBehindMeBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, TRUE));
    TEST_ASSERT_EQUAL_INT(5, SkillGetBehindMeBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(5, SkillGetBehindMeBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_SETH, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_FRANZ, CLASS_CAVALIER, TRUE));

    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 4, 16, 16, US_GET_BEHIND_ME);
    bu.unit = sUnits[1];
    bu.weapon = ITEM_SWORD_IRON;
    bu.weaponAttributes = IA_WEAPON;
    TEST_ASSERT_EQUAL_INT(5, SkillBattleUnitGetBehindMeBonus(&bu, FALSE));
    TEST_ASSERT_EQUAL_UINT32(US_GET_BEHIND_ME, bu.unit.state);
}

static void test_get_behind_me_and_energized_stack_and_expire_independently(void)
{
    struct BattleUnit bu = {0};

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30,
              US_ENERGIZED | US_GET_BEHIND_ME | US_WAIT_DEFENSE);
    sUnits[1].pow = 10;
    TEST_ASSERT_EQUAL_INT(4, SkillUnitEnergizedBonus(&sUnits[1]));
    TEST_ASSERT_EQUAL_INT(5, SkillUnitGetBehindMeBonus(&sUnits[1]));
    bu.unit = sUnits[1];
    bu.weapon = ITEM_SWORD_IRON;
    bu.weaponAttributes = IA_WEAPON;
    TEST_ASSERT_EQUAL_INT(4, SkillBattleUnitEnergizedBonus(&bu, FALSE));
    TEST_ASSERT_EQUAL_INT(5, SkillBattleUnitGetBehindMeBonus(&bu, FALSE));
    TEST_ASSERT_EQUAL_INT(9, SkillBattleUnitEnergizedBonus(&bu, FALSE)
                          + SkillBattleUnitGetBehindMeBonus(&bu, FALSE));
    TEST_ASSERT_EQUAL_INT(10, sUnits[1].pow);

    SkillExpireEnergized(&sUnits[1]);
    TEST_ASSERT_EQUAL_HEX32(US_GET_BEHIND_ME | US_WAIT_DEFENSE, sUnits[1].state);
    TEST_ASSERT_EQUAL_INT(0, SkillUnitEnergizedBonus(&sUnits[1]));
    TEST_ASSERT_EQUAL_INT(5, SkillUnitGetBehindMeBonus(&sUnits[1]));
    bu.unit = sUnits[1];
    TEST_ASSERT_EQUAL_INT(0, SkillBattleUnitEnergizedBonus(&bu, FALSE));
    TEST_ASSERT_EQUAL_INT(5, SkillBattleUnitGetBehindMeBonus(&bu, FALSE));

    SkillExpireGetBehindMe(&sUnits[1]);
    bu.unit = sUnits[1];
    TEST_ASSERT_EQUAL_HEX32(US_WAIT_DEFENSE, sUnits[1].state);
    TEST_ASSERT_EQUAL_INT(0, SkillUnitGetBehindMeBonus(&sUnits[1]));
    TEST_ASSERT_EQUAL_INT(0, SkillBattleUnitGetBehindMeBonus(&bu, FALSE));
    SkillExpireWaitDefense(&sUnits[1]);
    TEST_ASSERT_EQUAL_UINT32(0, sUnits[1].state);
}

static void test_knightly_escort_mixed_character_class_and_both_sources(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit foe = {0};
    struct BattleUnit expectedActor;
    struct BattleUnit expectedFoe;

    TEST_ASSERT_EQUAL_INT(21, SKILL_KNIGHTLY_ESCORT);
    TEST_ASSERT_EQUAL_INT(7, SkillKnightlyEscortBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(7, SkillKnightlyEscortBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_EIRIKA, CLASS_CAVALIER));
    TEST_ASSERT_EQUAL_INT(7, SkillKnightlyEscortBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_SETH, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_FRANZ, CLASS_CAVALIER));

    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_VANESSA, CLASS_PEGASUS_KNIGHT, 2, 5, 16, 16, 0);
    SetupUnit(3, CHARACTER_TANA, CLASS_DANCER, 6, 5, 16, 16, 0);
    SetupUnit(0x81, CHARACTER_LYON, CLASS_MAGE, 4, 4, 20, 20, 0);
    sCharacterData[2].attributes = CA_FEMALE;
    sClassData[3].attributes = CA_FEMALE;
    actor.unit = sUnits[1];
    foe.unit = sUnits[0x81];
    actor.hpInitial = actor.unit.curHP;
    foe.hpInitial = foe.unit.curHP;
    actor.weapon = 1;
    foe.weapon = 2;
    actor.canCounter = 1;
    foe.canCounter = 1;
    actor.battleHitRate = 128;
    actor.battleAvoidRate = 23;
    foe.battleHitRate = 128;
    foe.battleAvoidRate = 23;
    expectedActor = actor;
    expectedFoe = foe;
    expectedActor.battleHitRate += 7;
    expectedActor.battleAvoidRate += 7;
    ApplySkillKnightlyEscort(&actor, &foe);
    TEST_ASSERT_TRUE(memcmp(&actor, &expectedActor, sizeof(actor)) == 0);
    TEST_ASSERT_TRUE(memcmp(&foe, &expectedFoe, sizeof(foe)) == 0);
}

static void test_knightly_escort_rejects_an_invalid_companion_grant(void)
{
    struct BattleUnit holder = {0};
    struct BattleUnit foe = {0};
    s32 i;
    u8 source;

    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_VANESSA, CLASS_PEGASUS_KNIGHT, 2, 5, 16, 16, 0);
    SetupUnit(3, CHARACTER_TANA, CLASS_DANCER, 6, 5, 16, 16, 0);
    SetupUnit(0x81, CHARACTER_LYON, CLASS_MAGE, 4, 4, 20, 20, 0);
    sCharacterData[2].attributes = CA_FEMALE;
    sClassData[3].attributes = CA_FEMALE;
    holder.unit = sUnits[1];
    foe.unit = sUnits[0x81];
    holder.hpInitial = holder.unit.curHP;
    foe.hpInitial = foe.unit.curHP;

    for (i = 0; i < SKILL_MIXED_FULL_GRANTS_COUNT; i++)
        if (sMixedFullGrants[i].skillId == SKILL_MIXED_FULL_GET_BEHIND_ME)
            break;
    TEST_ASSERT_TRUE(i < SKILL_MIXED_FULL_GRANTS_COUNT);

    source = sMixedFullGrants[i].source;
    sMixedFullGrants[i].source = 254;
    ApplySkillKnightlyEscort(&holder, &foe);
    sMixedFullGrants[i].source = source;

    TEST_ASSERT_EQUAL_INT(0, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(0, holder.battleAvoidRate);
    ApplySkillKnightlyEscort(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(7, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(7, holder.battleAvoidRate);
}

static void test_knightly_escort_mixed_stacks_with_fair_fight_and_blinding_flash(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit defender = {0};

    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_VANESSA, CLASS_PEGASUS_KNIGHT, 2, 5, 16, 16, 0);
    SetupUnit(3, CHARACTER_TANA, CLASS_DANCER, 6, 5, 16, 16, 0);
    SetupUnit(0x81, CHARACTER_LYON, CLASS_MAGE, 4, 4, 20, 20, 0);
    sCharacterData[2].attributes = CA_FEMALE;
    sClassData[3].attributes = CA_FEMALE;
    actor.unit = sUnits[1];
    defender.unit = sUnits[0x81];
    actor.hpInitial = actor.unit.curHP;
    defender.hpInitial = defender.unit.curHP;
    actor.weapon = 1;
    defender.weapon = 2;
    actor.canCounter = 1;
    defender.canCounter = 1;
    actor.battleHitRate = 128;
    actor.battleAvoidRate = 23;
    defender.battleHitRate = 128;
    defender.battleAvoidRate = 23;
    ApplySkillKnightlyEscort(&actor, &defender);
    ApplySkillFairFight(&actor, &defender);
    TEST_ASSERT_EQUAL_INT(144, actor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(30, actor.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(137, defender.battleHitRate);
    TEST_ASSERT_EQUAL_INT(23, defender.battleAvoidRate);

    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_VANESSA, CLASS_PEGASUS_KNIGHT, 2, 5, 16, 16, 0);
    SetupUnit(3, CHARACTER_TANA, CLASS_DANCER, 6, 5, 16, 16, 0);
    SetupUnit(0x81, CHARACTER_LYON, CLASS_MAGE, 4, 4, 20, 20, 0);
    sCharacterData[2].attributes = CA_FEMALE;
    sClassData[3].attributes = CA_FEMALE;
    actor.unit = sUnits[0x81];
    defender.unit = sUnits[1];
    actor.hpInitial = actor.unit.curHP;
    defender.hpInitial = defender.unit.curHP;
    actor.battleHitRate = 128;
    actor.battleAvoidRate = 23;
    defender.battleHitRate = 128;
    defender.battleAvoidRate = 3;
    ApplySkillKnightlyEscort(&actor, &defender);
    ApplySkillInitiatorEffects(&actor, &defender);
    TEST_ASSERT_EQUAL_INT(135, defender.battleHitRate);
    TEST_ASSERT_EQUAL_INT(0, defender.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(128, actor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(23, actor.battleAvoidRate);
}

static int sMixedKillingRollCalls;
static int sMixedKillingRollThreshold;

static s8 MixedKillingRollSpy(int chance)
{
    sMixedKillingRollCalls++;
    sMixedKillingRollThreshold = chance;
    return 0 < chance;
}

static void PrepareMixedKilling(struct BattleUnit * actor, struct BattleUnit * target, struct BattleHit * hit)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 4, 24, 30, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 9, 22, 0);
    sUnits[1].lck = 21;
    gPlaySt.faction = FACTION_BLUE;
    gPlaySt.partyGoldAmount = 1234;
    memset(actor, 0, sizeof(*actor));
    memset(target, 0, sizeof(*target));
    memset(hit, 0, sizeof(*hit));
    actor->unit = sUnits[1];
    actor->hpInitial = 24;
    actor->weapon = actor->weaponBefore = 0x100 | ITEM_SWORD_IRON;
    actor->weaponAttributes = IA_WEAPON;
    target->unit = sUnits[130];
    target->hpInitial = 9;
    target->unit.curHP = 0;
    target->weapon = target->weaponBefore = 0x100 | ITEM_AXE_IRON;
    target->weaponAttributes = IA_WEAPON;
    hit->info = BATTLE_HIT_INFO_FINISHES | BATTLE_HIT_INFO_KILLS_TARGET;
    hit->hpChange = 9;
    sMixedKillingRollCalls = 0;
    sMixedKillingRollThreshold = -1;
}

static void test_make_a_killing_mixed_character_class_and_duplicate_sources(void)
{
    struct SkillGrant grants[SKILL_MIXED_FULL_GRANTS_COUNT + 1];

    TEST_ASSERT_EQUAL_INT(7, SkillMakeAKillingBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_SETH, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(7, SkillMakeAKillingBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_SETH, CLASS_CAVALIER));
    TEST_ASSERT_EQUAL_INT(7, SkillMakeAKillingBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_FRANZ, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_FRANZ, CLASS_CAVALIER));

    memcpy(grants, sMixedFullGrants, sizeof(sMixedFullGrants));
    grants[SKILL_MIXED_FULL_GRANTS_COUNT] =
        (struct SkillGrant){ SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_MIXED_FULL_MAKE_A_KILLING };
    TEST_ASSERT_EQUAL_INT(7, SkillMakeAKillingBonus(
        grants, SKILL_MIXED_FULL_GRANTS_COUNT + 1,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT, CHARACTER_SETH, CLASS_PALADIN));
}

static void test_make_a_killing_mixed_reward_once_and_bad_companions(void)
{
    struct BattleUnit actor;
    struct BattleUnit target;
    struct BattleHit hit;
    struct SkillGrant saved;
    s32 i;
    s32 order;

    PrepareMixedKilling(&actor, &target, &hit);
    TEST_ASSERT_EQUAL_INT(700, SkillMakeAKillingReward(&actor, &target, &hit, MixedKillingRollSpy));
    TEST_ASSERT_EQUAL_INT(1, sMixedKillingRollCalls);
    TEST_ASSERT_EQUAL_INT(21, sMixedKillingRollThreshold);
    TEST_ASSERT_EQUAL_INT(1234, gPlaySt.partyGoldAmount);

    sMixedKillingRollCalls = 0;
    hit.info = BATTLE_HIT_INFO_FINISHES | BATTLE_HIT_INFO_RETALIATION;
    gPlaySt.faction = FACTION_RED;
    TEST_ASSERT_EQUAL_INT(700, SkillMakeAKillingReward(&target, &actor, &hit, MixedKillingRollSpy));
    TEST_ASSERT_EQUAL_INT(1, sMixedKillingRollCalls);
    TEST_ASSERT_EQUAL_INT(21, sMixedKillingRollThreshold);

    for (order = 0; order < 2; order++)
    {
        i = order ? SKILL_MIXED_FULL_GRANTS_COUNT - 1 : 0;
        saved = sMixedFullGrants[i];
        sMixedFullGrants[i].source = 254;
        sMixedKillingRollCalls = 0;
        hit.info = BATTLE_HIT_INFO_FINISHES | BATTLE_HIT_INFO_KILLS_TARGET;
        gPlaySt.faction = FACTION_BLUE;
        TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingReward(&actor, &target, &hit, MixedKillingRollSpy));
        TEST_ASSERT_EQUAL_INT(0, sMixedKillingRollCalls);
        sMixedFullGrants[i] = saved;
        TEST_ASSERT_EQUAL_INT(700, SkillMakeAKillingReward(&actor, &target, &hit, MixedKillingRollSpy));
        TEST_ASSERT_EQUAL_INT(1, sMixedKillingRollCalls);
    }
}

static void test_make_a_killing_rejects_invalid_companion_bonus(void)
{
    struct BattleUnit actor;
    struct BattleUnit target;
    struct BattleHit hit;
    s32 i;
    s32 reward;
    s8 saved;

    PrepareMixedKilling(&actor, &target, &hit);
    for (i = 0; i < SKILL_MIXED_FULL_DEFS_COUNT; i++)
        if (sMixedFullDefs[i].skillId == SKILL_MIXED_FULL_KNIGHTLY_ESCORT)
            break;

    TEST_ASSERT_TRUE(i < SKILL_MIXED_FULL_DEFS_COUNT);
    saved = sMixedFullDefs[i].bonus;
    sMixedFullDefs[i].bonus = 0;
    reward = SkillMakeAKillingReward(&actor, &target, &hit, MixedKillingRollSpy);
    sMixedFullDefs[i].bonus = saved;
    TEST_ASSERT_EQUAL_INT(0, reward);
    TEST_ASSERT_EQUAL_INT(0, sMixedKillingRollCalls);
}

static void test_make_a_killing_rejects_missing_companion_grants(void)
{
    struct BattleUnit actor;
    struct BattleUnit target;
    struct BattleHit hit;
    struct SkillGrant saved[SKILL_MIXED_FULL_GRANTS_COUNT];
    s32 i;
    s32 reward;

    PrepareMixedKilling(&actor, &target, &hit);
    memcpy(saved, sMixedFullGrants, sizeof(saved));
    for (i = 0; i < SKILL_MIXED_FULL_GRANTS_COUNT; i++)
        if (sMixedFullGrants[i].skillId == SKILL_MIXED_FULL_KNIGHTLY_ESCORT)
            sMixedFullGrants[i].skillId = SKILL_MIXED_FULL_GET_BEHIND_ME;

    reward = SkillMakeAKillingReward(&actor, &target, &hit, MixedKillingRollSpy);
    memcpy(sMixedFullGrants, saved, sizeof(saved));
    TEST_ASSERT_EQUAL_INT(0, reward);
    TEST_ASSERT_EQUAL_INT(0, sMixedKillingRollCalls);
}

static void test_mixed_moved_to_tears_bonus_and_meditation_coexist(void)
{
    TEST_ASSERT_EQUAL_INT(24, SKILL_MOVED_TO_TEARS);
    TEST_ASSERT_EQUAL_INT(67, SKILL_MIXED_FULL_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(122, SKILL_MIXED_FULL_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(4, SkillMovedToTearsBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 2));
    TEST_ASSERT_EQUAL_INT(4, SkillMovedToTearsBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, 1));
    TEST_ASSERT_EQUAL_INT(4, SkillMovedToTearsBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillMovedToTearsBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, 1));
    TEST_ASSERT_EQUAL_INT(4, SkillWaitResistanceBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, TRUE));
}

static void test_make_a_killing_rejects_chain_but_keeps_ordinary_finisher(void)
{
    struct BattleUnit actor;
    struct BattleUnit target;
    struct BattleHit hit;

    PrepareMixedKilling(&actor, &target, &hit);
    hit.attributes = BATTLE_HIT_ATTR_CHAIN;
    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingReward(&actor, &target, &hit, MixedKillingRollSpy));
    TEST_ASSERT_EQUAL_INT(0, sMixedKillingRollCalls);
    hit.attributes = 0;
    TEST_ASSERT_EQUAL_INT(700, SkillMakeAKillingReward(&actor, &target, &hit, MixedKillingRollSpy));
    TEST_ASSERT_EQUAL_INT(1, sMixedKillingRollCalls);
}

static void test_mixed_not_quite_takes_strongest_once(void)
{
    TEST_ASSERT_EQUAL_INT(25, SKILL_NOT_QUITE);
    TEST_ASSERT_EQUAL_INT(12, SkillNotQuitePenalty(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1));
    TEST_ASSERT_EQUAL_INT(12, SkillNotQuitePenalty(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, 1));
    TEST_ASSERT_EQUAL_INT(12, SkillNotQuitePenalty(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillNotQuitePenalty(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, 1));
}

static void test_mixed_party_animal_takes_strongest_once(void)
{
    TEST_ASSERT_EQUAL_INT(26, SKILL_PARTY_ANIMAL);
    TEST_ASSERT_EQUAL_INT(8, SkillPartyAnimalBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 2));
    TEST_ASSERT_EQUAL_INT(8, SkillPartyAnimalBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, 2));
    TEST_ASSERT_EQUAL_INT(8, SkillPartyAnimalBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillPartyAnimalBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, 2));
}

static void test_mixed_racket_of_solm_takes_strongest_once(void)
{
    TEST_ASSERT_EQUAL_INT(27, SKILL_RACKET_OF_SOLM);
    TEST_ASSERT_EQUAL_INT(7, SkillRacketOfSolmPenalty(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(7, SkillRacketOfSolmPenalty(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(7, SkillRacketOfSolmPenalty(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillRacketOfSolmPenalty(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN));
}

static void test_mixed_seconds_uses_one_luck_check(void)
{
    TEST_ASSERT_EQUAL_INT(28, SKILL_SECONDS);
    TEST_ASSERT_EQUAL_INT(21, SkillSecondsChance(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 21));
    TEST_ASSERT_EQUAL_INT(21, SkillSecondsChance(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, 21));
    TEST_ASSERT_EQUAL_INT(0, SkillSecondsChance(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, 21));
}

static void test_mixed_share_spoils_takes_strongest_once(void)
{
    TEST_ASSERT_EQUAL_INT(30, SKILL_SHARE_SPOILS);
    TEST_ASSERT_EQUAL_INT(12, SkillShareSpoilsBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 2));
    TEST_ASSERT_EQUAL_INT(12, SkillShareSpoilsBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, 2));
    TEST_ASSERT_EQUAL_INT(12, SkillShareSpoilsBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, 2));
}

static void test_mixed_trained_to_kill_takes_strongest_once(void)
{
    TEST_ASSERT_EQUAL_INT(33, SKILL_TRAINED_TO_KILL);
    TEST_ASSERT_EQUAL_INT(18, SkillTrainedToKillBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 2));
    TEST_ASSERT_EQUAL_INT(18, SkillTrainedToKillBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, 2));
    TEST_ASSERT_EQUAL_INT(18, SkillTrainedToKillBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillTrainedToKillBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, 2));
}

static void test_mixed_weapon_insight_takes_strongest_once(void)
{
    TEST_ASSERT_EQUAL_INT(35, SKILL_WEAPON_INSIGHT);
    TEST_ASSERT_EQUAL_INT(24, SkillWeaponInsightBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 2));
    TEST_ASSERT_EQUAL_INT(24, SkillWeaponInsightBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, 1, 2));
    TEST_ASSERT_EQUAL_INT(24, SkillWeaponInsightBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillWeaponInsightBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, 1, 2));
}

static void test_weapon_insight_stacks_before_share_spoils_and_validates_catalog(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};
    u16 saved = sMixedFullCritEffects[0].skillId;

    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 20, 20, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 20, 20, 0);
    actor.unit = sUnits[2];
    target.unit = sUnits[130];
    actor.weaponBefore = actor.weapon = 0x100 | ITEM_SWORD_IRON;
    target.weaponBefore = target.weapon = 0x100 | ITEM_SWORD_STEEL;
    actor.weaponAttributes = target.weaponAttributes = IA_WEAPON;
    actor.battleCritRate = 3;

    sMixedFullCritEffects[0].skillId = 0;
    ApplySkillWeaponInsight(&actor, &target);
    sMixedFullCritEffects[0].skillId = saved;
    TEST_ASSERT_EQUAL_INT(3, actor.battleCritRate);
    ApplySkillWeaponInsight(&actor, &target);
    TEST_ASSERT_EQUAL_INT(27, actor.battleCritRate);
    ApplySkillShareSpoils(&actor, &target);
    TEST_ASSERT_EQUAL_INT(15, actor.battleCritRate);
    TEST_ASSERT_EQUAL_INT(0, target.battleCritRate);
}

static void test_mixed_share_spoils_stacks_with_party_animal_and_checks_catalog(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};
    u16 saved = sMixedFullCritEffects[0].skillId;

    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 20, 20, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 20, 20, 0);
    actor.unit = sUnits[2];
    target.unit = sUnits[130];
    actor.battleCritRate = 3;
    actor.terrainAvoid = 20;

    sMixedFullCritEffects[0].skillId = 0;
    ApplySkillTrainedToKill(&actor, &target);
    ApplySkillShareSpoils(&actor, &target);
    sMixedFullCritEffects[0].skillId = saved;
    TEST_ASSERT_EQUAL_INT(0, actor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(0, actor.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(3, actor.battleCritRate);

    ApplySkillTrainedToKill(&actor, &target);
    TEST_ASSERT_EQUAL_INT(21, actor.battleCritRate);
    ApplySkillPartyAnimal(&actor, &target);
    ApplySkillShareSpoils(&actor, &target);
    TEST_ASSERT_EQUAL_INT(8 + 12, actor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(8 + 12, actor.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(9, actor.battleCritRate);
}

static void test_malformed_single_minded_does_not_fall_back_to_charmer(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};
    s32 i;

    ResetWorld();
    SkillHistoryReset();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 20, 20, 0);
    actor.unit = sUnits[2];
    target.unit = sUnits[130];
    actor.battleHitRate = 90;
    target.battleCritRate = 25;
    SkillHistoryRecord(2, 131);

    for (i = 0; i < SKILL_MIXED_FULL_DEFS_COUNT; i++)
        if (sMixedFullDefs[i].effectKind == SKILL_EFFECT_RECENT_OPPONENT_HIT)
            break;
    TEST_ASSERT_TRUE(i < SKILL_MIXED_FULL_DEFS_COUNT);
    sMixedFullDefs[i].effectKind = SKILL_EFFECT_COUNT;
    ApplySkillOpponentEffects(&actor, &target, TRUE);
    ApplySkillOpponentEffects(&actor, &target, FALSE);
    sMixedFullDefs[i].effectKind = SKILL_EFFECT_RECENT_OPPONENT_HIT;

    TEST_ASSERT_TRUE(SkillHistoryMatches(2, 131));
    TEST_ASSERT_FALSE(SkillHistoryMatches(130, 2));
    TEST_ASSERT_EQUAL_INT(90, actor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(25, target.battleCritRate);
}

static void test_mixed_single_minded_and_charmer_share_one_history(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};

    ResetWorld();
    SkillHistoryReset();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 20, 20, 0);
    actor.unit = sUnits[2];
    target.unit = sUnits[130];
    actor.battleHitRate = 90;
    target.battleCritRate = 25;
    ApplySkillOpponentEffects(&actor, &target, TRUE);
    TEST_ASSERT_EQUAL_INT(90, actor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(25, target.battleCritRate);
    ApplySkillOpponentEffects(&actor, &target, FALSE);
    TEST_ASSERT_EQUAL_INT(114, actor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(15, target.battleCritRate);
    TEST_ASSERT_EQUAL_INT(24, SkillSingleMindedBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, TRUE));
    TEST_ASSERT_EQUAL_INT(24, SkillSingleMindedBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
}

static void test_mixed_stunning_smile_takes_strongest_once(void)
{
    TEST_ASSERT_EQUAL_INT(32, SKILL_STUNNING_SMILE);
    TEST_ASSERT_EQUAL_INT(24, SkillStunningSmilePenalty(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, FALSE));
    TEST_ASSERT_EQUAL_INT(24, SkillStunningSmilePenalty(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, FALSE));
    TEST_ASSERT_EQUAL_INT(24, SkillStunningSmilePenalty(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, FALSE));
    TEST_ASSERT_EQUAL_INT(0, SkillStunningSmilePenalty(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, FALSE));
}

static void test_mixed_stunning_smile_stacks_with_share_spoils_and_checks_catalog(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};
    u16 saved = sMixedFullCritEffects[0].skillId;

    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 20, 20, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 20, 20, 0);
    actor.unit = sUnits[2];
    target.unit = sUnits[130];
    target.battleAvoidRate = 40;
    sClassData[130].number = CLASS_EIRIKA_LORD;
    sCharacterData[2].attributes = CA_FEMALE;

    sMixedFullCritEffects[0].skillId = 0;
    ApplySkillStunningSmile(&actor, &target);
    sMixedFullCritEffects[0].skillId = saved;
    TEST_ASSERT_EQUAL_INT(40, target.battleAvoidRate);

    SetupUnit(131, CHARACTER_ONEILL, CLASS_BRIGAND, 6, 5, 20, 20, 0);
    ApplySkillShareSpoils(&actor, &target);
    ApplySkillStunningSmile(&actor, &target);
    TEST_ASSERT_EQUAL_INT(12, actor.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(40 + 12 - 24, target.battleAvoidRate);
}

static void test_mixed_verdant_faith_and_crimson_cheer(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 20, 20, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 20, 20, 0);
    actor.unit = sUnits[2];
    target.unit = sUnits[130];
    TEST_ASSERT_EQUAL_INT(3, SKILL_MIXED_FULL_ADJACENCY_COUNT);
    ApplySkillRawCritBonusWithOther(&actor, &target);
    TEST_ASSERT_EQUAL_INT(5, actor.battleCritRate);
    TEST_ASSERT_EQUAL_INT(7, actor.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(0, actor.battleHitRate);
    ApplySkillVerdantFaith(&actor, &target);
    TEST_ASSERT_EQUAL_INT(14, actor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(5, actor.battleCritRate);
    TEST_ASSERT_EQUAL_INT(7, actor.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(0, target.battleHitRate);

    actor.battleHitRate = 0;
    sClassData[1].number = CLASS_CAVALIER;
    ApplySkillVerdantFaith(&actor, &target);
    TEST_ASSERT_EQUAL_INT(14, actor.battleHitRate);
    actor.battleHitRate = 0;
    sCharacterData[1].number = CHARACTER_FRANZ;
    ApplySkillVerdantFaith(&actor, &target);
    TEST_ASSERT_EQUAL_INT(0, actor.battleHitRate);
    sClassData[1].number = CLASS_PALADIN;
    ApplySkillVerdantFaith(&actor, &target);
    TEST_ASSERT_EQUAL_INT(14, actor.battleHitRate);
}

static void test_mixed_will_to_win_takes_strongest_once(void)
{
    TEST_ASSERT_EQUAL_INT(36, SKILL_WILL_TO_WIN);
    TEST_ASSERT_EQUAL_INT(24, SkillWillToWinBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 2, 4));
    TEST_ASSERT_EQUAL_INT(24, SkillWillToWinBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, 2, 4));
    TEST_ASSERT_EQUAL_INT(24, SkillWillToWinBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, 2, 4));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, 2, 4));
}

static void test_mixed_will_to_win_combines_with_share_spoils_after_validation(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};
    u16 saved = sMixedFullCritEffects[0].skillId;

    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 8, 16, 0);
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 20, 20, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 20, 20, 0);
    actor.unit = sUnits[2];
    target.unit = sUnits[130];
    actor.hpInitial = 8;
    target.hpInitial = 20;
    actor.battleCritRate = 15;

    sMixedFullCritEffects[0].skillId = 0;
    ApplySkillWillToWin(&actor, &target);
    sMixedFullCritEffects[0].skillId = saved;
    TEST_ASSERT_EQUAL_INT(0, actor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(0, actor.battleAvoidRate);

    ApplySkillWillToWin(&actor, &target);
    ApplySkillShareSpoils(&actor, &target);
    TEST_ASSERT_EQUAL_INT(24 + 12, actor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(24 + 12, actor.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(3, actor.battleCritRate);
    TEST_ASSERT_EQUAL_INT(0, target.battleHitRate);
    TEST_ASSERT_EQUAL_INT(0, target.battleAvoidRate);
}

static void test_mixed_air_raid_uses_one_grant_and_stacks_with_will_to_win(void)
{
    static const s8 costs[TERRAIN_COUNT] = { [TERRAIN_RIVER] = -1 };
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};
    u16 saved = sMixedFullCritEffects[0].skillId;

    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 8, 16, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_SOLDIER, 5, 5, 20, 20, 0);
    sClassData[130].pMovCostTable[0] = costs;
    actor.unit = sUnits[2];
    target.unit = sUnits[130];
    actor.terrainId = TERRAIN_RIVER;
    actor.hpInitial = 8;
    actor.battleSpeed = 11;
    actor.battleAvoidRate = 38;
    sMixedFullCritEffects[0].skillId = 0;
    ApplySkillAirRaid(&actor, &target);
    sMixedFullCritEffects[0].skillId = saved;
    TEST_ASSERT_EQUAL_INT(11, actor.battleSpeed);
    TEST_ASSERT_EQUAL_INT(38, actor.battleAvoidRate);

    ApplySkillWillToWin(&actor, &target);
    ApplySkillAirRaid(&actor, &target);
    TEST_ASSERT_EQUAL_INT(18, actor.battleSpeed);
    TEST_ASSERT_EQUAL_INT(38 + 24 + 14, actor.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(24, actor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(0, target.battleSpeed);
    TEST_ASSERT_EQUAL_INT(0, target.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(7, SkillAirRaidBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, FALSE));
    TEST_ASSERT_EQUAL_INT(7, SkillAirRaidBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, FALSE));
}

static void test_mixed_allied_defense_uses_both_grant_types_once(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};
    u16 saved = sMixedFullCritEffects[0].skillId;

    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 8, 16, 0);
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 3, 5, 20, 20, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 20, 20, 0);
    actor.unit = sUnits[2];
    target.unit = sUnits[130];
    actor.battleDefense = 2;

    sMixedFullCritEffects[0].skillId = 0;
    ApplySkillAlliedDefense(&actor, &target);
    sMixedFullCritEffects[0].skillId = saved;
    TEST_ASSERT_EQUAL_INT(2, actor.battleDefense);

    ApplySkillAlliedDefense(&actor, &target);
    TEST_ASSERT_EQUAL_INT(7, actor.battleDefense);
    TEST_ASSERT_EQUAL_INT(0, target.battleDefense);
    TEST_ASSERT_EQUAL_INT(5, SkillAlliedDefenseBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, TRUE));
    TEST_ASSERT_EQUAL_INT(5, SkillAlliedDefenseBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
}

static void test_mixed_diffuse_healer_uses_one_percentage(void)
{
    TEST_ASSERT_EQUAL_INT(6, SkillDiffuseHealerAmount(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 10));
    TEST_ASSERT_EQUAL_INT(6, SkillDiffuseHealerAmount(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, 10));
    TEST_ASSERT_EQUAL_INT(6, SkillDiffuseHealerAmount(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, 10));
    TEST_ASSERT_EQUAL_INT(0, SkillDiffuseHealerAmount(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, 10));
}

static void test_mixed_golden_lotus_uses_one_percentage(void)
{
    TEST_ASSERT_EQUAL_INT(4, SkillGoldenLotusDamage(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 10));
    TEST_ASSERT_EQUAL_INT(4, SkillGoldenLotusDamage(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, 10));
    TEST_ASSERT_EQUAL_INT(4, SkillGoldenLotusDamage(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, 10));
    TEST_ASSERT_EQUAL_INT(10, SkillGoldenLotusDamage(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, 10));
}

static void test_mixed_hobble_is_a_single_penalty(void)
{
    TEST_ASSERT_EQUAL_INT(2, SkillHobblePenalty(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(2, SkillHobblePenalty(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(2, SkillHobblePenalty(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillHobblePenalty(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(3, SkillAdjustedMovement(5, US_HOBBLED | US_WAIT_DEFENSE));
}

static void test_mixed_grasping_void_uses_one_percentage(void)
{
    TEST_ASSERT_EQUAL_INT(6, SkillGraspingVoidBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 10));
    TEST_ASSERT_EQUAL_INT(6, SkillGraspingVoidBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, 10));
    TEST_ASSERT_EQUAL_INT(6, SkillGraspingVoidBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, 10));
    TEST_ASSERT_EQUAL_INT(0, SkillGraspingVoidBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, 10));
}

static int sIgnisCalls;

static s8 MixedIgnisRoll(int chance)
{
    sIgnisCalls++;
    return chance == 16;
}

static void test_mixed_ignis_combines_with_grasping_void_using_distinct_stats(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};
    struct BattleHit hit = {0};
    u16 saved = sMixedFullGrants[0].ownerId;
    s32 damage;

    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 30, 30, 0);
    actor.unit = sUnits[2];
    target.unit = sUnits[130];
    actor.hpInitial = target.hpInitial = 30;
    actor.unit.skl = 16;
    actor.unit.pow = 11;
    target.unit.pow = 8;
    actor.weapon = actor.weaponBefore = 0x1400 | ITEM_ANIMA_FIRE;
    actor.weaponType = ITYPE_ANIMA;
    actor.weaponAttributes = IA_WEAPON | IA_MAGIC;
    sIgnisCalls = 0;
    damage = SkillGraspingVoidDamage(&actor, &target, &hit, 10, MixedIgnisRoll);
    TEST_ASSERT_EQUAL_INT(14, damage);
    TEST_ASSERT_EQUAL_INT(20, SkillIgnisDamage(&actor, &target, &hit, damage, MixedIgnisRoll));
    TEST_ASSERT_EQUAL_INT(2, sIgnisCalls);
    sMixedFullGrants[0].ownerId = 0;
    damage = SkillIgnisDamage(&actor, &target, &hit, 10, MixedIgnisRoll);
    sMixedFullGrants[0].ownerId = saved;
    TEST_ASSERT_EQUAL_INT(10, damage);
    TEST_ASSERT_EQUAL_INT(2, sIgnisCalls);
}

static void test_mixed_ignis_uses_one_percentage(void)
{
    TEST_ASSERT_EQUAL_INT(6, SkillIgnisBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 10));
    TEST_ASSERT_EQUAL_INT(6, SkillIgnisBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, 10));
    TEST_ASSERT_EQUAL_INT(6, SkillIgnisBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, 10));
    TEST_ASSERT_EQUAL_INT(0, SkillIgnisBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, 10));
}

static void test_mixed_luna_uses_one_percentage(void)
{
    TEST_ASSERT_EQUAL_INT(4, SkillLunaDefense(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 10));
    TEST_ASSERT_EQUAL_INT(4, SkillLunaDefense(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, 10));
    TEST_ASSERT_EQUAL_INT(4, SkillLunaDefense(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, 10));
    TEST_ASSERT_EQUAL_INT(10, SkillLunaDefense(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, 10));
}

static void test_mixed_back_at_you_uses_one_percentage(void)
{
    TEST_ASSERT_EQUAL_INT(6, SkillBackAtYouBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 10));
    TEST_ASSERT_EQUAL_INT(6, SkillBackAtYouBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, 10));
    TEST_ASSERT_EQUAL_INT(6, SkillBackAtYouBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, 10));
    TEST_ASSERT_EQUAL_INT(0, SkillBackAtYouBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, 10));
}

static void test_mixed_brave_assist_grants_one_repeat_and_one_moved_to_tears_bonus(void)
{
    struct BattleUnit actor = {0};

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 6, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(1, SkillUnitBraveAssistBonus(&sUnits[1]));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitBraveAssistBonus(&sUnits[2]));
    sCharacterData[1].number = CHARACTER_FRANZ;
    TEST_ASSERT_EQUAL_INT(1, SkillUnitBraveAssistBonus(&sUnits[1]));
    sCharacterData[1].number = CHARACTER_SETH;
    sClassData[1].number = CLASS_CAVALIER;
    TEST_ASSERT_EQUAL_INT(1, SkillUnitBraveAssistBonus(&sUnits[1]));

    actor.unit = sUnits[2];
    actor.weaponBefore = actor.weapon = 0x1800 | ITEM_SWORD_IRON;
    actor.weaponAttributes = IA_WEAPON;
    actor.canCounter = TRUE;
    actor.battleAttack = 15;
    ApplySkillMovedToTears(&actor, 2);
    TEST_ASSERT_EQUAL_INT(19, actor.battleAttack);
}

static void test_mixed_careful_aim_stacks_with_will_to_win_once(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};
    u16 saved = sMixedFullCritEffects[0].skillId;

    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 8, 16, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_SOLDIER, 5, 5, 20, 20, 0);
    actor.unit = sUnits[2];
    target.unit = sUnits[130];
    actor.hpInitial = 8;
    actor.battleHitRate = 90;

    sMixedFullCritEffects[0].skillId = 0;
    ApplySkillCarefulAim(&actor, &target, FALSE);
    sMixedFullCritEffects[0].skillId = saved;
    TEST_ASSERT_EQUAL_INT(90, actor.battleHitRate);

    ApplySkillWillToWin(&actor, &target);
    ApplySkillCarefulAim(&actor, &target, TRUE);
    TEST_ASSERT_EQUAL_INT(90 + 24, actor.battleHitRate);
    ApplySkillCarefulAim(&actor, &target, FALSE);
    TEST_ASSERT_EQUAL_INT(90 + 24 + 50, actor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(24, actor.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(0, target.battleHitRate);
    TEST_ASSERT_EQUAL_INT(50, SkillCarefulAimBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, FALSE));
    TEST_ASSERT_EQUAL_INT(50, SkillCarefulAimBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, FALSE));
}

static void test_mixed_chaos_style_stacks_with_air_raid_once(void)
{
    static const s8 costs[TERRAIN_COUNT] = { [TERRAIN_RIVER] = -1 };
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};

    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_SOLDIER, 5, 5, 20, 20, 0);
    sClassData[130].pMovCostTable[0] = costs;
    actor.unit = sUnits[2];
    target.unit = sUnits[130];
    actor.terrainId = TERRAIN_RIVER;
    actor.weapon = actor.weaponBefore = 0x100 | ITEM_SWORD_IRON;
    actor.weaponAttributes = IA_WEAPON;
    target.weapon = target.weaponBefore = 0x100 | ITEM_ANIMA_FIRE;
    target.weaponAttributes = IA_WEAPON | IA_MAGIC;
    actor.battleSpeed = 11;
    actor.battleAvoidRate = 38;

    ApplySkillAirRaid(&actor, &target);
    ApplySkillChaosStyle(&actor, &target);
    TEST_ASSERT_EQUAL_INT(11 + 7 + 4, actor.battleSpeed);
    TEST_ASSERT_EQUAL_INT(38 + 14 + 8, actor.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(0, target.battleSpeed);
    TEST_ASSERT_EQUAL_INT(0, target.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(4, SkillChaosStyleBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, SKILL_STYLE_MAGIC, SKILL_STYLE_PHYSICAL));
    TEST_ASSERT_EQUAL_INT(4, SkillChaosStyleBonus(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, SKILL_STYLE_MAGIC, SKILL_STYLE_PHYSICAL));
}

static void test_mixed_clear_the_way_character_and_class_grants_do_not_stack(void)
{
    u8 ids[SKILL_ROSTER_MAX_SLOTS];

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 6, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    TEST_ASSERT_EQUAL_INT(1, SkillCollectClearTheWayHolders(&sUnits[2], ids, SKILL_ROSTER_MAX_SLOTS));
    TEST_ASSERT_EQUAL_INT(1, ids[0]);
    TEST_ASSERT_EQUAL_INT(1, SkillMovementCostAt(&sUnits[2], 5, 5, 5));
    sClassData[1].number = CLASS_CAVALIER;
    TEST_ASSERT_EQUAL_INT(1, SkillMovementCostAt(&sUnits[2], 5, 5, 5));
    sCharacterData[1].number = CHARACTER_FRANZ;
    TEST_ASSERT_EQUAL_INT(5, SkillMovementCostAt(&sUnits[2], 5, 5, 5));
    sClassData[1].number = CLASS_PALADIN;
    TEST_ASSERT_EQUAL_INT(1, SkillMovementCostAt(&sUnits[2], 5, 5, 5));
}

static void test_mixed_convoy_is_personal_and_checks_the_whole_catalog(void)
{
    u16 saved = sMixedFullGrants[SKILL_MIXED_FULL_GRANTS_COUNT - 1].ownerId;

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, US_HIDDEN);
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 1;
    TEST_ASSERT_TRUE(SkillUnitHasConvoy(gActiveUnit));
    sCharacterData[1].number = CHARACTER_FRANZ;
    TEST_ASSERT_TRUE(SkillUnitHasConvoy(gActiveUnit));
    sClassData[1].number = CLASS_CAVALIER;
    TEST_ASSERT_FALSE(SkillUnitHasConvoy(gActiveUnit));
    sCharacterData[1].number = CHARACTER_SETH;
    TEST_ASSERT_TRUE(SkillUnitHasConvoy(gActiveUnit));
    sMixedFullGrants[SKILL_MIXED_FULL_GRANTS_COUNT - 1].ownerId = 0;
    TEST_ASSERT_FALSE(SkillUnitHasConvoy(gActiveUnit));
    sMixedFullGrants[SKILL_MIXED_FULL_GRANTS_COUNT - 1].ownerId = saved;
    TEST_ASSERT_TRUE(SkillUnitHasConvoy(gActiveUnit));
}

static void test_mixed_divine_spirit_character_and_class_grants_do_not_stack(void)
{
    ResetWorld();
    EngageMeterReset();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    TEST_ASSERT_EQUAL_INT(7, SkillEngageCapacity(&sUnits[1]));
    sClassData[1].number = CLASS_PALADIN;
    TEST_ASSERT_EQUAL_INT(7, SkillEngageCapacity(&sUnits[1]));
    sCharacterData[1].number = CHARACTER_SETH;
    TEST_ASSERT_EQUAL_INT(8, SkillEngageCapacity(&sUnits[1]));
    sClassData[1].number = CLASS_EIRIKA_LORD;
    TEST_ASSERT_EQUAL_INT(7, SkillEngageCapacity(&sUnits[1]));
}

static void test_mixed_class_effects_use_one_grant(void)
{
    static const int expected[] = { 50, 10, 1, 1, 1, 10, 1, 50, 1, 2, 50, 1, 3, 1, 1, 1 };
    int i;

    for (i = 0; i < (int)ARRAY_COUNT(expected); i++)
    {
        u8 kind = SKILL_EFFECT_MERCILESS + i;

        TEST_ASSERT_EQUAL_INT(expected[i], SkillClassEffectBonus(
            sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
            CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, kind));
        TEST_ASSERT_EQUAL_INT(expected[i], SkillClassEffectBonus(
            sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
            CHARACTER_SETH, CLASS_EIRIKA_LORD, kind));
        TEST_ASSERT_EQUAL_INT(0, SkillClassEffectBonus(
            sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT, sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
            CHARACTER_SETH, CLASS_PALADIN, kind));
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_mixed_divine_spirit_character_and_class_grants_do_not_stack);
    RUN_TEST(test_mixed_clear_the_way_character_and_class_grants_do_not_stack);
    RUN_TEST(test_mixed_brave_assist_grants_one_repeat_and_one_moved_to_tears_bonus);
    RUN_TEST(test_mixed_careful_aim_stacks_with_will_to_win_once);
    RUN_TEST(test_mixed_chaos_style_stacks_with_air_raid_once);
    RUN_TEST(test_mixed_convoy_is_personal_and_checks_the_whole_catalog);
    RUN_TEST(test_mixed_air_raid_uses_one_grant_and_stacks_with_will_to_win);
    RUN_TEST(test_mixed_diffuse_healer_uses_one_percentage);
    RUN_TEST(test_mixed_golden_lotus_uses_one_percentage);
    RUN_TEST(test_mixed_hobble_is_a_single_penalty);
    RUN_TEST(test_mixed_grasping_void_uses_one_percentage);
    RUN_TEST(test_mixed_ignis_uses_one_percentage);
    RUN_TEST(test_mixed_ignis_combines_with_grasping_void_using_distinct_stats);
    RUN_TEST(test_mixed_class_effects_use_one_grant);
    RUN_TEST(test_mixed_luna_uses_one_percentage);
    RUN_TEST(test_mixed_back_at_you_uses_one_percentage);
    RUN_TEST(test_mixed_verdant_faith_and_crimson_cheer);
    RUN_TEST(test_fair_fight_mixed_uses_catalog_amount);
    RUN_TEST(test_fair_fight_mixed_applies_before_disarming_sigh);
    RUN_TEST(test_fair_fight_stacks_with_isolation_and_blinding_flash_for_one_initiator);
    RUN_TEST(test_mixed_growth_multiplier_uses_only_the_matching_class);
    RUN_TEST(test_energized_rejects_invalid_grants_in_either_order);
    RUN_TEST(test_energized_requires_valid_companion_definitions_and_grants);
    RUN_TEST(test_energized_mixed_uses_catalog_amount_alongside_contemplative);
    RUN_TEST(test_mixed_generosity_shares_once_and_preserves_energized);
    RUN_TEST(test_mixed_gentle_flower_character_class_and_duplicate_grants);
    RUN_TEST(test_mixed_gentle_flower_preserves_cap_sharing_and_energized);
    RUN_TEST(test_malformed_aura_grants_disable_all_companion_bonuses);
    RUN_TEST(test_mixed_fell_protection_character_class_and_duplicate_sources);
    RUN_TEST(test_mixed_divinely_inspiring_and_fell_protection_stack_once);
    RUN_TEST(test_mixed_aura_malformed_companion_grants_are_atomic_in_both_orders);
    RUN_TEST(test_divinely_inspiring_mixed_uses_catalog_amounts_with_other_skills);
    RUN_TEST(test_disarming_sigh_mixed_with_isolation_modifier);
    RUN_TEST(test_disarming_sigh_mixed_with_charmer_first_and_repeat);
    RUN_TEST(test_disarming_sigh_mixed_uses_catalog_amount);
    RUN_TEST(test_wait_defense_expires_independently_of_charmer_history);
    RUN_TEST(test_charmer_reduces_crit_after_owner_and_adjacency_bonuses);
    RUN_TEST(test_mixed_initiator_penalty_stacks_with_target_isolation);
    RUN_TEST(test_mixed_full_catalog_validates_with_all_effect_tables);
    RUN_TEST(test_mixed_pair_guard_uses_catalog_range_and_reduction_alongside_blood_fury);
    RUN_TEST(test_three_allies_enable_both_pair_effects_once_with_duplicate_grants);
    RUN_TEST(test_class_only_pair_attack_uses_configured_range_and_amount);
    RUN_TEST(test_invalid_pair_grant_disables_both_bonuses);
    RUN_TEST(test_mixed_full_phase_heals_wounded_seth_once_in_prologue_setup);
    RUN_TEST(test_mixed_full_wounded_seth_adjacent_to_eirika_gets_blood_fury_plus_adjacency);
    RUN_TEST(test_mixed_full_eirika_adjacent_to_seth_gets_adjacency_only);
    RUN_TEST(test_mixed_full_full_health_and_distant_seth_get_no_blood_fury);
    RUN_TEST(test_mixed_full_rescued_beneficiary_keeps_blood_fury_without_adjacency);
    RUN_TEST(test_mixed_full_hidden_and_acted_beneficiaries_still_qualify);
    RUN_TEST(test_mixed_full_link_arena_keeps_blood_fury_without_adjacency);
    RUN_TEST(test_mixed_full_isolated_eirika_gets_hit_and_avoid_modifiers);
    RUN_TEST(test_mixed_full_blocked_eirika_keeps_raw_stats);
    RUN_TEST(test_mixed_full_adjacency_adds_avoid_and_crit_without_isolation);
    RUN_TEST(test_knightly_escort_mixed_character_class_and_both_sources);
    RUN_TEST(test_knightly_escort_rejects_an_invalid_companion_grant);
    RUN_TEST(test_knightly_escort_mixed_stacks_with_fair_fight_and_blinding_flash);
    RUN_TEST(test_get_behind_me_mixed_character_class_and_duplicate_sources);
    RUN_TEST(test_get_behind_me_and_energized_stack_and_expire_independently);
    RUN_TEST(test_make_a_killing_mixed_character_class_and_duplicate_sources);
    RUN_TEST(test_make_a_killing_mixed_reward_once_and_bad_companions);
    RUN_TEST(test_make_a_killing_rejects_invalid_companion_bonus);
    RUN_TEST(test_make_a_killing_rejects_missing_companion_grants);
    RUN_TEST(test_mixed_meditation_character_class_and_contemplative_coexist);
    RUN_TEST(test_mixed_meditation_malformed_companion_disables_resistance);
    RUN_TEST(test_mixed_self_improver_uses_one_wait_for_three_stats);
    RUN_TEST(test_mixed_moved_to_tears_bonus_and_meditation_coexist);
    RUN_TEST(test_make_a_killing_rejects_chain_but_keeps_ordinary_finisher);
    RUN_TEST(test_mixed_not_quite_takes_strongest_once);
    RUN_TEST(test_mixed_party_animal_takes_strongest_once);
    RUN_TEST(test_mixed_racket_of_solm_takes_strongest_once);
    RUN_TEST(test_mixed_seconds_uses_one_luck_check);
    RUN_TEST(test_mixed_trained_to_kill_takes_strongest_once);
    RUN_TEST(test_mixed_weapon_insight_takes_strongest_once);
    RUN_TEST(test_weapon_insight_stacks_before_share_spoils_and_validates_catalog);
    RUN_TEST(test_mixed_will_to_win_takes_strongest_once);
    RUN_TEST(test_mixed_will_to_win_combines_with_share_spoils_after_validation);
    RUN_TEST(test_mixed_allied_defense_uses_both_grant_types_once);
    RUN_TEST(test_mixed_share_spoils_takes_strongest_once);
    RUN_TEST(test_mixed_share_spoils_stacks_with_party_animal_and_checks_catalog);
    RUN_TEST(test_mixed_single_minded_and_charmer_share_one_history);
    RUN_TEST(test_malformed_single_minded_does_not_fall_back_to_charmer);
    RUN_TEST(test_mixed_stunning_smile_takes_strongest_once);
    RUN_TEST(test_mixed_stunning_smile_stacks_with_share_spoils_and_checks_catalog);
    return UNITY_END();
}
