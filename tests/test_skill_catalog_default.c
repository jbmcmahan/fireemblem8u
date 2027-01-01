#include "unity.h"

#include "engine_mechanics/skill_condition.h"
#include "constants/characters.h"
#include "constants/classes.h"

#include "skill_grants_catalog.h"

void setUp(void) {}
void tearDown(void) {}

static void test_default_catalog_is_empty(void)
{
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_CRIT_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_PHASE_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_ADJACENCY_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_ISOLATION_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_GRANTS_COUNT);
}

static void test_default_catalog_validates_clean(void)
{
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT,
        sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT,
        sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT));
}

static void test_default_catalog_assigns_nobody(void)
{
    struct SkillCritContext c;
    c.charId = CHARACTER_SETH;
    c.classId = CLASS_PALADIN;
    c.currentHp = 13;
    c.effectiveMaxHp = 30;
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, &c, NULL));
    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillMovedToTearsBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillNotQuitePenalty(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillPartyAnimalBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillRacketOfSolmPenalty(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitStrengthBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillStunningSmilePenalty(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillTrainedToKillBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWeaponInsightBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillAirRaidBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0));
    TEST_ASSERT_EQUAL_INT(8, SkillDivineSpiritCapacity(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(0, SkillHasConvoy(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillBraveAssistBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, 30, 30));
    TEST_ASSERT_EQUAL_INT(0, SkillDiffuseHealerAmount(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 10));
    TEST_ASSERT_EQUAL_INT(9, SkillGoldenLotusDamage(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 9));
    TEST_ASSERT_EQUAL_INT(0, SkillHobblePenalty(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(0, SkillGraspingVoidBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 10));
    TEST_ASSERT_EQUAL_INT(0, SkillIgnisBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 10));
    TEST_ASSERT_EQUAL_INT(10, SkillLunaDefense(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 10));
    TEST_ASSERT_EQUAL_INT(0, SkillBackAtYouBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 10));
    TEST_ASSERT_EQUAL_INT(5, SkillClearTheWayCost(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, 1, 5));
    TEST_ASSERT_EQUAL_INT(0, SkillChaosStyleBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, SKILL_STYLE_PHYSICAL, SKILL_STYLE_MAGIC));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillAlliedDefenseBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillCarefulAimBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN));
}

static void test_default_seconds_inactive(void)
{
    TEST_ASSERT_EQUAL_INT(0, SkillSecondsChance(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 100));
}

static void test_default_single_minded_is_inactive(void)
{
    TEST_ASSERT_EQUAL_INT(0, SkillSingleMindedBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1));
}

static void test_default_verdant_faith_inactive(void)
{
    struct SkillAdjacencyContext ctx = { 1, CHARACTER_SETH, CLASS_PALADIN, 3, 4, 0, 1 };
    struct SkillAdjacencyNeighbor neighbor = { 2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 3, 5, 0, 0, 1 };
    struct SkillAdjacencyBonuses out;

    SkillEvalAdjacencyBonuses(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, &ctx, &neighbor, 1, &out);
    TEST_ASSERT_EQUAL_INT(0, out.hit);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_default_verdant_faith_inactive);
    RUN_TEST(test_default_catalog_is_empty);
    RUN_TEST(test_default_catalog_validates_clean);
    RUN_TEST(test_default_catalog_assigns_nobody);
    RUN_TEST(test_default_seconds_inactive);
    RUN_TEST(test_default_single_minded_is_inactive);
    return UNITY_END();
}