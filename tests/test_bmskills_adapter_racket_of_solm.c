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

static void test_racket_of_solm_catalog(void)
{
    TEST_ASSERT_EQUAL_INT(27, SKILL_RACKET_OF_SOLM);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(SKILL_RACKET_OF_SOLM, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_FOE_CRIT_AURA, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(5, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_RACKET_OF_SOLM, sSkillGrants[0].skillId);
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
    ApplySkillRacketOfSolm(&actor, &target);

    TEST_ASSERT_EQUAL_INT(actorCrit, actor.battleCritRate);
    TEST_ASSERT_EQUAL_INT(targetCrit, target.battleCritRate);
    actor.battleCritRate = sActor.battleCritRate;
    target.battleCritRate = sTarget.battleCritRate;
    TEST_ASSERT_EQUAL_MEMORY(&sActor, &actor, sizeof(actor));
    TEST_ASSERT_EQUAL_MEMORY(&sTarget, &target, sizeof(target));
    TEST_ASSERT_EQUAL_MEMORY(units, sUnits, sizeof(units));
    TEST_ASSERT_EQUAL_MEMORY(map, sMapRows, sizeof(map));
}

static void test_combatant_holders_and_floor(void)
{
    assertCrit(14, 9);
    sCharacterData[130].number = CHARACTER_EIRIKA;
    assertCrit(9, 9);
    sCharacterData[2].number = CHARACTER_SETH;
    assertCrit(9, 14);
    sActor.battleCritRate = 3;
    assertCrit(0, 14);
    sActor.battleCritRate = 0;
    assertCrit(0, 14);
}

static void test_bystander_aura_centers_on_foe_and_never_stacks(void)
{
    sCharacterData[2].number = CHARACTER_SETH;
    // This green source is three tiles from the blue ally, four from the red foe.
    SetupUnit(65, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 2, 4, 16, 16, US_UNSELECTABLE);
    assertCrit(14, 14);
    sMapRows[4][2] = 0;
    sUnits[65].xPos = 3;
    sMapRows[4][3] = 65;
    assertCrit(14, 9);

    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 6, 16, 16, 0);
    assertCrit(14, 9);
    sCharacterData[2].number = CHARACTER_EIRIKA;
    assertCrit(14, 9);
    SetupUnit(129, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 2, 16, 16, 0);
    assertCrit(9, 9);
}

static void test_hidden_or_invalid_sources_do_not_project(void)
{
    sCharacterData[2].number = CHARACTER_SETH;
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 4, 16, 16, US_HIDDEN);
    SetupUnit(3, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 16, 16, US_RESCUED);
    SetupUnit(4, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 4, 16, 16, US_DEAD);
    SetupUnit(5, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 6, 0, 16, 0);
    SetupUnit(6, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 6, 16, 16, 0);
    sUnits[6].index = 7;
    SetupUnit(193, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 5, 16, 16, 0);
    SetupUnit(129, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 3, 5, 16, 16, US_BIT9);
    gPlaySt.chapterVisionRange = 3;
    sMapRows[5][3] = 0;
    sHiddenRows[5][3] = HIDDEN_BIT_UNIT;
    assertCrit(14, 14);
    gPlaySt.faction = FACTION_RED;
    sMapRows[5][3] = 129;
    assertCrit(14, 14);
}

static void test_projected_and_selected_actor_uses_battle_position(void)
{
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    SetupUnit(129, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 2, 5, 16, 16, 0);
    sActor.unit.xPos = 5;
    sActor.unit.yPos = 4;
    assertCrit(14, 9);

    sUnits[2].state = US_HIDDEN;
    sMapRows[5][4] = 0;
    makeFighter(&sActor, 2);
    assertCrit(9, 9);
}

static void test_invalid_pair_and_catalog_do_nothing(void)
{
    ApplySkillRacketOfSolm(NULL, &sTarget);
    ApplySkillRacketOfSolm(&sActor, NULL);
    TEST_ASSERT_EQUAL_INT(14, sTarget.battleCritRate);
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
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_racket_of_solm_catalog);
    RUN_TEST(test_combatant_holders_and_floor);
    RUN_TEST(test_bystander_aura_centers_on_foe_and_never_stacks);
    RUN_TEST(test_hidden_or_invalid_sources_do_not_project);
    RUN_TEST(test_projected_and_selected_actor_uses_battle_position);
    RUN_TEST(test_invalid_pair_and_catalog_do_nothing);
    return UNITY_END();
}
