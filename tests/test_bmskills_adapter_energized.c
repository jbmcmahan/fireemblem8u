#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

void setUp(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
}

void tearDown(void) {}

static struct BattleUnit MakeBattleUnit(int depId)
{
    struct BattleUnit bu = {0};

    bu.unit = sUnits[depId];
    bu.hpInitial = bu.unit.curHP;
    bu.canCounter = 1;
    return bu;
}

static struct BattleUnit SelfHeal(int depId, u16 item, s32 hpBefore, s32 hpAfter)
{
    struct BattleUnit bu;

    sUnits[depId].curHP = (s8)hpAfter;
    bu = MakeBattleUnit(depId);
    bu.hpInitial = (s8)hpBefore;
    bu.weapon = item;
    SkillOnBattleUnitSelfHeal(&bu);
    return bu;
}

static s32 BattleBonus(int depId, u16 weapon, u32 weaponAttributes)
{
    struct BattleUnit bu = MakeBattleUnit(depId);

    bu.weapon = weapon;
    bu.weaponAttributes = weaponAttributes;
    return SkillBattleUnitEnergizedBonus(&bu, FALSE);
}

static void test_catalog_defines_only_seths_power_bonus(void)
{
    static const struct SkillDef zeroBonus[] =
        { { SKILL_ENERGIZED, SKILL_EFFECT_SELF_HEAL_POWER, 0 } };
    static const struct SkillDef dupDefs[] =
        { { SKILL_ENERGIZED, SKILL_EFFECT_SELF_HEAL_POWER, 2 },
          { SKILL_ENERGIZED, SKILL_EFFECT_SELF_HEAL_POWER, 2 } };
    static const struct SkillGrant noGrant[] =
        { { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_BLOOD_FURY } };

    TEST_ASSERT_EQUAL_INT(13, SKILL_ENERGIZED);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_ENERGIZED, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_SELF_HEAL_POWER, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(2, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_SETH, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_ENERGIZED, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, zeroBonus, 1,
        sSkillCritEffects, 0, sSkillPhaseEffects, 0,
        sSkillAdjacencyEffects, 0, sSkillIsolationEffects, 0,
        sSkillInitiatorEffects, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, dupDefs, 2,
        sSkillCritEffects, 0, sSkillPhaseEffects, 0,
        sSkillAdjacencyEffects, 0, sSkillIsolationEffects, 0,
        sSkillInitiatorEffects, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateFullCatalog(
        noGrant, 1, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, 0, sSkillPhaseEffects, 0,
        sSkillAdjacencyEffects, 0, sSkillIsolationEffects, 0,
        sSkillInitiatorEffects, 0));
}

static void test_self_heal_sets_only_the_flag_on_the_copy(void)
{
    struct BattleUnit bu = SelfHeal(1, ITEM_VULNERARY, 13, 23);

    TEST_ASSERT_EQUAL_HEX32(US_ENERGIZED, bu.unit.state);
    TEST_ASSERT_EQUAL_UINT32(0, sUnits[1].state);
    TEST_ASSERT_EQUAL_INT(0, SkillUnitEnergizedBonus(&sUnits[1]));
    sUnits[1].state = bu.unit.state;
    TEST_ASSERT_EQUAL_INT(2, SkillUnitEnergizedBonus(&sUnits[1]));
    TEST_ASSERT_EQUAL_INT(2, BattleBonus(1, ITEM_SWORD_IRON, IA_WEAPON));
}

static void test_all_qualifying_items_including_capped_and_last_charge(void)
{
    struct BattleUnit bu;

    bu = SelfHeal(1, ITEM_VULNERARY_2, 13, 23);
    TEST_ASSERT_EQUAL_HEX32(US_ENERGIZED, bu.unit.state);
    sUnits[1].state = 0;

    bu = SelfHeal(1, ITEM_ELIXIR, 13, 30);
    TEST_ASSERT_EQUAL_HEX32(US_ENERGIZED, bu.unit.state);
    sUnits[1].state = 0;

    bu = SelfHeal(1, ITEM_VULNERARY, 29, 30);
    TEST_ASSERT_EQUAL_HEX32(US_ENERGIZED, bu.unit.state);
    sUnits[1].state = 0;

    bu = SelfHeal(1, ITEM_VULNERARY | 0x0100, 13, 23);
    TEST_ASSERT_EQUAL_HEX32(US_ENERGIZED, bu.unit.state);
    TEST_ASSERT_EQUAL_INT(ITEM_VULNERARY | 0x0100, bu.weapon);
}

static void test_rejected_heals_set_nothing_and_keep_an_existing_bonus(void)
{
    struct BattleUnit bu;

    bu = SelfHeal(1, ITEM_VULNERARY, 13, 13);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);

    bu = SelfHeal(1, ITEM_STAFF_HEAL, 13, 23);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);

    bu = SelfHeal(1, ITEM_PUREWATER, 13, 23);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);

    bu = SelfHeal(1, ITEM_ANTITOXIN, 13, 23);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);

    bu = SelfHeal(2, ITEM_VULNERARY, 16, 16);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);
    sUnits[2].curHP = 16;
    bu = SelfHeal(2, ITEM_ELIXIR, 10, 16);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);

    bu = SelfHeal(1, ITEM_VULNERARY, 13, 23);
    sUnits[1].state = bu.unit.state;
    sUnits[1].curHP = 23;
    bu = SelfHeal(1, ITEM_VULNERARY, 23, 23);
    TEST_ASSERT_EQUAL_HEX32(US_ENERGIZED, bu.unit.state);
    bu = SelfHeal(1, ITEM_STAFF_HEAL, 23, 30);
    TEST_ASSERT_EQUAL_HEX32(US_ENERGIZED, bu.unit.state);
    TEST_ASSERT_EQUAL_INT(2, SkillUnitEnergizedBonus(&sUnits[1]));
}

static void test_invalid_identity_and_non_map_contexts_reject(void)
{
    struct BattleUnit bu;

    SkillOnBattleUnitSelfHeal(NULL);

    sUnits[1].curHP = 13;
    bu = MakeBattleUnit(1);
    bu.hpInitial = 13;
    bu.unit.curHP = 23;
    bu.weapon = ITEM_VULNERARY;
    SkillOnBattleUnitSelfHeal(&bu);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);

    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    sUnits[1].curHP = 23;
    bu = MakeBattleUnit(1);
    bu.hpInitial = 13;
    bu.weapon = ITEM_VULNERARY;
    SkillOnBattleUnitSelfHeal(&bu);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);

    gActiveUnit = &sUnits[1];
    gActiveUnitId = 1;
    bu = MakeBattleUnit(1);
    bu.hpInitial = 13;
    bu.weapon = ITEM_VULNERARY;
    SkillOnBattleUnitSelfHeal(&bu);
    TEST_ASSERT_EQUAL_HEX32(US_ENERGIZED, bu.unit.state);

    gActiveUnit = NULL;
    gActiveUnitId = 0;
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    sUnits[1].curHP = 23;
    bu = MakeBattleUnit(1);
    bu.hpInitial = 13;
    bu.weapon = ITEM_VULNERARY;
    SkillOnBattleUnitSelfHeal(&bu);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);

    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    bu = MakeBattleUnit(1);
    bu.hpInitial = 13;
    bu.weapon = ITEM_VULNERARY;
    SkillOnBattleUnitSelfHeal(&bu);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);
    gBmSt.gameStateBits = 0;
}

static void test_repeated_use_and_canto_keep_a_single_bonus(void)
{
    struct BattleUnit bu = SelfHeal(1, ITEM_VULNERARY, 13, 23);

    sUnits[1].state = bu.unit.state;
    TEST_ASSERT_EQUAL_INT(2, SkillUnitEnergizedBonus(&sUnits[1]));

    bu = SelfHeal(1, ITEM_VULNERARY, 23, 30);
    TEST_ASSERT_EQUAL_HEX32(US_ENERGIZED, bu.unit.state);
    sUnits[1].state = bu.unit.state;
    TEST_ASSERT_EQUAL_INT(2, SkillUnitEnergizedBonus(&sUnits[1]));
    TEST_ASSERT_EQUAL_INT(2, BattleBonus(1, ITEM_SWORD_IRON, IA_WEAPON));

    sUnits[1].state |= US_CANTOING;
    TEST_ASSERT_EQUAL_INT(2, SkillUnitEnergizedBonus(&sUnits[1]));
    TEST_ASSERT_EQUAL_INT(2, BattleBonus(1, ITEM_SWORD_IRON, IA_WEAPON));
}

static void test_enemy_holder_and_expiry_while_rescued(void)
{
    struct BattleUnit bu;

    SetupUnit(0x82, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 13, 30, 0);
    bu = SelfHeal(0x82, ITEM_ELIXIR, 13, 30);
    TEST_ASSERT_EQUAL_HEX32(US_ENERGIZED, bu.unit.state);
    sUnits[0x82].state = bu.unit.state;
    TEST_ASSERT_EQUAL_INT(2, BattleBonus(0x82, ITEM_SWORD_IRON, IA_WEAPON));

    sUnits[0x82].state |= US_RESCUED | US_HIDDEN;
    SkillExpireEnergized(&sUnits[0x82]);
    TEST_ASSERT_EQUAL_HEX32(US_RESCUED | US_HIDDEN, sUnits[0x82].state);
    TEST_ASSERT_EQUAL_INT(0, BattleBonus(0x82, ITEM_SWORD_IRON, IA_WEAPON));
}

static void test_only_physical_resolved_weapons_get_the_bonus(void)
{
    struct BattleUnit bu = SelfHeal(1, ITEM_VULNERARY, 13, 23);

    sUnits[1].state = bu.unit.state;

    TEST_ASSERT_EQUAL_INT(2, BattleBonus(1, ITEM_SWORD_IRON, IA_WEAPON));
    TEST_ASSERT_EQUAL_INT(0, BattleBonus(1, ITEM_ANIMA_FIRE, IA_WEAPON | IA_MAGIC));
    TEST_ASSERT_EQUAL_INT(0, BattleBonus(1, ITEM_SWORD_LIGHTBRAND, IA_WEAPON | IA_MAGICDAMAGE));
    TEST_ASSERT_EQUAL_INT(2, BattleBonus(1, ITEM_SWORD_LIGHTBRAND, IA_WEAPON));
    TEST_ASSERT_EQUAL_INT(0, BattleBonus(1, 0, IA_NONE));
    sUnits[1].state |= US_IN_BALLISTA;
    TEST_ASSERT_EQUAL_INT(0, BattleBonus(1, ITEM_SWORD_IRON, IA_WEAPON));
    sUnits[1].state &= ~US_IN_BALLISTA;
}

static void test_previews_do_not_mutate_state(void)
{
    struct BattleUnit bu = SelfHeal(1, ITEM_VULNERARY, 13, 23);
    struct BattleUnit preview;
    u32 liveState;

    sUnits[1].state = bu.unit.state;
    liveState = sUnits[1].state;
    preview = MakeBattleUnit(1);
    preview.weapon = ITEM_SWORD_IRON;
    preview.weaponAttributes = IA_WEAPON;
    TEST_ASSERT_EQUAL_INT(2, SkillBattleUnitEnergizedBonus(&preview, FALSE));
    TEST_ASSERT_EQUAL_INT(2, SkillBattleUnitEnergizedBonus(&preview, FALSE));
    TEST_ASSERT_EQUAL_HEX32(liveState, sUnits[1].state);
    TEST_ASSERT_EQUAL_HEX32(liveState, preview.unit.state);
    TEST_ASSERT_EQUAL_INT(0, SkillUnitEnergizedBonus(NULL));
}

static void test_class_only_duplicate_and_disabled_grants(void)
{
    static const struct SkillGrant classGrant[] =
        { { SKILL_GRANT_CLASS, CLASS_PALADIN, SKILL_ENERGIZED } };
    static const struct SkillGrant bothGrants[] =
        { { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_ENERGIZED },
          { SKILL_GRANT_CLASS, CLASS_PALADIN, SKILL_ENERGIZED } };
    static const struct SkillDef badBonus[] =
        { { SKILL_ENERGIZED, SKILL_EFFECT_SELF_HEAL_POWER, 0 } };
    static const struct SkillDef dupDefs[] =
        { { SKILL_ENERGIZED, SKILL_EFFECT_SELF_HEAL_POWER, 2 },
          { SKILL_ENERGIZED, SKILL_EFFECT_SELF_HEAL_POWER, 3 } };

    TEST_ASSERT_EQUAL_INT(2, SkillEnergizedBonus(classGrant, 1, sSkillDefs, 1, CHARACTER_SETH, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillEnergizedBonus(classGrant, 1, sSkillDefs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, TRUE));
    TEST_ASSERT_EQUAL_INT(2, SkillEnergizedBonus(bothGrants, 2, sSkillDefs, 1, CHARACTER_SETH, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillEnergizedBonus(bothGrants, 2, sSkillDefs, 1, CHARACTER_SETH, CLASS_PALADIN, FALSE));
    TEST_ASSERT_EQUAL_INT(0, SkillEnergizedBonus(NULL, 0, sSkillDefs, 1, CHARACTER_SETH, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillEnergizedBonus(sSkillGrants, 1, badBonus, 1, CHARACTER_SETH, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillEnergizedBonus(sSkillGrants, 1, dupDefs, 2, CHARACTER_SETH, CLASS_PALADIN, TRUE));
}

static void test_non_weapon_attributes_are_ineligible(void)
{
    sUnits[1].state = US_ENERGIZED;
    TEST_ASSERT_EQUAL_INT(0, BattleBonus(1, ITEM_STAFF_HEAL, IA_STAFF));
    TEST_ASSERT_EQUAL_INT(0, BattleBonus(1, ITEM_VULNERARY, IA_NONE));
}

static void test_self_heal_rejects_invalid_hp(void)
{
    struct BattleUnit bu = SelfHeal(1, ITEM_VULNERARY, 0, 10);

    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);
    bu = SelfHeal(1, ITEM_ELIXIR, 15, 31);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);
}

static void test_self_heal_rejects_stale_identity_and_invalid_deployment(void)
{
    struct BattleUnit bu;

    sUnits[1].curHP = 23;
    bu = MakeBattleUnit(1);
    bu.hpInitial = 13;
    bu.weapon = ITEM_VULNERARY;
    sUnits[1].pCharacterData = sUnits[2].pCharacterData;
    SkillOnBattleUnitSelfHeal(&bu);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);
    sUnits[1].pCharacterData = bu.unit.pCharacterData;
    sUnits[1].pClassData = sUnits[2].pClassData;
    SkillOnBattleUnitSelfHeal(&bu);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);
    sUnits[1].pClassData = bu.unit.pClassData;
    sUnits[1].state = US_RESCUED;
    SkillOnBattleUnitSelfHeal(&bu);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);
    sUnits[1].state = US_DEAD;
    SkillOnBattleUnitSelfHeal(&bu);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);
    sUnits[1].state = 0;
    sUnits[1].xPos = -1;
    SkillOnBattleUnitSelfHeal(&bu);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);
}

static void test_selected_hidden_holder_still_activates(void)
{
    struct BattleUnit bu;

    sUnits[1].state = US_HIDDEN | US_WAIT_DEFENSE;
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 1;
    bu = SelfHeal(1, ITEM_ELIXIR, 29, 30);
    TEST_ASSERT_EQUAL_HEX32(US_HIDDEN | US_WAIT_DEFENSE | US_ENERGIZED, bu.unit.state);
    SkillExpireEnergized(&bu.unit);
    TEST_ASSERT_EQUAL_HEX32(US_HIDDEN | US_WAIT_DEFENSE, bu.unit.state);
}

static void test_ui_uses_melee_attack_for_dual_mode_swords_only(void)
{
    struct BattleUnit bu = SelfHeal(1, ITEM_ELIXIR, 13, 30);

    bu.weaponAttributes = IA_WEAPON | IA_MAGICDAMAGE;
    bu.weapon = ITEM_SWORD_LIGHTBRAND | 0x1900;
    TEST_ASSERT_EQUAL_INT(2, SkillBattleUnitEnergizedBonus(&bu, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillBattleUnitEnergizedBonus(&bu, FALSE));
    bu.weapon = ITEM_SWORD_WINDSWORD;
    TEST_ASSERT_EQUAL_INT(2, SkillBattleUnitEnergizedBonus(&bu, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillBattleUnitEnergizedBonus(&bu, FALSE));
    bu.weapon = ITEM_SWORD_RUNESWORD;
    TEST_ASSERT_EQUAL_INT(0, SkillBattleUnitEnergizedBonus(&bu, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillBattleUnitEnergizedBonus(&bu, FALSE));
    bu.weapon = ITEM_SWORD_WINDSWORD;
    bu.weaponAttributes = IA_WEAPON;
    TEST_ASSERT_EQUAL_INT(2, SkillBattleUnitEnergizedBonus(&bu, FALSE));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_ui_uses_melee_attack_for_dual_mode_swords_only);
    RUN_TEST(test_non_weapon_attributes_are_ineligible);
    RUN_TEST(test_self_heal_rejects_invalid_hp);
    RUN_TEST(test_self_heal_rejects_stale_identity_and_invalid_deployment);
    RUN_TEST(test_selected_hidden_holder_still_activates);
    RUN_TEST(test_catalog_defines_only_seths_power_bonus);
    RUN_TEST(test_self_heal_sets_only_the_flag_on_the_copy);
    RUN_TEST(test_all_qualifying_items_including_capped_and_last_charge);
    RUN_TEST(test_rejected_heals_set_nothing_and_keep_an_existing_bonus);
    RUN_TEST(test_invalid_identity_and_non_map_contexts_reject);
    RUN_TEST(test_repeated_use_and_canto_keep_a_single_bonus);
    RUN_TEST(test_enemy_holder_and_expiry_while_rescued);
    RUN_TEST(test_only_physical_resolved_weapons_get_the_bonus);
    RUN_TEST(test_previews_do_not_mutate_state);
    RUN_TEST(test_class_only_duplicate_and_disabled_grants);
    return UNITY_END();
}
