#include "unity.h"
#include "constants/characters.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sCaster;
static u8 sGains[0x100];

static void Equip(int item)
{
    sUnits[1].items[0] = (4 << 8) | item;
    sCaster.unit = sUnits[1];
    sCaster.weapon = sCaster.weaponBefore = sUnits[1].items[0];
}

void setUp(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 10, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 24, 30, 0);
    SetupUnit(3, CHARACTER_FRANZ, CLASS_CAVALIER, 5, 5, 8, 30, 0);
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 1;
    memset(&sCaster, 0, sizeof(sCaster));
    Equip(ITEM_STAFF_HEAL);
    sCaster.hpInitial = sCaster.unit.curHP;
    memset(sGains, 0, sizeof(sGains));
    sGains[2] = 13;
}

void tearDown(void)
{
}

static void test_diffuse_class_holder_shares_actual_gain_in_four_directions(void)
{
    TEST_ASSERT_EQUAL_INT(45, SKILL_DIFFUSE_HEALER);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_STAFF_HEAL_SHARE, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(50, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CLASS, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CLASS_EIRIKA_LORD, sSkillGrants[0].ownerId);
    SetupUnit(4, CHARACTER_GILLIAM, CLASS_CAVALIER, 3, 5, 29, 30, 0);
    SetupUnit(5, CHARACTER_VANESSA, CLASS_PEGASUS_KNIGHT, 4, 6, 3, 30, US_UNSELECTABLE);
    SetupUnit(6, CHARACTER_FRANZ, CLASS_CAVALIER, 5, 6, 2, 30, 0);
    sCharacterData[2].number = CHARACTER_FRANZ;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    TEST_ASSERT_EQUAL_INT(4, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(16, sCaster.unit.curHP);
    TEST_ASSERT_EQUAL_INT(10, sCaster.hpInitial);
    TEST_ASSERT_EQUAL_INT(16, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(24, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(14, sUnits[3].curHP);
    TEST_ASSERT_EQUAL_INT(30, sUnits[4].curHP);
    TEST_ASSERT_EQUAL_INT(9, sUnits[5].curHP);
    TEST_ASSERT_EQUAL_INT(2, sUnits[6].curHP);
}

static void test_selected_caster_persists_and_recipient_never_relays(void)
{
    sCaster.unit.state = sUnits[1].state = US_HIDDEN;
    gBmMapUnit[4][4] = 0;
    sClassData[3].number = CLASS_EIRIKA_LORD;
    SetupUnit(4, CHARACTER_GILLIAM, CLASS_CAVALIER, 6, 5, 5, 30, 0);
    SkillApplyDiffuseHealer(&sCaster, sGains);
    TEST_ASSERT_EQUAL_INT(16, sCaster.unit.curHP);
    TEST_ASSERT_EQUAL_INT(16, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(14, sUnits[3].curHP);
    TEST_ASSERT_EQUAL_INT(5, sUnits[4].curHP);
    TEST_ASSERT_EQUAL_INT(0, sGains[3]);
}

static void test_all_six_healing_staves_only(void)
{
    int items[] = { ITEM_STAFF_HEAL, ITEM_STAFF_MEND, ITEM_STAFF_RECOVER, ITEM_STAFF_PHYSIC,
        ITEM_STAFF_FORTIFY, ITEM_STAFF_LATONA, ITEM_STAFF_RESTORE, ITEM_VULNERARY, ITEM_PACKED_MEAL,
        ITEM_ELIXIR, ITEM_STAFF_BARRIER, ITEM_STAFF_RESCUE };
    int i;

    for (i = 0; i < (int)ARRAY_COUNT(items); i++)
    {
        setUp();
        Equip(items[i]);
        SkillApplyDiffuseHealer(&sCaster, sGains);
        TEST_ASSERT_EQUAL_INT(i < 6 ? 2 : 0, sAddHpCalls);
        TEST_ASSERT_EQUAL_INT(i < 6 ? 16 : 10, sCaster.unit.curHP);
        TEST_ASSERT_EQUAL_INT((4 << 8) | items[i], sCaster.unit.items[0]);
    }
}

static void test_multiple_fortify_holders_keep_direct_gains_separate(void)
{
    Equip(ITEM_STAFF_FORTIFY);
    sClassData[3].number = CLASS_EIRIKA_LORD;
    sGains[3] = 5;
    SetupUnit(4, CHARACTER_GILLIAM, CLASS_CAVALIER, 6, 5, 5, 30, 0);
    SkillApplyDiffuseHealer(&sCaster, sGains);
    TEST_ASSERT_EQUAL_INT(16, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(26, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(14, sUnits[3].curHP);
    TEST_ASSERT_EQUAL_INT(7, sUnits[4].curHP);
    TEST_ASSERT_EQUAL_INT(5, sGains[3]);
}

static void test_no_nonholder_no_overheal_no_revival(void)
{
    sClassData[2].number = CLASS_CAVALIER;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    sClassData[2].number = CLASS_EIRIKA_LORD;
    sGains[2] = 1;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    sGains[2] = 0;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    sGains[2] = 24;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    sGains[2] = 13;
    sUnits[1].curHP = sCaster.unit.curHP = 30;
    sUnits[3].curHP = 0;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);
}

static void test_rejects_stale_hidden_rescued_or_nonfaction_neighbors(void)
{
    sUnits[1].curHP = sCaster.unit.curHP = 30;
    SetupUnit(65, CHARACTER_GILLIAM, CLASS_CAVALIER, 3, 5, 5, 30, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 4, 6, 5, 30, 0);
    sUnits[3].state = US_HIDDEN;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    sUnits[3].state = US_RESCUED;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    sUnits[3].state = US_DEAD;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    sUnits[3].state = 0;
    gBmMapUnit[5][5] = 0;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);
}

static void test_malformed_map_actor_holder_or_catalog_fails_closed(void)
{
    s8 saved = sSkillDefs[0].bonus;
    SkillApplyDiffuseHealer(NULL, sGains);
    SkillApplyDiffuseHealer(&sCaster, NULL);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    gBmSt.gameStateBits = 0;
    sCaster.weaponSlotIndex = 0xFF;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    sCaster.weaponSlotIndex = 0;
    sCaster.weapon = 0;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    sCaster.weapon = sCaster.weaponBefore;
    sUnits[2].state = US_HIDDEN;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    sUnits[2].state = 0;
    sUnits[2].index = 4;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    sUnits[2].index = 2;
    sSkillDefs[0].bonus = 101;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    sSkillDefs[0].bonus = saved;
    gBmMapUnit = NULL;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);
}

static void test_red_deployment_and_map_edge(void)
{
    SetupUnit(129, CHARACTER_ONEILL, CLASS_BRIGAND, 1, 0, 5, 25, 0);
    SetupUnit(130, CHARACTER_FRANZ, CLASS_EIRIKA_LORD, 0, 0, 20, 30, 0);
    gActiveUnit = &sUnits[129];
    gActiveUnitId = 129;
    gActiveUnit->items[0] = sCaster.weapon;
    sCaster.unit = *gActiveUnit;
    sGains[130] = 10;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(10, sUnits[129].curHP);
    TEST_ASSERT_EQUAL_INT(10, sCaster.unit.curHP);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_diffuse_class_holder_shares_actual_gain_in_four_directions);
    RUN_TEST(test_selected_caster_persists_and_recipient_never_relays);
    RUN_TEST(test_all_six_healing_staves_only);
    RUN_TEST(test_multiple_fortify_holders_keep_direct_gains_separate);
    RUN_TEST(test_no_nonholder_no_overheal_no_revival);
    RUN_TEST(test_rejects_stale_hidden_rescued_or_nonfaction_neighbors);
    RUN_TEST(test_malformed_map_actor_holder_or_catalog_fails_closed);
    RUN_TEST(test_red_deployment_and_map_edge);
    return UNITY_END();
}
