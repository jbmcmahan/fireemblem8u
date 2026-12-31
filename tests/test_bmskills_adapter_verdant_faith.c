#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sActor;
static struct BattleUnit sTarget;
static struct SkillAdjacencyEffect sSavedEffect;

void setUp(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 20, 20, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 20, 20, 0);
    memset(&sActor, 0, sizeof(sActor));
    memset(&sTarget, 0, sizeof(sTarget));
    sActor.unit = sUnits[2];
    sTarget.unit = sUnits[130];
    sActor.battleHitRate = 98;
    sTarget.battleHitRate = 75;
    sSavedEffect = sSkillAdjacencyEffects[0];
}

void tearDown(void)
{
    sSkillAdjacencyEffects[0] = sSavedEffect;
}

static void assertHit(int actorHit, int targetHit)
{
    struct BattleUnit actor;
    struct BattleUnit target;
    struct Unit units[ADAPTER_MAX_ID];
    u8 map[MAP_H][MAP_W];

    memcpy(&actor, &sActor, sizeof(actor));
    memcpy(&target, &sTarget, sizeof(target));
    memcpy(units, sUnits, sizeof(units));
    memcpy(map, sMapRows, sizeof(map));
    ApplySkillVerdantFaith(&actor, &target);

    TEST_ASSERT_EQUAL_INT(actorHit, actor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(targetHit, target.battleHitRate);
    actor.battleHitRate = sActor.battleHitRate;
    target.battleHitRate = sTarget.battleHitRate;
    TEST_ASSERT_EQUAL_MEMORY(&sActor, &actor, sizeof(actor));
    TEST_ASSERT_EQUAL_MEMORY(&sTarget, &target, sizeof(target));
    TEST_ASSERT_EQUAL_MEMORY(units, sUnits, sizeof(units));
    TEST_ASSERT_EQUAL_MEMORY(map, sMapRows, sizeof(map));
}

static void test_verdant_faith_catalog(void)
{
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_ADJACENCY_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_VERDANT_FAITH, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_ADJACENCY_HIT, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(0, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_SETH, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillAdjacencyEffects[0].partnerCharId);
    TEST_ASSERT_EQUAL_INT(10, sSkillAdjacencyEffects[0].bonus);
}

static void test_both_roles_and_repeated_forecasts(void)
{
    assertHit(108, 75);
    assertHit(108, 75);
    sCharacterData[1].number = CHARACTER_EIRIKA;
    sCharacterData[2].number = CHARACTER_SETH;
    assertHit(108, 75);
    sCharacterData[1].number = CHARACTER_FRANZ;
    assertHit(98, 75);
    sCharacterData[130].number = CHARACTER_EIRIKA;
    assertHit(98, 75);
}

static void test_each_faction_checks_its_own_allies_once(void)
{
    SetupUnit(3, CHARACTER_SETH, CLASS_PALADIN, 3, 5, 20, 20, 0);
    SetupUnit(131, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 5, 16, 16, 0);
    sCharacterData[130].number = CHARACTER_SETH;
    assertHit(108, 85);
    sCharacterData[130].number = CHARACTER_EIRIKA;
    sCharacterData[131].number = CHARACTER_SETH;
    assertHit(108, 85);
    SetupUnit(65, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 20, 20, 0);
    sCharacterData[3].number = CHARACTER_FRANZ;
    assertHit(98, 85);
}

static void test_projected_tile_replaces_roster_position(void)
{
    sActor.unit.xPos = 3;
    assertHit(98, 75);
    sActor.unit.yPos = 4;
    assertHit(108, 75);
    sActor.unit.state = sUnits[2].state = US_HIDDEN;
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    gBmMapUnit[5][4] = 0;
    assertHit(108, 75);
}

static void test_ineligible_neighbors(void)
{
    static const u32 states[] = { US_DEAD, US_NOT_DEPLOYED, US_HIDDEN, US_RESCUED, US_BIT9 };
    int i;

    for (i = 0; i < (int)ARRAY_COUNT(states); i++)
    {
        sUnits[1].state = states[i];
        assertHit(98, 75);
    }
    sUnits[1].state = 0;
    sUnits[1].curHP = 0;
    assertHit(98, 75);
    sUnits[1].curHP = 20;
    sUnits[1].xPos++;
    assertHit(98, 75);
    sUnits[1].xPos--;
    sUnits[1].pClassData = NULL;
    assertHit(98, 75);
}

static void test_partner_configuration_and_invalid_catalog(void)
{
    sSkillAdjacencyEffects[0].bonus = 15;
    assertHit(113, 75);
    sSkillAdjacencyEffects[0].partnerCharId = CHARACTER_VANESSA;
    assertHit(98, 75);
    sCharacterData[2].number = CHARACTER_VANESSA;
    assertHit(113, 75);
    sSkillAdjacencyEffects[0].bonus = 0;
    TEST_ASSERT_FALSE(SkillPairCatalogValid());
    assertHit(98, 75);
}

static void test_ui_only_and_invalid_combat_do_not_apply(void)
{
    ApplySkillRawCritBonus(&sActor);
    TEST_ASSERT_EQUAL_INT(98, sActor.battleHitRate);
    ApplySkillVerdantFaith(&sActor, NULL);
    ApplySkillVerdantFaith(NULL, &sTarget);
    ApplySkillVerdantFaith(&sActor, &sActor);
    TEST_ASSERT_EQUAL_INT(98, sActor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(75, sTarget.battleHitRate);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    assertHit(98, 75);
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    assertHit(98, 75);
    gBmSt.gameStateBits = 0;
    sTarget.unit.state = US_IN_BALLISTA;
    assertHit(98, 75);
    sTarget.unit.state = 0;
    gBmMapUnit[5][5] = 0;
    assertHit(98, 75);
    gBmMapUnit = NULL;
    assertHit(98, 75);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_verdant_faith_catalog);
    RUN_TEST(test_both_roles_and_repeated_forecasts);
    RUN_TEST(test_each_faction_checks_its_own_allies_once);
    RUN_TEST(test_projected_tile_replaces_roster_position);
    RUN_TEST(test_ineligible_neighbors);
    RUN_TEST(test_partner_configuration_and_invalid_catalog);
    RUN_TEST(test_ui_only_and_invalid_combat_do_not_apply);
    return UNITY_END();
}
