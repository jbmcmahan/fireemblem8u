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
    sTarget.weaponBefore = sTarget.weapon = 0x100 | ITEM_SWORD_STEEL;
    sSavedGrant = sSkillGrants[0];
}

void tearDown(void)
{
    sSkillGrants[0] = sSavedGrant;
}

static void test_weapon_insight_catalog(void)
{
    TEST_ASSERT_EQUAL_INT(35, SKILL_WEAPON_INSIGHT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(SKILL_WEAPON_INSIGHT, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_LOWER_WEAPON_RANK_CRIT, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(20, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_WEAPON_INSIGHT, sSkillGrants[0].skillId);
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
    ApplySkillWeaponInsight(&actor, &target);

    TEST_ASSERT_EQUAL_INT(actorCrit, actor.battleCritRate);
    TEST_ASSERT_EQUAL_INT(targetCrit, target.battleCritRate);
    actor.battleCritRate = sActor.battleCritRate;
    target.battleCritRate = sTarget.battleCritRate;
    TEST_ASSERT_EQUAL_MEMORY(&sActor, &actor, sizeof(actor));
    TEST_ASSERT_EQUAL_MEMORY(&sTarget, &target, sizeof(target));
    TEST_ASSERT_EQUAL_MEMORY(units, sUnits, sizeof(units));
    TEST_ASSERT_EQUAL_MEMORY(map, sMapRows, sizeof(map));
}

static void test_selected_weapon_rank_not_proficiency(void)
{
    sActor.unit.ranks[ITYPE_SWORD] = WPN_EXP_S;
    sTarget.unit.ranks[ITYPE_SWORD] = WPN_EXP_D;
    sTarget.weaponBefore = sTarget.weapon = 0x100 | ITEM_SWORD_IRON;
    assertCrit(14, 14);
    sTarget.weaponBefore = sTarget.weapon = 0x100 | ITEM_SWORD_STEEL;
    assertCrit(34, 14);
    assertCrit(34, 14);
    sActor.battleCritRate = 95;
    assertCrit(115, 14);
    sActor.weaponBefore = sActor.weapon = 0x100 | ITEM_SWORD_SILVER;
    assertCrit(95, 14);
}

static void test_lower_rank_can_belong_to_either_holder(void)
{
    sCharacterData[130].number = CHARACTER_EIRIKA;
    sTarget.weaponBefore = sTarget.weapon = 0x100 | ITEM_SWORD_IRON;
    sActor.weaponBefore = sActor.weapon = 0x100 | ITEM_SWORD_STEEL;
    assertCrit(14, 34);
    sTarget.weaponBefore = sTarget.weapon = 0x100 | ITEM_SWORD_SILVER;
    assertCrit(34, 14);
    sCharacterData[2].number = CHARACTER_SETH;
    assertCrit(14, 14);
}

static void test_out_of_range_foe_still_has_equipped_weapon(void)
{
    sTarget.weaponBefore = 0x100 | ITEM_SWORD_STEEL;
    sTarget.weapon = 0;
    sTarget.canCounter = FALSE;
    assertCrit(34, 14);
    sTarget.weaponBefore = 0;
    assertCrit(14, 14);
}

static void test_unranked_invalid_and_nonweapons_do_not_qualify(void)
{
    sTarget.weaponBefore = sTarget.weapon = 0x100 | ITEM_SWORD_SILVER;
    sActor.weaponBefore = sActor.weapon = 0x100 | ITEM_SWORD_RAPIER;
    assertCrit(14, 14);
    sActor.weaponBefore = sActor.weapon = 0x100 | ITEM_NONE;
    assertCrit(14, 14);
    sActor.weaponBefore = sActor.weapon = 0x1FF;
    assertCrit(14, 14);
    sActor.weaponBefore = sActor.weapon = ITEM_SWORD_IRON;
    assertCrit(14, 14);
    sActor.weaponAttributes = IA_WEAPON | IA_UNBREAKABLE;
    assertCrit(34, 14);
    sTarget.weaponAttributes = IA_STAFF | IA_WEAPON;
    assertCrit(14, 14);
    sTarget.weaponAttributes = 0;
    assertCrit(14, 14);
    sTarget.weaponAttributes = IA_WEAPON;
    sTarget.weaponBefore = sTarget.weapon = 0x100 | ITEM_SWORD_RAPIER;
    assertCrit(14, 14);
}

static void test_projected_and_selected_actor_and_status(void)
{
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    sActor.unit.xPos = 5;
    sActor.unit.yPos = 4;
    assertCrit(34, 14);
    sUnits[2].state = US_HIDDEN;
    sMapRows[5][4] = 0;
    makeFighter(&sActor, 2);
    assertCrit(34, 14);
    ApplySkillRawCritBonus(&sActor);
    TEST_ASSERT_EQUAL_INT(14, sActor.battleCritRate);
}

static void test_invalid_pair_or_catalog_is_inert(void)
{
    ApplySkillWeaponInsight(&sActor, NULL);
    ApplySkillWeaponInsight(NULL, &sTarget);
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
    RUN_TEST(test_weapon_insight_catalog);
    RUN_TEST(test_selected_weapon_rank_not_proficiency);
    RUN_TEST(test_lower_rank_can_belong_to_either_holder);
    RUN_TEST(test_out_of_range_foe_still_has_equipped_weapon);
    RUN_TEST(test_unranked_invalid_and_nonweapons_do_not_qualify);
    RUN_TEST(test_projected_and_selected_actor_and_status);
    RUN_TEST(test_invalid_pair_or_catalog_is_inert);
    return UNITY_END();
}
