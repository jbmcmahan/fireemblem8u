#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

#if defined(GET_BEHIND_ME_TEST_HACK)
enum { amount = 3, mixed = 0 };
#elif defined(MIXED_FULL_TEST_HACK)
enum { amount = 5, mixed = 1 };
#else
enum { amount = 0, mixed = 0 };
#endif

#define EXPECT(x) TEST_ASSERT_TRUE_MESSAGE((x), name)

enum {
    NEAR, TWO, DIAGONAL, FAR, ACTOR_NEAR_ONLY, EDGE, MAGIC_ATTACK, SELECTED, SIMULATED, UNARMED, STAFF,
    NONHOLDER, CHAR_ONLY, CLASS_ONLY, DUAL_GRANT, SECOND_HOLDER, ACTED, WAIT_ENERGY, ENEMY, GREEN, RED, FOG,
    TRAP, HIDDEN, DEAD, UNDEPLOYED, RESCUED, ZERO, NO_CLASS, STALE, MISSING_MAP, MISSING_ROW,
    ALLIED, SELF, NULL_A, NULL_T, NO_HP, INVALID_TARGET, NO_TARGET_CLASS, LINK, PREPARATIONS,
    ATTACKED_HOLDER, NO_COUNTER, SAME_SLOT, BAD_HOLDER_ID, BALLISTA_HOLDER,
    BAD_DEPLOYMENT, OFF_MAP_HOLDER, BATTLE_ENERGIZED, END
};

#define trial(mode) RunScenario((mode), #mode)

static void RunScenario(int mode, const char * name)
{
    struct BattleUnit a = {0}, t = {0}, holder = {0}, savedA, savedT, savedH;
    struct Unit expected[ADAPTER_MAX_ID];
    int red = mode == RED || mode == FOG || mode == TRAP || mode == BAD_DEPLOYMENT;
    int victim = red ? 0x81 : mode == GREEN ? 0x41 : 1;
    int source = mode == ENEMY ? 0x82 : mode == BAD_DEPLOYMENT ? 0x80 : red ? 0xB2 : victim + 1;
    int foe = red ? 1 : mode == ALLIED ? 0x41 : 0x81;
    int x = mode == EDGE ? 0 : 4, y = x;
    int px = x, py = y + 1, ax = x + 1, ay = y;
    int who = CHARACTER_EIRIKA, job = CLASS_EIRIKA_LORD, want = amount;
    u32 flags = 0;
    int attackedHolder = mode == ATTACKED_HOLDER;
    int i;

    ResetWorld();
    switch (mode)
    {
    case TWO: py++; break;
    case DIAGONAL: px++; break;
    case FAR: py += 2; want = 0; break;
    case ACTOR_NEAR_ONLY: px += 3; py = y; want = 0; break;
    case NONHOLDER: case SELF: who = CHARACTER_FRANZ; job = CLASS_CAVALIER; want = 0; break;
    case CHAR_ONLY: job = CLASS_CAVALIER; break;
    case CLASS_ONLY: who = CHARACTER_SETH; job = CLASS_PALADIN; want = mixed ? 5 : 0; break;
    case DUAL_GRANT: job = CLASS_PALADIN; break;
    case SECOND_HOLDER: SetupUnit(3, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 2, 4, 12, 16, 0); break;
    case ACTED: flags = US_UNSELECTABLE; break;
    case WAIT_ENERGY: flags = US_WAIT_DEFENSE | US_ENERGIZED; break;
    case BALLISTA_HOLDER: flags = US_IN_BALLISTA; want = 0; break;
    case BAD_DEPLOYMENT: case OFF_MAP_HOLDER: want = 0; break;
    case FOG: flags = US_BIT9; break;
    case TRAP: flags = US_BIT9; want = 0; break;
    case HIDDEN: flags = US_HIDDEN; want = 0; break;
    case DEAD: flags = US_DEAD; want = 0; break;
    case RESCUED: flags = US_RESCUED; want = 0; break;
    case UNDEPLOYED: flags = US_NOT_DEPLOYED; want = 0; break;
    case LINK: gBmSt.gameStateBits = BM_FLAG_LINKARENA; want = 0; break;
    case PREPARATIONS: gBmSt.gameStateBits = BM_FLAG_PREPSCREEN; want = 0; break;
    case ZERO: case NO_CLASS: case STALE: case MISSING_MAP: case MISSING_ROW:
    case SIMULATED: case UNARMED: case STAFF: case ENEMY: case ALLIED:
    case NULL_A: case NULL_T: case NO_HP: case INVALID_TARGET: case NO_TARGET_CLASS:
    case SAME_SLOT: case BAD_HOLDER_ID:
        want = 0;
        break;
    default:
        break;
    }
    SetupUnit(victim, (mode == SELF || attackedHolder) ? CHARACTER_EIRIKA : CHARACTER_FRANZ, CLASS_CAVALIER,
              x, y, 10, 20, mode == INVALID_TARGET ? US_DEAD : 0);
    SetupUnit(foe, CHARACTER_ONEILL, CLASS_BRIGAND, ax, ay,
              mode == NO_HP ? 0 : 15, 20, mode == SELECTED ? US_HIDDEN : 0);
    SetupUnit(source, who, job, px, py, mode == ZERO ? 0 : 11, 16, flags);
    if (mode == OFF_MAP_HOLDER)
        sUnits[source].yPos = MAP_H;
    if (mode == BAD_HOLDER_ID)
        sUnits[source].index = 0;
    gPlaySt.faction = foe & 0xc0;
    gActiveUnit = &sUnits[foe];
    gActiveUnitId = foe;
    if (mode == SELECTED)
        sMapRows[ay][ax] = 0;
    if (mode == FOG || mode == TRAP)
    {
        gPlaySt.chapterVisionRange = 3;
        sMapRows[py][px] = 0;
        sHiddenRows[py][px] = mode == FOG ? HIDDEN_BIT_UNIT : HIDDEN_BIT_TRAP;
    }
    if (mode == NO_CLASS)
        sUnits[source].pClassData = NULL;
    if (mode == NO_TARGET_CLASS)
        sUnits[victim].pClassData = NULL;
    if (mode == MISSING_MAP)
        gBmMapUnit = NULL;
    if (mode == MISSING_ROW)
        sMapPtrs[py] = NULL;
    if (mode == STALE)
        sMapRows[py][px] = 0xff;
    a.unit = sUnits[foe];
    t.unit = sUnits[victim];
    if (mode == BATTLE_ENERGIZED)
    {
        a.unit.state |= US_ENERGIZED;
        t.unit.state |= US_ENERGIZED;
    }
    if (mode == SAME_SLOT)
        t.unit = a.unit;
    a.hpInitial = a.unit.curHP;
    t.hpInitial = t.unit.curHP;
    a.weapon = ITEM_SWORD_IRON | 0x0100;
    a.weaponAttributes = IA_WEAPON;
    a.canCounter = 1;
    if (mode != NO_COUNTER)
    {
        t.weapon = ITEM_SWORD_IRON;
        t.weaponAttributes = IA_WEAPON;
        t.canCounter = 1;
    }
    if (mode == UNARMED)
        a.weapon = 0;
    if (mode == STAFF)
    {
        a.weapon = ITEM_STAFF_HEAL;
        a.weaponAttributes = IA_STAFF;
    }
    if (mode == MAGIC_ATTACK)
    {
        a.weapon = ITEM_ANIMA_FIRE;
        a.weaponAttributes = IA_WEAPON | IA_MAGIC;
    }
    memcpy(&savedA, &a, sizeof a);
    memcpy(&savedT, &t, sizeof t);
    memcpy(expected, sUnits, sizeof expected);
    if (want)
    {
        expected[source].state |= US_GET_BEHIND_ME;
        if (mode == SECOND_HOLDER)
            expected[3].state |= US_GET_BEHIND_ME;
    }
    EXPECT(US_GET_BEHIND_ME == (1u << 30));
    for (i = 0; i < 2; i++)
    {
        SkillOnAllyAttacked(mode == NULL_A ? NULL : &a, mode == NULL_T ? NULL : &t, mode != SIMULATED);
        EXPECT(!memcmp(&savedA, &a, sizeof a) && !memcmp(&savedT, &t, sizeof t));
        EXPECT(!memcmp(sUnits, expected, sizeof expected));
    }
    EXPECT(SkillUnitGetBehindMeBonus(&sUnits[source]) == want);
    if (want)
    {
        holder.unit = sUnits[source];
        holder.weapon = ITEM_SWORD_IRON | 0x0100;
        holder.weaponAttributes = IA_WEAPON;
        holder.hpInitial = holder.unit.curHP;
        memcpy(&savedH, &holder, sizeof holder);
        EXPECT(SkillBattleUnitGetBehindMeBonus(&holder, FALSE) == want);
        EXPECT(SkillBattleUnitGetBehindMeBonus(&holder, TRUE) == want);
        EXPECT(!memcmp(&savedH, &holder, sizeof holder));
        holder.weapon = ITEM_ANIMA_FIRE;
        holder.weaponAttributes = IA_WEAPON | IA_MAGIC;
        EXPECT(!SkillBattleUnitGetBehindMeBonus(&holder, FALSE));
        holder.weapon = ITEM_SWORD_LIGHTBRAND | 0x0300;
        holder.weaponAttributes = IA_WEAPON | IA_MAGICDAMAGE;
        EXPECT(!SkillBattleUnitGetBehindMeBonus(&holder, FALSE));
        EXPECT(SkillBattleUnitGetBehindMeBonus(&holder, TRUE) == want);
        holder.weapon = ITEM_SWORD_RUNESWORD;
        EXPECT(!SkillBattleUnitGetBehindMeBonus(&holder, TRUE));
        holder.weapon = ITEM_MONSTER_STONE;
        holder.weaponAttributes = IA_WEAPON;
        EXPECT(!SkillBattleUnitGetBehindMeBonus(&holder, FALSE));
        EXPECT(!SkillBattleUnitGetBehindMeBonus(&holder, TRUE));
        holder.weapon = ITEM_SWORD_LIGHTBRAND;
        EXPECT(SkillBattleUnitGetBehindMeBonus(&holder, FALSE) == want);
        holder.weapon = ITEM_SWORD_WINDSWORD;
        EXPECT(SkillBattleUnitGetBehindMeBonus(&holder, FALSE) == want);
        holder.unit.state |= US_IN_BALLISTA;
        EXPECT(!SkillBattleUnitGetBehindMeBonus(&holder, FALSE));
        holder.unit.state &= ~US_IN_BALLISTA;
        holder.weapon = 0;
        holder.weaponAttributes = IA_WEAPON;
        EXPECT(!SkillBattleUnitGetBehindMeBonus(&holder, FALSE));
        EXPECT(!memcmp(sUnits, expected, sizeof expected));
        sUnits[source].state |= US_RESCUED;
        SkillExpireGetBehindMe(&sUnits[source]);
        EXPECT(sUnits[source].state == (flags | US_RESCUED));
    }
}

static void Attack(int actor, int target)
{
    struct BattleUnit a = {0}, t = {0};

    a.unit = sUnits[actor];
    a.hpInitial = a.unit.curHP;
    a.weapon = ITEM_SWORD_IRON;
    a.weaponAttributes = IA_WEAPON;
    a.canCounter = TRUE;
    t.unit = sUnits[target];
    t.hpInitial = t.unit.curHP;
    gPlaySt.faction = UNIT_FACTION(&a.unit);
    SkillOnAllyAttacked(&a, &t, TRUE);
}

static void test_active_red_attacker_can_move_out_of_fog(void)
{
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 7, 5, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 5, 16, 16, 0);
    SetupUnit(0x82, CHARACTER_ONEILL, CLASS_BRIGAND, 8, 5, 15, 20, US_HIDDEN | US_BIT9);
    gPlaySt.chapterVisionRange = 1;
    sMapRows[5][8] = 0;
    Attack(0x82, 1);
    TEST_ASSERT_EQUAL_UINT32(0, sUnits[2].state);

    gActiveUnit = &sUnits[0x82];
    gActiveUnitId = 0x82;
    sMapRows[5][8] = 0xFF;
    Attack(0x82, 1);
    TEST_ASSERT_EQUAL_UINT32(0, sUnits[2].state);

    sMapRows[5][8] = 0;
    Attack(0x82, 1);
    TEST_ASSERT_EQUAL_HEX32(US_GET_BEHIND_ME, sUnits[2].state);
    TEST_ASSERT_EQUAL_INT(3, SkillUnitGetBehindMeBonus(&sUnits[2]));
}

static void test_green_attack_requires_a_valid_fogged_defender(void)
{
    SetupUnit(0x41, CHARACTER_FRANZ, CLASS_CAVALIER, 8, 5, 15, 20, 0);
    SetupUnit(0x82, CHARACTER_ONEILL, CLASS_BRIGAND, 8, 6, 1, 20, US_BIT9);
    SetupUnit(0x83, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 9, 6, 16, 16, US_BIT9);
    gPlaySt.chapterVisionRange = 1;
    sMapRows[6][8] = 0;
    sMapRows[6][9] = 0;
    sHiddenRows[6][9] = HIDDEN_BIT_UNIT;
    sHiddenRows[6][8] = HIDDEN_BIT_TRAP;
    Attack(0x41, 0x82);
    TEST_ASSERT_EQUAL_HEX32(US_BIT9, sUnits[0x83].state);

    sHiddenRows[6][8] = HIDDEN_BIT_UNIT;
    Attack(0x41, 0x82);
    TEST_ASSERT_EQUAL_HEX32(US_BIT9 | US_GET_BEHIND_ME, sUnits[0x83].state);
    TEST_ASSERT_EQUAL_INT(3, SkillUnitGetBehindMeBonus(&sUnits[0x83]));
}

static void test_ballista_defender_counts_but_ballista_attacks_do_not(void)
{
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 7, 5, 13, 30, US_IN_BALLISTA);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 5, 16, 16, 0);
    SetupUnit(0x82, CHARACTER_ONEILL, CLASS_BRIGAND, 8, 5, 15, 20, US_IN_BALLISTA);
    Attack(0x82, 1);
    TEST_ASSERT_EQUAL_UINT32(0, sUnits[2].state);

    sUnits[0x82].state = 0;
    Attack(0x82, 1);
    TEST_ASSERT_EQUAL_HEX32(US_GET_BEHIND_ME, sUnits[2].state);
    TEST_ASSERT_EQUAL_HEX32(US_IN_BALLISTA, sUnits[1].state);
}

static void test_catalog_and_inactive_default(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 4, 16, 16, 0);

    TEST_ASSERT_EQUAL_INT(20, SKILL_GET_BEHIND_ME);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_GET_BEHIND_ME, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_ALLY_ATTACKED_POWER, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(3, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_GET_BEHIND_ME, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(0, SkillUnitGetBehindMeBonus(&sUnits[1]));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairEffectsAndAura(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT,
        sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT,
        sSkillPairGuardEffects, SKILL_CATALOG_PAIR_GUARD_COUNT,
        sSkillPairAttackEffects, SKILL_CATALOG_PAIR_ATTACK_COUNT,
        sSkillAuraEffects, SKILL_CATALOG_AURA_COUNT));
}

static void test_no_counter_attacked_holder_and_invalid_slots(void)
{
    trial(NO_COUNTER);
    trial(ATTACKED_HOLDER);
    trial(SAME_SLOT);
    trial(BAD_HOLDER_ID);
}

static void test_distances_edges_and_weapon_kinds(void)
{
    trial(NEAR);
    trial(TWO);
    trial(DIAGONAL);
    trial(FAR);
    trial(ACTOR_NEAR_ONLY);
    trial(EDGE);
    trial(MAGIC_ATTACK);
    trial(UNARMED);
    trial(STAFF);
}

static void test_grants_and_multiple_holders(void)
{
    trial(NONHOLDER);
    trial(CHAR_ONLY);
    trial(CLASS_ONLY);
    trial(DUAL_GRANT);
    trial(SECOND_HOLDER);
}

static void test_factions_and_fog(void)
{
    trial(ENEMY);
    trial(GREEN);
    trial(RED);
    trial(FOG);
    trial(TRAP);
    trial(HIDDEN);
    trial(ALLIED);
}

static void test_occupied_dead_and_undeployed_holders(void)
{
    trial(ACTED);
    trial(WAIT_ENERGY);
    trial(DEAD);
    trial(UNDEPLOYED);
    trial(RESCUED);
    trial(BALLISTA_HOLDER);
    trial(BAD_DEPLOYMENT);
    trial(OFF_MAP_HOLDER);
    trial(ZERO);
    trial(STALE);
}

static void test_invalid_combatants_and_maps(void)
{
    trial(NO_CLASS);
    trial(MISSING_MAP);
    trial(MISSING_ROW);
    trial(SELF);
    trial(NULL_A);
    trial(NULL_T);
    trial(NO_HP);
    trial(INVALID_TARGET);
    trial(NO_TARGET_CLASS);
    trial(BATTLE_ENERGIZED);
}

static void test_simulation_arenas_and_preparations(void)
{
    trial(SELECTED);
    trial(SIMULATED);
    trial(LINK);
    trial(PREPARATIONS);
}

void setUp(void)
{
    ResetWorld();
}

void tearDown(void)
{
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_catalog_and_inactive_default);
    RUN_TEST(test_no_counter_attacked_holder_and_invalid_slots);
    RUN_TEST(test_distances_edges_and_weapon_kinds);
    RUN_TEST(test_grants_and_multiple_holders);
    RUN_TEST(test_factions_and_fog);
    RUN_TEST(test_active_red_attacker_can_move_out_of_fog);
    RUN_TEST(test_green_attack_requires_a_valid_fogged_defender);
    RUN_TEST(test_ballista_defender_counts_but_ballista_attacks_do_not);
    RUN_TEST(test_occupied_dead_and_undeployed_holders);
    RUN_TEST(test_invalid_combatants_and_maps);
    RUN_TEST(test_simulation_arenas_and_preparations);
    return UNITY_END();
}
