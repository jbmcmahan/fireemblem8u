#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

void setUp(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 20, 20, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 3, 4, 16, 16, 0);
    SetupUnit(3, CHARACTER_FRANZ, CLASS_CAVALIER, 3, 3, 16, 16, 0);
    SetupUnit(0x81, CHARACTER_LYON, CLASS_MAGE, 5, 4, 20, 20, 0);
    sCharacterData[2].attributes = CA_FEMALE;
}

void tearDown(void) {}

static void InitBattleUnit(struct BattleUnit * bu, int depId)
{
    memset(bu, 0, sizeof(*bu));
    bu->unit = sUnits[depId];
    bu->weapon = 1;
    bu->weaponAttributes = IA_WEAPON;
    bu->canCounter = 1;
    bu->battleAttack = depId == 1 ? 20 : 12;
    bu->battleDefense = depId == 1 ? 11 : 5;
    bu->battleHitRate = 75;
    bu->battleAvoidRate = 20;
    bu->battleCritRate = 5;
    bu->hpInitial = sUnits[depId].curHP;
}

static void CheckAttack(int blueX, int blueY, int blueBonus, int redBonus)
{
    struct BattleUnit blue;
    struct BattleUnit red;
    struct BattleUnit expectedBlue;
    struct BattleUnit expectedRed;

    InitBattleUnit(&blue, 1);
    InitBattleUnit(&red, 0x81);
    blue.unit.xPos = blueX;
    blue.unit.yPos = blueY;
    expectedBlue = blue;
    expectedRed = red;
    expectedBlue.battleAttack += blueBonus;
    expectedRed.battleAttack += redBonus;

    ApplySkillPairCombatEffects(&blue, &red);
    TEST_ASSERT_EQUAL_MEMORY(&expectedBlue, &blue, sizeof(blue));
    TEST_ASSERT_EQUAL_MEMORY(&expectedRed, &red, sizeof(red));

    InitBattleUnit(&blue, 1);
    InitBattleUnit(&red, 0x81);
    blue.unit.xPos = blueX;
    blue.unit.yPos = blueY;
    ApplySkillPairCombatEffects(&red, &blue);
    TEST_ASSERT_EQUAL_MEMORY(&expectedBlue, &blue, sizeof(blue));
    TEST_ASSERT_EQUAL_MEMORY(&expectedRed, &red, sizeof(red));
}

static void test_catalog_grants_only_seth_the_configured_pair_attack(void)
{
    TEST_ASSERT_EQUAL_INT(16, SKILL_FAIRY_TALE_FOLK);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_PAIR_ATTACK_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_SETH, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_FAIRY_TALE_FOLK, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_MIXED_PAIR_ATTACK, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(SKILL_FAIRY_TALE_FOLK, sSkillPairAttackEffects[0].skillId);
    TEST_ASSERT_EQUAL_INT(2, sSkillPairAttackEffects[0].range);
    TEST_ASSERT_EQUAL_INT(2, sSkillPairAttackEffects[0].attackBonus);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairEffectsAndAura(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT, sSkillPairGuardEffects, SKILL_CATALOG_PAIR_GUARD_COUNT,
        sSkillPairAttackEffects, SKILL_CATALOG_PAIR_ATTACK_COUNT, sSkillAuraEffects, SKILL_CATALOG_AURA_COUNT));
}

static void test_mixed_pair_applies_once_for_either_combat_role_and_holder_gender(void)
{
    CheckAttack(4, 4, 2, 0);
    sCharacterData[1].attributes = CA_FEMALE;
    CheckAttack(4, 4, 2, 0);
    sCharacterData[2].attributes = 0;
    sClassData[2].attributes = CA_FEMALE;
    CheckAttack(4, 4, 2, 0);

    SetupUnit(0x82, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 4, 16, 16, 0);
    SetupUnit(0x83, CHARACTER_FRANZ, CLASS_CAVALIER, 6, 3, 16, 16, 0);
    sCharacterData[0x82].attributes = CA_FEMALE;
    sCharacterData[0x81].number = CHARACTER_SETH;
    CheckAttack(4, 4, 2, 2);
}

static void test_two_female_or_two_male_allies_do_not_qualify(void)
{
    sClassData[3].attributes = CA_FEMALE;
    CheckAttack(4, 4, 0, 0);
    sClassData[2].attributes = CA_FEMALE;
    sCharacterData[2].attributes = 0;
    CheckAttack(4, 4, 0, 0);
    sClassData[2].attributes = 0;
    sClassData[3].attributes = 0;
    CheckAttack(4, 4, 0, 0);
}

static void test_multiple_pairs_do_not_multiply(void)
{
    SetupUnit(4, CHARACTER_NEIMI, CLASS_ARCHER_F, 5, 3, 16, 16, 0);
    SetupUnit(5, CHARACTER_GERIK, CLASS_MERCENARY, 4, 3, 16, 16, 0);
    sCharacterData[4].attributes = CA_FEMALE;
    CheckAttack(4, 4, 2, 0);
}

static void test_ineligible_allies_and_stale_or_wrong_faction_roster_entries_fail(void)
{
    static const u32 excluded[] = { US_DEAD, US_RESCUED | US_HIDDEN, US_NOT_DEPLOYED, US_BIT16 };
    unsigned i;

    for (i = 0; i < ARRAY_COUNT(excluded); i++)
    {
        sUnits[3].state = excluded[i];
        CheckAttack(4, 4, 0, 0);
    }
    sUnits[3].state = US_UNSELECTABLE;
    CheckAttack(4, 4, 2, 0);
    sUnits[3].curHP = 0;
    CheckAttack(4, 4, 0, 0);
    sUnits[3].curHP = 16;
    sMapRows[3][3] = 0;
    CheckAttack(4, 4, 0, 0);
    sMapRows[3][3] = 3;
    sUnits[3].xPos = 2;
    CheckAttack(4, 4, 0, 0);
    sUnitAllocated[3] = 0;
    SetupUnit(0x41, CHARACTER_FRANZ, CLASS_CAVALIER, 3, 3, 16, 16, 0);
    CheckAttack(4, 4, 0, 0);
}

static void test_green_holder_can_use_the_last_green_slot_but_never_blue_allies(void)
{
    struct BattleUnit green;
    struct BattleUnit red;

    SetupUnit(0x41, CHARACTER_SETH, CLASS_PALADIN, 4, 5, 20, 20, 0);
    SetupUnit(0x42, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 3, 5, 16, 16, 0);
    sCharacterData[0x42].attributes = CA_FEMALE;
    sCharacterData[2].attributes = 0;
    InitBattleUnit(&green, 0x41);
    InitBattleUnit(&red, 0x81);
    ApplySkillPairCombatEffects(&green, &red);
    TEST_ASSERT_EQUAL_INT(12, green.battleAttack);

    SetupUnit(0x54, CHARACTER_FRANZ, CLASS_CAVALIER, 3, 6, 16, 16, US_UNSELECTABLE);
    ApplySkillPairCombatEffects(&green, &red);
    TEST_ASSERT_EQUAL_INT(14, green.battleAttack);
    TEST_ASSERT_EQUAL_INT(12, red.battleAttack);
}

static void test_fog_hidden_allies_count_but_traps_and_empty_slots_do_not(void)
{
    sCharacterData[1].number = CHARACTER_FRANZ;
    sCharacterData[0x81].number = CHARACTER_SETH;
    SetupUnit(0x82, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 4, 16, 16, US_BIT9);
    SetupUnit(0x83, CHARACTER_FRANZ, CLASS_CAVALIER, 6, 3, 16, 16, US_BIT9);
    sCharacterData[0x82].attributes = CA_FEMALE;
    sMapRows[4][6] = sMapRows[3][6] = 0;
    sHiddenRows[4][6] = HIDDEN_BIT_UNIT;
    sHiddenRows[3][6] = HIDDEN_BIT_UNIT;
    gPlaySt.chapterVisionRange = 3;
    CheckAttack(4, 4, 0, 2);
    sHiddenRows[3][6] = HIDDEN_BIT_TRAP;
    CheckAttack(4, 4, 0, 0);
    sHiddenRows[3][6] = HIDDEN_BIT_UNIT;
    sUnitAllocated[0x83] = 0;
    CheckAttack(4, 4, 0, 0);
}

static void test_projected_holder_position_is_used_without_mutating_live_state(void)
{
    u8 map[MAP_H][MAP_W];
    struct Unit before[4];

    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 5, 16, 16, 0);
    SetupUnit(3, CHARACTER_FRANZ, CLASS_CAVALIER, 6, 4, 16, 16, 0);
    sCharacterData[2].attributes = CA_FEMALE;
    sUnits[1].state = US_HIDDEN;
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 1;
    memcpy(map, sMapRows, sizeof(map));
    memcpy(before, sUnits, sizeof(before));
    CheckAttack(7, 5, 2, 0);
    CheckAttack(4, 4, 0, 0);
    CheckAttack(7, 5, 2, 0);
    TEST_ASSERT_EQUAL_MEMORY(map, sMapRows, sizeof(map));
    TEST_ASSERT_EQUAL_MEMORY(before, sUnits, sizeof(before));
}

static void test_missing_weapon_staff_and_no_counter_sentinel_are_untouched(void)
{
    struct BattleUnit blue;
    struct BattleUnit red;

    InitBattleUnit(&blue, 1);
    InitBattleUnit(&red, 0x81);
    blue.weapon = 0;
    ApplySkillPairCombatEffects(&blue, &red);
    TEST_ASSERT_EQUAL_INT(20, blue.battleAttack);
    TEST_ASSERT_EQUAL_INT(12, red.battleAttack);

    blue.weapon = 1;
    blue.battleAttack = 0xFF;
    ApplySkillPairCombatEffects(&blue, &red);
    TEST_ASSERT_EQUAL_INT(0xFF, blue.battleAttack);
    TEST_ASSERT_EQUAL_INT(12, red.battleAttack);

    blue.battleAttack = 20;
    blue.canCounter = 0;
    ApplySkillPairCombatEffects(&blue, &red);
    TEST_ASSERT_EQUAL_INT(20, blue.battleAttack);
    TEST_ASSERT_EQUAL_INT(12, red.battleAttack);

    blue.canCounter = 1;
    blue.weaponAttributes = IA_STAFF;
    ApplySkillPairCombatEffects(&blue, &red);
    TEST_ASSERT_EQUAL_INT(20, blue.battleAttack);
    TEST_ASSERT_EQUAL_INT(12, red.battleAttack);

    blue.weaponAttributes = 0;
    ApplySkillPairCombatEffects(&blue, &red);
    TEST_ASSERT_EQUAL_INT(20, blue.battleAttack);
    TEST_ASSERT_EQUAL_INT(12, red.battleAttack);

    blue.weaponAttributes = IA_WEAPON;
    blue.weapon = ITEM_MONSTER_STONE;
    blue.battleAttack = 0;
    ApplySkillPairCombatEffects(&blue, &red);
    TEST_ASSERT_EQUAL_INT(0, blue.battleAttack);

    blue.weapon = ITEM_DARK_ECLIPSE;
    blue.battleAttack = 7;
    ApplySkillPairCombatEffects(&blue, &red);
    TEST_ASSERT_EQUAL_INT(7, blue.battleAttack);
}

static void test_invalid_combatants_and_link_arena_skip_both_sides(void)
{
    struct BattleUnit holder;

    InitBattleUnit(&holder, 1);
    ApplySkillPairCombatEffects(&holder, NULL);
    ApplySkillPairCombatEffects(&holder, &holder);
    TEST_ASSERT_EQUAL_INT(20, holder.battleAttack);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    CheckAttack(4, 4, 0, 0);
    gBmSt.gameStateBits = 0;
    sUnits[0x81].state = US_DEAD;
    CheckAttack(4, 4, 0, 0);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_catalog_grants_only_seth_the_configured_pair_attack);
    RUN_TEST(test_mixed_pair_applies_once_for_either_combat_role_and_holder_gender);
    RUN_TEST(test_two_female_or_two_male_allies_do_not_qualify);
    RUN_TEST(test_multiple_pairs_do_not_multiply);
    RUN_TEST(test_ineligible_allies_and_stale_or_wrong_faction_roster_entries_fail);
    RUN_TEST(test_green_holder_can_use_the_last_green_slot_but_never_blue_allies);
    RUN_TEST(test_fog_hidden_allies_count_but_traps_and_empty_slots_do_not);
    RUN_TEST(test_projected_holder_position_is_used_without_mutating_live_state);
    RUN_TEST(test_missing_weapon_staff_and_no_counter_sentinel_are_untouched);
    RUN_TEST(test_invalid_combatants_and_link_arena_skip_both_sides);
    return UNITY_END();
}
