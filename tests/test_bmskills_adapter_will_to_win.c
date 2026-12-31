#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#define GetItemHpBonus FixtureHpBonus
#define GetUnitEquippedWeapon FixtureEquipped
#include "fixtures/skill_adapter.h"
#undef GetUnitEquippedWeapon
#undef GetItemHpBonus

// A synthetic +4 HP weapon isolates the original and selected bonuses.
int GetItemHpBonus(int item)
{
    return GetItemIndex(item) == ITEM_SWORD_STEEL ? 4 : 0;
}

u16 GetUnitEquippedWeapon(struct Unit * unit)
{
    return unit->items[0];
}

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
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 8, 16, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 20, 20, 0);
    makeFighter(&sActor, 2);
    makeFighter(&sTarget, 130);
    sSavedGrant = sSkillGrants[0];
}

void tearDown(void)
{
    sSkillGrants[0] = sSavedGrant;
}

static void test_will_to_win_catalog(void)
{
    TEST_ASSERT_EQUAL_INT(36, SKILL_WILL_TO_WIN);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(SKILL_WILL_TO_WIN, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_LOW_HP_HIT_AVOID, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(20, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_WILL_TO_WIN, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
}

static void assertRates(int actorBonus, int targetBonus)
{
    struct BattleUnit actor;
    struct BattleUnit target;
    struct Unit units[ADAPTER_MAX_ID];
    u8 map[MAP_H][MAP_W];

    memcpy(&actor, &sActor, sizeof(actor));
    memcpy(&target, &sTarget, sizeof(target));
    memcpy(units, sUnits, sizeof(units));
    memcpy(map, sMapRows, sizeof(map));
    ApplySkillWillToWin(&actor, &target);

    TEST_ASSERT_EQUAL_INT(sActor.battleHitRate + actorBonus, actor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(sActor.battleAvoidRate + actorBonus, actor.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(sTarget.battleHitRate + targetBonus, target.battleHitRate);
    TEST_ASSERT_EQUAL_INT(sTarget.battleAvoidRate + targetBonus, target.battleAvoidRate);
    actor.battleHitRate = sActor.battleHitRate;
    actor.battleAvoidRate = sActor.battleAvoidRate;
    target.battleHitRate = sTarget.battleHitRate;
    target.battleAvoidRate = sTarget.battleAvoidRate;
    TEST_ASSERT_EQUAL_MEMORY(&sActor, &actor, sizeof(actor));
    TEST_ASSERT_EQUAL_MEMORY(&sTarget, &target, sizeof(target));
    TEST_ASSERT_EQUAL_MEMORY(units, sUnits, sizeof(units));
    TEST_ASSERT_EQUAL_MEMORY(map, sMapRows, sizeof(map));
}

static void test_threshold_uses_starting_hp_and_both_roles(void)
{
    sCharacterData[130].number = CHARACTER_EIRIKA;
    assertRates(20, 0);
    assertRates(20, 0);
    sTarget.hpInitial = sUnits[130].curHP = sTarget.unit.curHP = 10;
    sTarget.canCounter = FALSE;
    sTarget.weapon = 0;
    assertRates(20, 20);
    sActor.hpInitial = sUnits[2].curHP = sActor.unit.curHP = 9;
    assertRates(0, 20);

    // Changing the live and projected HP after a hit cannot change the snapshot.
    sActor.unit.curHP = sUnits[2].curHP = 1;
    sTarget.unit.curHP = sUnits[130].curHP = 20;
    assertRates(0, 20);
    sTarget.hpInitial = 0;
    assertRates(0, 0);
}

static void test_equipped_max_hp_is_replaced_by_selected_bonus_once(void)
{
    sActor.hpInitial = sActor.unit.curHP = sUnits[2].curHP = 9;
    assertRates(0, 0);
    sActor.weapon = sActor.weaponBefore = 0x100 | ITEM_SWORD_STEEL;
    assertRates(20, 0);
    sActor.unit.items[0] = sActor.weapon;
    assertRates(0, 0);
    sActor.unit.maxHP = 20;
    assertRates(20, 0);
    sActor.weapon = sActor.weaponBefore = 0x100 | ITEM_SWORD_IRON;
    assertRates(0, 0);

    sCharacterData[130].number = CHARACTER_EIRIKA;
    sTarget.hpInitial = sTarget.unit.curHP = sUnits[130].curHP = 10;
    sTarget.unit.items[0] = sTarget.weaponBefore = 0x100 | ITEM_SWORD_STEEL;
    sTarget.canCounter = FALSE;
    sTarget.weapon = 0;
    assertRates(0, 20);
}

static void test_projected_and_selected_actor(void)
{
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    sActor.unit.xPos = 5;
    sActor.unit.yPos = 4;
    assertRates(20, 0);

    sUnits[2].state = US_HIDDEN;
    sMapRows[5][4] = 0;
    makeFighter(&sActor, 2);
    assertRates(20, 0);
}

static void test_ui_and_nonholders_do_not_gain_rates(void)
{
    struct BattleUnit ui = sActor;

    ApplySkillRawCritBonus(&ui);
    TEST_ASSERT_EQUAL_INT(sActor.battleHitRate, ui.battleHitRate);
    TEST_ASSERT_EQUAL_INT(sActor.battleAvoidRate, ui.battleAvoidRate);
    sCharacterData[2].number = CHARACTER_SETH;
    assertRates(0, 0);
}

static void test_invalid_pair_or_catalog_is_inert(void)
{
    ApplySkillWillToWin(&sActor, NULL);
    ApplySkillWillToWin(NULL, &sTarget);
    TEST_ASSERT_EQUAL_INT(117, sActor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(21, sActor.battleAvoidRate);
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    assertRates(0, 0);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    assertRates(0, 0);
    gBmSt.gameStateBits = 0;
    sUnits[2].curHP = 0;
    assertRates(0, 0);
    sUnits[2].curHP = 8;
    sMapRows[5][5] = 0;
    assertRates(0, 0);
    sMapRows[5][5] = 130;
    sUnits[130].state = US_RESCUED;
    assertRates(0, 0);
    sUnits[130].state = 0;
    sSkillGrants[0].source = 254;
    assertRates(0, 0);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_will_to_win_catalog);
    RUN_TEST(test_threshold_uses_starting_hp_and_both_roles);
    RUN_TEST(test_equipped_max_hp_is_replaced_by_selected_bonus_once);
    RUN_TEST(test_projected_and_selected_actor);
    RUN_TEST(test_ui_and_nonholders_do_not_gain_rates);
    RUN_TEST(test_invalid_pair_or_catalog_is_inert);
    return UNITY_END();
}
