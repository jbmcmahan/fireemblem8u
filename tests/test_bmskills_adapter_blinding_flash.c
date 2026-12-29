#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sActor;
static struct BattleUnit sTarget;

void setUp(void)
{
    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 20, 20, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 5, 30, 30, 0);
    memset(&sActor, 0, sizeof(sActor));
    memset(&sTarget, 0, sizeof(sTarget));
    sActor.unit = sUnits[2];
    sTarget.unit = sUnits[0x82];
    sActor.battleHitRate = 80;
    sActor.battleAvoidRate = 16;
    sActor.battleCritRate = 7;
    sTarget.battleHitRate = 72;
    sTarget.battleAvoidRate = 25;
    sTarget.battleCritRate = 5;
}

void tearDown(void) {}

static void test_catalog_grants_eirika_the_initiator_penalty(void)
{
    TEST_ASSERT_EQUAL_INT(6, SKILL_BLINDING_FLASH);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_INITIATOR_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_INITIATOR_AVOID, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(0, sSkillDefs[0].rangeBonus);
    TEST_ASSERT_EQUAL_INT(SKILL_BLINDING_FLASH, sSkillInitiatorEffects[0].skillId);
    TEST_ASSERT_EQUAL_INT(-10, sSkillInitiatorEffects[0].foeAvoid);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT));
}

static void test_only_target_avoid_changes_in_fresh_combat_copies(void)
{
    struct BattleUnit actor = sActor;
    struct BattleUnit expected = sTarget;
    int i;

    expected.battleAvoidRate = 15;
    for (i = 0; i < 3; i++)
    {
        sTarget.battleAvoidRate = 25;
        ApplySkillInitiatorEffects(&sActor, &sTarget);
        TEST_ASSERT_EQUAL_MEMORY(&actor, &sActor, sizeof(actor));
        TEST_ASSERT_EQUAL_MEMORY(&expected, &sTarget, sizeof(expected));
        TEST_ASSERT_EQUAL_MEMORY(&sActor.unit, &sUnits[2], sizeof(sActor.unit));
        TEST_ASSERT_EQUAL_MEMORY(&sTarget.unit, &sUnits[0x82], sizeof(sTarget.unit));
    }
}

static void test_avoid_stops_at_zero(void)
{
    sTarget.battleAvoidRate = 6;
    ApplySkillInitiatorEffects(&sActor, &sTarget);
    TEST_ASSERT_EQUAL_INT(0, sTarget.battleAvoidRate);
    ApplySkillInitiatorEffects(&sActor, &sTarget);
    TEST_ASSERT_EQUAL_INT(0, sTarget.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(80, sActor.battleHitRate);
}

static void test_defender_or_neither_holder_cannot_trigger(void)
{
    ApplySkillInitiatorEffects(&sTarget, &sActor);
    TEST_ASSERT_EQUAL_INT(16, sActor.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(25, sTarget.battleAvoidRate);
    sCharacterData[2].number = CHARACTER_SETH;
    ApplySkillInitiatorEffects(&sActor, &sTarget);
    TEST_ASSERT_EQUAL_INT(25, sTarget.battleAvoidRate);
}

static void test_red_actor_and_two_holders_ignore_active_unit_phase_and_map(void)
{
    sCharacterData[0x82].number = CHARACTER_EIRIKA;
    sTarget.unit.state = US_HIDDEN | US_UNSELECTABLE;
    sTarget.unit.xPos = 6;
    gActiveUnit = &sUnits[2];
    gPlaySt.chapterVisionRange = 5;
    gBmMapUnit = NULL;
    gBmMapHidden = NULL;
    ApplySkillInitiatorEffects(&sTarget, &sActor);
    TEST_ASSERT_EQUAL_INT(6, sActor.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(25, sTarget.battleAvoidRate);
}

static void test_link_arena_is_excluded(void)
{
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    ApplySkillInitiatorEffects(&sActor, &sTarget);
    TEST_ASSERT_EQUAL_INT(25, sTarget.battleAvoidRate);
}

static void test_invalid_combatants_are_ignored(void)
{
    static const u32 excluded[] = { US_RESCUED, US_DEAD, US_NOT_DEPLOYED, US_BIT16 };
    unsigned i;

    ApplySkillInitiatorEffects(NULL, &sTarget);
    ApplySkillInitiatorEffects(&sActor, NULL);
    ApplySkillInitiatorEffects(&sActor, &sActor);
    TEST_ASSERT_EQUAL_INT(16, sActor.battleAvoidRate);
    for (i = 0; i < ARRAY_COUNT(excluded); i++)
    {
        sActor.unit.state = excluded[i];
        ApplySkillInitiatorEffects(&sActor, &sTarget);
        sActor.unit.state = 0;
        sTarget.unit.state = excluded[i];
        ApplySkillInitiatorEffects(&sActor, &sTarget);
    }
    sTarget.unit.state = 0;
    sTarget.unit.index = sActor.unit.index;
    ApplySkillInitiatorEffects(&sActor, &sTarget);
    sTarget.unit.index = 0;
    ApplySkillInitiatorEffects(&sActor, &sTarget);
    sTarget.unit.index = (s8)0x80;
    ApplySkillInitiatorEffects(&sActor, &sTarget);
    sTarget.unit.index = -1;
    ApplySkillInitiatorEffects(&sActor, &sTarget);
    sTarget.unit = sUnits[0x82];
    sTarget.unit.pCharacterData = NULL;
    ApplySkillInitiatorEffects(&sActor, &sTarget);
    sTarget.unit = sUnits[0x82];
    sActor.unit.pClassData = NULL;
    ApplySkillInitiatorEffects(&sActor, &sTarget);
    TEST_ASSERT_EQUAL_INT(25, sTarget.battleAvoidRate);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_catalog_grants_eirika_the_initiator_penalty);
    RUN_TEST(test_only_target_avoid_changes_in_fresh_combat_copies);
    RUN_TEST(test_avoid_stops_at_zero);
    RUN_TEST(test_defender_or_neither_holder_cannot_trigger);
    RUN_TEST(test_red_actor_and_two_holders_ignore_active_unit_phase_and_map);
    RUN_TEST(test_link_arena_is_excluded);
    RUN_TEST(test_invalid_combatants_are_ignored);
    return UNITY_END();
}
