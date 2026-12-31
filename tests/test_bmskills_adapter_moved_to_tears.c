#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static void makeActor(struct BattleUnit * bu)
{
    memset(bu, 0, sizeof(*bu));
    bu->unit = sUnits[2];
    bu->weapon = 0x100 | ITEM_SWORD_IRON;
    bu->weaponAttributes = IA_WEAPON;
    bu->canCounter = TRUE;
    bu->battleAttack = 12;
    bu->hpInitial = bu->unit.curHP;
}

static void assertUnchanged(const struct BattleUnit * before, const struct BattleUnit * after)
{
    TEST_ASSERT_EQUAL_MEMORY(before, after, sizeof(*before));
}

void setUp(void)
{
    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, US_HIDDEN);
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 20, 20, 0);
}

void tearDown(void) {}

static void test_moved_to_tears_catalog_and_pure_bounds(void)
{
    TEST_ASSERT_EQUAL_INT(24, SKILL_MOVED_TO_TEARS);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_CHAIN_ATTACK_BONUS, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(2, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT,
        sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT));
    TEST_ASSERT_EQUAL_INT(0, SkillMovedToTearsBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0));
    TEST_ASSERT_EQUAL_INT(2, SkillMovedToTearsBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1));
    TEST_ASSERT_EQUAL_INT(2, SkillMovedToTearsBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5));
    TEST_ASSERT_EQUAL_INT(0, SkillMovedToTearsBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6));
    TEST_ASSERT_EQUAL_INT(0, SkillMovedToTearsBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_SETH, CLASS_EIRIKA_LORD, 1));
}

static void test_adapter_changes_only_initiator_attack_once(void)
{
    struct BattleUnit bu;
    struct BattleUnit before;
    struct BattleUnit expected;
    struct Unit unitsBefore[ADAPTER_MAX_ID];
    u8 mapBefore[MAP_H][MAP_W];

    makeActor(&bu);
    before = bu;
    expected = bu;
    expected.battleAttack += 2;
    memcpy(unitsBefore, sUnits, sizeof(sUnits));
    memcpy(mapBefore, sMapRows, sizeof(sMapRows));
    ApplySkillMovedToTears(&bu, 1);
    TEST_ASSERT_EQUAL_MEMORY(&expected, &bu, sizeof(bu));
    TEST_ASSERT_EQUAL_MEMORY(unitsBefore, sUnits, sizeof(sUnits));
    TEST_ASSERT_EQUAL_MEMORY(mapBefore, sMapRows, sizeof(sMapRows));

    makeActor(&bu);
    before = bu;
    ApplySkillMovedToTears(&bu, 0);
    assertUnchanged(&before, &bu);
    ApplySkillMovedToTears(&bu, 6);
    assertUnchanged(&before, &bu);
    ApplySkillMovedToTears(NULL, 1);
}

static void test_adapter_requires_live_identity_map_and_prepared_weapon(void)
{
    struct BattleUnit bu;
    struct BattleUnit before;

    makeActor(&bu);
    before = bu;
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    ApplySkillMovedToTears(&bu, 1);
    assertUnchanged(&before, &bu);
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    ApplySkillMovedToTears(&bu, 1);
    assertUnchanged(&before, &bu);

    gBmSt.gameStateBits = 0;
    bu.unit.curHP = 0;
    ApplySkillMovedToTears(&bu, 1);
    TEST_ASSERT_EQUAL_INT(0, bu.unit.curHP);
    setUp();
    makeActor(&bu);
    sUnits[2].curHP = 0;
    ApplySkillMovedToTears(&bu, 1);
    TEST_ASSERT_EQUAL_INT(12, bu.battleAttack);

    setUp();
    makeActor(&bu);
    sUnits[2].index = 1;
    ApplySkillMovedToTears(&bu, 1);
    TEST_ASSERT_EQUAL_INT(12, bu.battleAttack);
    setUp();
    makeActor(&bu);
    bu.unit.pClassData = &sClassData[1];
    ApplySkillMovedToTears(&bu, 1);
    TEST_ASSERT_EQUAL_INT(12, bu.battleAttack);

    makeActor(&bu);
    bu.canCounter = FALSE;
    ApplySkillMovedToTears(&bu, 1);
    TEST_ASSERT_EQUAL_INT(12, bu.battleAttack);
    makeActor(&bu);
    bu.weapon = 0;
    ApplySkillMovedToTears(&bu, 1);
    TEST_ASSERT_EQUAL_INT(12, bu.battleAttack);
    makeActor(&bu);
    bu.battleAttack = 0xFF;
    ApplySkillMovedToTears(&bu, 1);
    TEST_ASSERT_EQUAL_INT(0xFF, bu.battleAttack);
    makeActor(&bu);
    bu.weapon = 0x100 | ITEM_STAFF_HEAL;
    bu.weaponAttributes = IA_STAFF;
    ApplySkillMovedToTears(&bu, 1);
    TEST_ASSERT_EQUAL_INT(12, bu.battleAttack);
    makeActor(&bu);
    bu.weapon = 0x100 | ITEM_MONSTER_STONE;
    bu.weaponAttributes = IA_WEAPON | IA_MAGIC;
    ApplySkillMovedToTears(&bu, 1);
    TEST_ASSERT_EQUAL_INT(12, bu.battleAttack);
    makeActor(&bu);
    bu.weapon = 0x100 | ITEM_DARK_ECLIPSE;
    bu.weaponAttributes = IA_WEAPON | IA_MAGIC;
    ApplySkillMovedToTears(&bu, 1);
    TEST_ASSERT_EQUAL_INT(12, bu.battleAttack);
}

static void test_adapter_ownership_and_malformed_catalog_fail_closed(void)
{
    struct BattleUnit bu;
    struct SkillGrant savedGrant;
    s8 savedBonus;

    makeActor(&bu);
    sCharacterData[2].number = CHARACTER_GILLIAM;
    ApplySkillMovedToTears(&bu, 1);
    TEST_ASSERT_EQUAL_INT(12, bu.battleAttack);
    sClassData[2].number = CLASS_CAVALIER;
    makeActor(&bu);
    ApplySkillMovedToTears(&bu, 1);
    TEST_ASSERT_EQUAL_INT(12, bu.battleAttack);
    sCharacterData[2].number = CHARACTER_EIRIKA;
    sClassData[2].number = CLASS_EIRIKA_LORD;

    makeActor(&bu);
    savedGrant = sSkillGrants[0];
    sSkillGrants[0].source = 254;
    ApplySkillMovedToTears(&bu, 1);
    TEST_ASSERT_EQUAL_INT(12, bu.battleAttack);
    sSkillGrants[0] = savedGrant;

    makeActor(&bu);
    savedBonus = sSkillDefs[0].bonus;
    sSkillDefs[0].bonus = 0;
    ApplySkillMovedToTears(&bu, 1);
    TEST_ASSERT_EQUAL_INT(12, bu.battleAttack);
    sSkillDefs[0].bonus = savedBonus;

    makeActor(&bu);
    ApplySkillMovedToTears(&bu, 2);
    TEST_ASSERT_EQUAL_INT(14, bu.battleAttack);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_moved_to_tears_catalog_and_pure_bounds);
    RUN_TEST(test_adapter_changes_only_initiator_attack_once);
    RUN_TEST(test_adapter_requires_live_identity_map_and_prepared_weapon);
    RUN_TEST(test_adapter_ownership_and_malformed_catalog_fail_closed);
    return UNITY_END();
}
