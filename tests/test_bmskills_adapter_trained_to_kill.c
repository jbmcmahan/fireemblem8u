#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sActor;
static struct BattleUnit sTarget;
static struct SkillGrant sSavedGrant;

static void makeFighter(struct BattleUnit * bu, int id)
{
    memset(bu, 0, sizeof(*bu));
    bu->unit = sUnits[id];
    bu->hpInitial = bu->unit.curHP;
    bu->weapon = bu->weaponBefore = 0x100 | ITEM_SWORD_IRON;
    bu->weaponAttributes = IA_WEAPON;
    bu->canCounter = TRUE;
    bu->battleAttack = 12;
    bu->battleHitRate = 117;
    bu->battleAvoidRate = 21;
    bu->battleCritRate = 14;
    bu->battleEffectiveHitRate = 77;
    bu->battleEffectiveCritRate = 9;
}

void setUp(void)
{
    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 20, 20, 0);
    makeFighter(&sActor, 2);
    makeFighter(&sTarget, 130);
    sSavedGrant = sSkillGrants[0];
}

void tearDown(void)
{
    sSkillGrants[0] = sSavedGrant;
}

static void test_trained_to_kill_catalog(void)
{
    TEST_ASSERT_EQUAL_INT(33, SKILL_TRAINED_TO_KILL);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(SKILL_TRAINED_TO_KILL, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_TERRAIN_AVOID_CRIT, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(15, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_TRAINED_TO_KILL, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
}

static void assertCrit(int actorCrit, int targetCrit)
{
    struct BattleUnit actor;
    struct BattleUnit target;
    struct Unit units[ADAPTER_MAX_ID];
    u8 map[MAP_H][MAP_W];

    memcpy(&actor, &sActor, sizeof(actor));
    memcpy(&target, &sTarget, sizeof(target));
    memcpy(units, sUnits, sizeof(units));
    memcpy(map, sMapRows, sizeof(map));
    ApplySkillTrainedToKill(&actor, &target);

    TEST_ASSERT_EQUAL_INT(actorCrit, actor.battleCritRate);
    TEST_ASSERT_EQUAL_INT(targetCrit, target.battleCritRate);
    actor.battleCritRate = sActor.battleCritRate;
    target.battleCritRate = sTarget.battleCritRate;
    TEST_ASSERT_EQUAL_MEMORY(&sActor, &actor, sizeof(actor));
    TEST_ASSERT_EQUAL_MEMORY(&sTarget, &target, sizeof(target));
    TEST_ASSERT_EQUAL_MEMORY(units, sUnits, sizeof(units));
    TEST_ASSERT_EQUAL_MEMORY(map, sMapRows, sizeof(map));
}

static void test_prepared_terrain_is_the_only_trigger(void)
{
    sActor.battleAvoidRate = 90;
    sTarget.terrainAvoid = 20;
    assertCrit(14, 14);
    sActor.terrainAvoid = -10;
    assertCrit(14, 14);
    sActor.terrainAvoid = 1;
    assertCrit(29, 14);
    sActor.terrainAvoid = 30;
    assertCrit(29, 14);
    sActor.battleCritRate = 95;
    assertCrit(110, 14);
}

static void test_both_holders_qualify_independently(void)
{
    sCharacterData[130].number = CHARACTER_EIRIKA;
    sTarget.terrainAvoid = 20;
    assertCrit(14, 29);
    sActor.terrainAvoid = 10;
    assertCrit(29, 29);
    sCharacterData[2].number = CHARACTER_SETH;
    assertCrit(14, 29);
}

static void test_projected_and_selected_actor(void)
{
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    sActor.unit.xPos = 5;
    sActor.unit.yPos = 4;
    sActor.terrainAvoid = 20;
    assertCrit(29, 14);
    sActor.terrainAvoid = 0;
    assertCrit(14, 14);

    sUnits[2].state = US_HIDDEN;
    sMapRows[5][4] = 0;
    makeFighter(&sActor, 2);
    sActor.terrainAvoid = 20;
    assertCrit(29, 14);
}

static void test_status_screen_and_battle_use_the_same_terrain_bonus(void)
{
    struct BattleUnit ui;

    sActor.terrainAvoid = 20;
    ui = sActor;
    ApplySkillRawCritBonus(&ui);
    TEST_ASSERT_EQUAL_INT(29, ui.battleCritRate);
    assertCrit(29, 14);

    ui = sActor;
    ui.terrainAvoid = 0;
    ApplySkillRawCritBonus(&ui);
    TEST_ASSERT_EQUAL_INT(14, ui.battleCritRate);
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    ui = sActor;
    ApplySkillRawCritBonus(&ui);
    TEST_ASSERT_EQUAL_INT(14, ui.battleCritRate);
}

static void test_invalid_pair_or_catalog_is_inert(void)
{
    sActor.terrainAvoid = 20;
    ApplySkillTrainedToKill(&sActor, NULL);
    ApplySkillTrainedToKill(NULL, &sTarget);
    TEST_ASSERT_EQUAL_INT(14, sActor.battleCritRate);
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    assertCrit(14, 14);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    assertCrit(14, 14);
    gBmSt.gameStateBits = 0;
    sUnits[2].curHP = 0;
    assertCrit(14, 14);
    sUnits[2].curHP = 16;
    sMapRows[5][5] = 0;
    assertCrit(14, 14);
    sMapRows[5][5] = 130;
    sSkillGrants[0].source = 254;
    assertCrit(14, 14);
    ApplySkillRawCritBonus(&sActor);
    TEST_ASSERT_EQUAL_INT(14, sActor.battleCritRate);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_trained_to_kill_catalog);
    RUN_TEST(test_prepared_terrain_is_the_only_trigger);
    RUN_TEST(test_both_holders_qualify_independently);
    RUN_TEST(test_projected_and_selected_actor);
    RUN_TEST(test_status_screen_and_battle_use_the_same_terrain_bonus);
    RUN_TEST(test_invalid_pair_or_catalog_is_inert);
    return UNITY_END();
}
