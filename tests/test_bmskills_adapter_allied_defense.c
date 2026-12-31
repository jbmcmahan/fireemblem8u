#include "unity.h"
#include "constants/characters.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sActor;
static struct BattleUnit sTarget;
static struct SkillDef sSavedDef;

static void setupLine(int allyX, int allyY, int foeX, int foeY)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, allyX, allyY, 20, 20, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, foeX, foeY, 20, 20, 0);
    memset(&sActor, 0, sizeof(sActor));
    memset(&sTarget, 0, sizeof(sTarget));
    sActor.unit = sUnits[2];
    sTarget.unit = sUnits[130];
    sActor.battleDefense = 7;
    sTarget.battleDefense = 4;
}

void setUp(void)
{
    setupLine(3, 5, 5, 5);
    sSavedDef = sSkillDefs[0];
}

void tearDown(void)
{
    sSkillDefs[0] = sSavedDef;
}

static void assertDefense(int actorDefense, int targetDefense)
{
    struct BattleUnit actor;
    struct BattleUnit target;
    struct Unit units[ADAPTER_MAX_ID];
    u8 map[MAP_H][MAP_W];

    memcpy(&actor, &sActor, sizeof(actor));
    memcpy(&target, &sTarget, sizeof(target));
    memcpy(units, sUnits, sizeof(units));
    memcpy(map, sMapRows, sizeof(map));
    ApplySkillAlliedDefense(&actor, &target);

    TEST_ASSERT_EQUAL_INT(actorDefense, actor.battleDefense);
    TEST_ASSERT_EQUAL_INT(targetDefense, target.battleDefense);
    actor.battleDefense = sActor.battleDefense;
    target.battleDefense = sTarget.battleDefense;
    TEST_ASSERT_EQUAL_MEMORY(&sActor, &actor, sizeof(actor));
    TEST_ASSERT_EQUAL_MEMORY(&sTarget, &target, sizeof(target));
    TEST_ASSERT_EQUAL_MEMORY(units, sUnits, sizeof(units));
    TEST_ASSERT_EQUAL_MEMORY(map, sMapRows, sizeof(map));
}

static void test_catalog_is_class_based_and_configurable(void)
{
    TEST_ASSERT_EQUAL_INT(38, SKILL_ALLIED_DEFENSE);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_ALLIED_DEFENSE, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_ALLIED_LINE_DEFENSE, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(3, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_ALLIED_DEFENSE, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CLASS, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CLASS_EIRIKA_LORD, sSkillGrants[0].ownerId);
    assertDefense(10, 4);
    sCharacterData[2].number = CHARACTER_FRANZ;
    assertDefense(10, 4);
    sSkillDefs[0].bonus = 9;
    assertDefense(16, 4);
    sSkillDefs[0].bonus = 0;
    TEST_ASSERT_FALSE(SkillPairCatalogValid());
    assertDefense(7, 4);
    sSkillDefs[0] = sSavedDef;
    sClassData[2].number = CLASS_CAVALIER;
    assertDefense(7, 4);
}

static void test_cardinal_directions_and_ranged_foe(void)
{
    static const s8 dirs[][2] = { { 0, 1 }, { 0, -1 }, { 1, 0 }, { -1, 0 } };
    int i;
    int distance;

    for (i = 0; i < 4; i++)
    {
        int dx = dirs[i][0];
        int dy = dirs[i][1];

        for (distance = 1; distance <= 3; distance++)
        {
            setupLine(4 - dx, 5 - dy, 4 + dx * distance, 5 + dy * distance);
            assertDefense(10, 4);
            assertDefense(10, 4);
        }
    }
}

static void test_side_diagonal_gap_and_wrong_side_are_inactive(void)
{
    setupLine(4, 4, 5, 5);
    assertDefense(7, 4);
    setupLine(3, 4, 5, 6);
    assertDefense(7, 4);
    setupLine(3, 5, 5, 6);
    assertDefense(7, 4);
    setupLine(2, 5, 5, 5);
    assertDefense(7, 4);
    setupLine(5, 5, 6, 5);
    assertDefense(7, 4);
}

static void test_both_combatants_check_their_own_ally(void)
{
    sClassData[130].number = CLASS_EIRIKA_LORD;
    sTarget.canCounter = FALSE;
    sTarget.weapon = 0;
    assertDefense(10, 4);
    SetupUnit(131, CHARACTER_ONEILL, CLASS_BRIGAND, 6, 5, 20, 20, 0);
    assertDefense(10, 7);
    SetupUnit(65, CHARACTER_SETH, CLASS_PALADIN, 3, 5, 20, 20, 0);
    assertDefense(7, 7);
    SetupUnit(3, CHARACTER_SETH, CLASS_PALADIN, 6, 5, 20, 20, 0);
    assertDefense(7, 4);
}

static void test_projected_position_and_map_edges(void)
{
    // The holder's old position cannot be the rear ally.
    setupLine(3, 5, 6, 5);
    sActor.unit.xPos = 5;
    assertDefense(7, 4);
    setupLine(3, 6, 6, 6);
    sActor.unit.yPos = 6;
    assertDefense(10, 4);
    sActor.unit.state = sUnits[2].state = US_HIDDEN;
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    gBmMapUnit[5][4] = 0;
    assertDefense(10, 4);
    sActor.unit.xPos = 0;
    assertDefense(7, 4);
    sActor.unit.xPos = MAP_W - 1;
    assertDefense(7, 4);
}

static void test_excluded_and_stale_rear_neighbors(void)
{
    static const u32 states[] = { US_DEAD, US_NOT_DEPLOYED, US_HIDDEN, US_RESCUED, US_BIT9 };
    int i;

    for (i = 0; i < (int)ARRAY_COUNT(states); i++)
    {
        sUnits[1].state = states[i];
        assertDefense(7, 4);
    }
    sUnits[1].state = 0;
    sUnits[1].curHP = 0;
    assertDefense(7, 4);
    sUnits[1].curHP = 20;
    sUnits[1].yPos++;
    assertDefense(7, 4);
    sUnits[1].yPos--;
    sUnits[1].pClassData = NULL;
    assertDefense(7, 4);
}

static void test_invalid_combat_and_ui(void)
{
    ApplySkillRawCritBonus(&sActor);
    ApplySkillAlliedDefense(&sActor, NULL);
    ApplySkillAlliedDefense(NULL, &sTarget);
    ApplySkillAlliedDefense(&sActor, &sActor);
    TEST_ASSERT_EQUAL_INT(7, sActor.battleDefense);
    TEST_ASSERT_EQUAL_INT(4, sTarget.battleDefense);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    assertDefense(7, 4);
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    assertDefense(7, 4);
    gBmSt.gameStateBits = 0;
    sTarget.unit.state = US_IN_BALLISTA;
    assertDefense(7, 4);
    sTarget.unit.state = 0;
    gBmMapUnit[5][5] = 0;
    assertDefense(7, 4);
    gBmMapUnit = NULL;
    assertDefense(7, 4);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_catalog_is_class_based_and_configurable);
    RUN_TEST(test_cardinal_directions_and_ranged_foe);
    RUN_TEST(test_side_diagonal_gap_and_wrong_side_are_inactive);
    RUN_TEST(test_both_combatants_check_their_own_ally);
    RUN_TEST(test_projected_position_and_map_edges);
    RUN_TEST(test_excluded_and_stale_rear_neighbors);
    RUN_TEST(test_invalid_combat_and_ui);
    return UNITY_END();
}
