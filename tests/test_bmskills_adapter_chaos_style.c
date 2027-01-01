#include "unity.h"
#include <string.h>
#include "constants/characters.h"

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sActor;
static struct BattleUnit sTarget;
static struct SkillGrant sSavedGrant;

static void equip(struct BattleUnit * bu, u16 item, u32 attributes)
{
    bu->weapon = bu->weaponBefore = 0x100 | item;
    bu->weaponAttributes = attributes;
}

static void makeFighter(struct BattleUnit * bu, int id)
{
    memset(bu, 0, sizeof(*bu));
    bu->unit = sUnits[id];
    bu->hpInitial = bu->unit.curHP;
    bu->canCounter = TRUE;
    bu->battleAttack = 12;
    bu->battleSpeed = 14;
    bu->battleHitRate = 117;
    bu->battleAvoidRate = 39;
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
    equip(&sActor, ITEM_SWORD_IRON, IA_WEAPON);
    equip(&sTarget, ITEM_ANIMA_FIRE, IA_WEAPON | IA_MAGIC);
    sSavedGrant = sSkillGrants[0];
}

void tearDown(void)
{
    sSkillGrants[0] = sSavedGrant;
}

static void assertBonus(int bonus)
{
    struct BattleUnit actor;
    struct BattleUnit target;
    struct Unit units[ADAPTER_MAX_ID];
    u8 map[MAP_H][MAP_W];

    memcpy(&actor, &sActor, sizeof(actor));
    memcpy(&target, &sTarget, sizeof(target));
    memcpy(units, sUnits, sizeof(units));
    memcpy(map, sMapRows, sizeof(map));
    ApplySkillChaosStyle(&actor, &target);
    TEST_ASSERT_EQUAL_INT(sActor.battleSpeed + bonus, actor.battleSpeed);
    TEST_ASSERT_EQUAL_INT(sActor.battleAvoidRate + 2 * bonus, actor.battleAvoidRate);
    actor.battleSpeed = sActor.battleSpeed;
    actor.battleAvoidRate = sActor.battleAvoidRate;
    TEST_ASSERT_EQUAL_MEMORY(&sActor, &actor, sizeof(actor));
    TEST_ASSERT_EQUAL_MEMORY(&sTarget, &target, sizeof(target));
    TEST_ASSERT_EQUAL_MEMORY(units, sUnits, sizeof(units));
    TEST_ASSERT_EQUAL_MEMORY(map, sMapRows, sizeof(map));
}

static void test_catalog_and_initiator_class_only(void)
{
    TEST_ASSERT_EQUAL_INT(42, SKILL_CHAOS_STYLE);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(SKILL_CHAOS_STYLE, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_OPPOSITE_STYLE_SPEED, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(3, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_CHAOS_STYLE, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CLASS, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CLASS_EIRIKA_LORD, sSkillGrants[0].ownerId);
    assertBonus(3);
    sCharacterData[2].number = CHARACTER_SETH;
    assertBonus(3);
    sClassData[130].number = CLASS_EIRIKA_LORD;
    assertBonus(3);
    sClassData[2].number = CLASS_PALADIN;
    assertBonus(0);
    sCharacterData[2].number = CHARACTER_EIRIKA;
    assertBonus(0);
}

static void test_both_style_orders_and_equal_styles(void)
{
    assertBonus(3);
    assertBonus(3);
    equip(&sActor, ITEM_ANIMA_FIRE, IA_WEAPON | IA_MAGIC);
    assertBonus(0);
    equip(&sTarget, ITEM_SWORD_IRON, IA_WEAPON);
    assertBonus(3);
    equip(&sActor, ITEM_SWORD_RAPIER, IA_WEAPON);
    assertBonus(0);
}

static void test_use_prepared_magic_sword_attributes(void)
{
    equip(&sActor, ITEM_SWORD_LIGHTBRAND, IA_WEAPON);
    assertBonus(3);
    sActor.weaponAttributes |= IA_MAGICDAMAGE;
    assertBonus(0);
    equip(&sTarget, ITEM_SWORD_WINDSWORD, IA_WEAPON);
    assertBonus(3);
    sTarget.weaponAttributes |= IA_MAGICDAMAGE;
    assertBonus(0);
    equip(&sTarget, ITEM_SWORD_RUNESWORD, IA_WEAPON | IA_MAGICDAMAGE);
    assertBonus(0);
    equip(&sActor, ITEM_SWORD_IRON, IA_WEAPON);
    assertBonus(3);
}

static void test_counter_range_does_not_erase_equipped_weapon(void)
{
    sTarget.weapon = 0;
    sTarget.canCounter = FALSE;
    assertBonus(3);
    sTarget.weaponBefore = 0;
    assertBonus(0);
    equip(&sTarget, ITEM_ANIMA_FIRE, IA_WEAPON | IA_MAGIC);
    sActor.weapon = 0;
    assertBonus(0);
}

static void test_invalid_broken_and_nonweapons(void)
{
    equip(&sActor, ITEM_NONE, IA_WEAPON);
    assertBonus(0);
    equip(&sActor, ITEM_SWORD_IRON, IA_WEAPON);
    equip(&sTarget, 0xFF, IA_WEAPON | IA_MAGIC);
    assertBonus(0);
    equip(&sTarget, ITEM_MONSTER_STONE, IA_WEAPON | IA_MAGIC);
    assertBonus(0);
    equip(&sTarget, ITEM_ANIMA_FIRE, IA_MAGIC);
    assertBonus(0);
    sTarget.weaponAttributes |= IA_WEAPON | IA_STAFF;
    assertBonus(0);
    sTarget.weapon = sTarget.weaponBefore = ITEM_ANIMA_FIRE;
    sTarget.weaponAttributes = IA_WEAPON | IA_MAGIC;
    assertBonus(0);
    sTarget.weaponAttributes |= IA_UNBREAKABLE;
    assertBonus(3);
}

static void test_selected_and_projected_attack_tile(void)
{
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    sActor.unit.xPos = 5;
    sActor.unit.yPos = 4;
    assertBonus(3);
    sUnits[2].state = US_HIDDEN;
    sMapRows[5][4] = 0;
    sActor.unit = sUnits[2];
    assertBonus(3);
}

static void test_invalid_pair_and_bad_catalog(void)
{
    ApplySkillChaosStyle(NULL, &sTarget);
    ApplySkillChaosStyle(&sActor, NULL);
    TEST_ASSERT_EQUAL_INT(14, sActor.battleSpeed);
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    assertBonus(0);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    assertBonus(0);
    gBmSt.gameStateBits = 0;
    sUnits[130].curHP = 0;
    assertBonus(0);
    sUnits[130].curHP = 20;
    sMapRows[5][5] = 0;
    assertBonus(0);
    sMapRows[5][5] = 130;
    sSkillGrants[0].source = 254;
    assertBonus(0);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_catalog_and_initiator_class_only);
    RUN_TEST(test_both_style_orders_and_equal_styles);
    RUN_TEST(test_use_prepared_magic_sword_attributes);
    RUN_TEST(test_counter_range_does_not_erase_equipped_weapon);
    RUN_TEST(test_invalid_broken_and_nonweapons);
    RUN_TEST(test_selected_and_projected_attack_tile);
    RUN_TEST(test_invalid_pair_and_bad_catalog);
    return UNITY_END();
}
