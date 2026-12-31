#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

void setUp(void) {}
void tearDown(void) {}

static struct BattleUnit actor;
static struct BattleUnit target;
static struct BattleHit hit;
static int sRollCalls;
static int sRollThreshold;
static int sRollValue;

static s8 RollSpy(int chance)
{
    sRollCalls++;
    sRollThreshold = chance;
    return sRollValue < chance;
}

static void Prepare(int luck)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 4, 24, 30, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 9, 22, 0);
    sUnits[1].lck = luck;
    sUnits[130].lck = 9;
    gPlaySt.faction = FACTION_BLUE;
    gPlaySt.partyGoldAmount = 1234;

    memset(&actor, 0, sizeof(actor));
    memset(&target, 0, sizeof(target));
    memset(&hit, 0, sizeof(hit));
    actor.unit = sUnits[1];
    actor.hpInitial = 24;
    actor.weapon = actor.weaponBefore = 0x100 | ITEM_SWORD_IRON;
    actor.weaponAttributes = IA_WEAPON;
    actor.canCounter = 1;
    target.unit = sUnits[130];
    target.hpInitial = 9;
    target.unit.curHP = 0;
    target.weapon = target.weaponBefore = 0x100 | ITEM_AXE_IRON;
    target.weaponAttributes = IA_WEAPON;
    target.canCounter = 1;
    hit.info = BATTLE_HIT_INFO_FINISHES | BATTLE_HIT_INFO_KILLS_TARGET;
    hit.hpChange = 9;
    sRollCalls = 0;
    sRollThreshold = -1;
    sRollValue = 0;
}

static void CheckPointers(const char *name, const struct BattleUnit *a,
    const struct BattleUnit *b, const struct BattleHit *h, s8 (*roll)(int),
    int expected, int expectedCalls)
{
    struct Unit roster[ADAPTER_MAX_ID];
    struct BattleUnit oldA;
    struct BattleUnit oldB;
    struct BattleHit oldHit;
    struct PlaySt oldPlay;
    int result;

    memcpy(roster, sUnits, sizeof(roster));
    if (a != NULL)
        memcpy(&oldA, a, sizeof(oldA));
    if (b != NULL)
        memcpy(&oldB, b, sizeof(oldB));
    if (h != NULL)
        memcpy(&oldHit, h, sizeof(oldHit));
    memcpy(&oldPlay, &gPlaySt, sizeof(oldPlay));
    sRollCalls = 0;
    sRollThreshold = -1;
    result = SkillMakeAKillingReward(a, b, h, roll);

    TEST_ASSERT_EQUAL_INT_MESSAGE(expected, result, name);
    TEST_ASSERT_EQUAL_INT_MESSAGE(expectedCalls, sRollCalls, name);
    if (expectedCalls)
        TEST_ASSERT_EQUAL_INT_MESSAGE(((h->info & BATTLE_HIT_INFO_RETALIATION) ? b : a)->unit.lck,
            sRollThreshold, name);
    TEST_ASSERT_TRUE_MESSAGE(memcmp(roster, sUnits, sizeof(roster)) == 0, name);
    TEST_ASSERT_TRUE_MESSAGE(a == NULL || memcmp(&oldA, a, sizeof(oldA)) == 0, name);
    TEST_ASSERT_TRUE_MESSAGE(b == NULL || memcmp(&oldB, b, sizeof(oldB)) == 0, name);
    TEST_ASSERT_TRUE_MESSAGE(h == NULL || memcmp(&oldHit, h, sizeof(oldHit)) == 0, name);
    TEST_ASSERT_TRUE_MESSAGE(memcmp(&oldPlay, &gPlaySt, sizeof(oldPlay)) == 0, name);
}

static void ExpectDirection(const char *name, int retaliation, int expected, int expectedCalls)
{
    hit.info &= ~(BATTLE_HIT_INFO_RETALIATION | BATTLE_HIT_INFO_KILLS_TARGET);
    hit.info |= retaliation ? BATTLE_HIT_INFO_RETALIATION : BATTLE_HIT_INFO_KILLS_TARGET;
    gPlaySt.faction = retaliation ? FACTION_RED : FACTION_BLUE;
    CheckPointers(name, retaliation ? &target : &actor, retaliation ? &actor : &target,
        &hit, RollSpy, expected, expectedCalls);
}

static void ExpectBoth(const char *name, int expected, int expectedCalls)
{
    ExpectDirection(name, 0, expected, expectedCalls);
    ExpectDirection(name, 1, expected, expectedCalls);
}

static void ExpectCurrent(const char *name, int expected, int expectedCalls)
{
    CheckPointers(name, &actor, &target, &hit, RollSpy, expected, expectedCalls);
}

static void test_catalog_and_luck_boundaries(void)
{
    int luck;

    TEST_ASSERT_EQUAL_INT(22, SKILL_MAKE_A_KILLING);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(5, SkillMakeAKillingBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        CHARACTER_FRANZ, CLASS_CAVALIER));

    for (luck = 0; luck <= 100; luck++)
    {
        Prepare(luck);
        sRollValue = luck;
        ExpectBoth("Luck equality and guaranteed boundary",
            luck >= 100 ? 500 : 0, luck > 0 && luck < 100 ? 1 : 0);
    }

    Prepare(1);
    sRollValue = 0;
    ExpectBoth("one below Luck one", 500, 1);
    Prepare(99);
    sRollValue = 98;
    ExpectBoth("one below Luck 99", 500, 1);
    Prepare(100);
    sRollValue = 99;
    ExpectBoth("Luck 100 consumes no RN", 500, 0);
    Prepare(127);
    ExpectBoth("Luck above 100 consumes no RN", 500, 0);
    Prepare(-1);
    ExpectBoth("negative Luck consumes no RN", 0, 0);
}

static void test_directions_followups_brave_and_last_charge(void)
{
    Prepare(21);
    ExpectBoth("ordinary initiator and counter kills", 500, 1);

    Prepare(21);
    hit.attributes = BATTLE_HIT_ATTR_FOLLOWUP;
    hit.info = BATTLE_HIT_INFO_FINISHES | BATTLE_HIT_INFO_RETALIATION;
    ExpectDirection("defender follow-up uses only retaliation info", 1, 500, 1);
    TEST_ASSERT_EQUAL_INT(0, hit.attributes & BATTLE_HIT_ATTR_RETALIATE);
    TEST_ASSERT_EQUAL_INT(0, hit.info & BATTLE_HIT_INFO_KILLS_TARGET);

    Prepare(21);
    hit.attributes = BATTLE_HIT_ATTR_BRAVE | BATTLE_HIT_ATTR_CRIT;
    ExpectBoth("Brave critical final strike", 500, 1);

    Prepare(21);
    actor.weapon = 0;
    actor.weaponBroke = 1;
    ExpectBoth("last weapon charge", 500, 1);

    Prepare(21);
    hit.attributes = BATTLE_HIT_ATTR_HPSTEAL;
    ExpectBoth("drain final strike", 500, 1);
}

static void test_rejects_survival_misses_recoil_and_stone(void)
{
    Prepare(21);
    target.unit.curHP = 1;
    ExpectCurrent("surviving foe", 0, 0);
    Prepare(21);
    hit.info = 0;
    ExpectCurrent("unfinished hit", 0, 0);
    Prepare(21);
    hit.info |= BATTLE_HIT_INFO_END;
    ExpectCurrent("sentinel hit", 0, 0);
    Prepare(21);
    hit.hpChange = 0;
    ExpectCurrent("zero damage", 0, 0);
    Prepare(21);
    hit.hpChange = -1;
    ExpectCurrent("negative damage", 0, 0);
    Prepare(21);
    hit.attributes = BATTLE_HIT_ATTR_MISS;
    ExpectCurrent("miss", 0, 0);
    Prepare(21);
    hit.attributes = BATTLE_HIT_ATTR_DEVIL;
    ExpectCurrent("Devil recoil", 0, 0);
    Prepare(21);
    hit.attributes = BATTLE_HIT_ATTR_PETRIFY;
    target.unit.curHP = 1;
    ExpectCurrent("nonlethal Stone", 0, 0);
    Prepare(21);
    actor.unit.curHP = 0;
    hit.attributes = BATTLE_HIT_ATTR_DEVIL;
    ExpectCurrent("Devil self-KO", 0, 0);
    Prepare(21);
    target.hpInitial = 0;
    ExpectCurrent("pre-dead victim", 0, 0);
    Prepare(21);
    actor.hpInitial = 0;
    ExpectCurrent("pre-dead holder", 0, 0);
}

static void test_rejects_invalid_factions_gates_and_weapons(void)
{
    Prepare(21);
    actor.unit.pCharacterData = NULL;
    ExpectCurrent("missing character", 0, 0);
    Prepare(21);
    target.unit.pClassData = NULL;
    ExpectCurrent("missing class", 0, 0);
    Prepare(21);
    actor.unit.state = US_RESCUED;
    ExpectCurrent("rescued holder", 0, 0);
    Prepare(21);
    actor.unit.state = US_NOT_DEPLOYED;
    ExpectCurrent("undeployed holder", 0, 0);
    Prepare(21);
    target.unit.index = actor.unit.index;
    ExpectCurrent("same deployment slot", 0, 0);
    Prepare(21);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    ExpectCurrent("Link Arena", 0, 0);
    Prepare(21);
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    ExpectCurrent("preparations", 0, 0);
    Prepare(21);
    actor.unit.state = US_IN_BALLISTA;
    ExpectCurrent("ballista holder", 0, 0);
    Prepare(21);
    actor.weaponAttributes = IA_STAFF;
    ExpectCurrent("staff strike", 0, 0);
    Prepare(21);
    actor.weaponAttributes = IA_NONE;
    ExpectCurrent("item strike", 0, 0);

    Prepare(21);
    SetupUnit(65, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 9, 22, 0);
    target.unit = sUnits[65];
    target.unit.curHP = 0;
    ExpectCurrent("green victim", 0, 0);
    Prepare(21);
    SetupUnit(65, CHARACTER_SETH, CLASS_PALADIN, 5, 4, 24, 30, 0);
    actor.unit = sUnits[65];
    actor.unit.lck = 21;
    ExpectCurrent("green holder", 0, 0);
    Prepare(21);
    SetupUnit(131, CHARACTER_SETH, CLASS_PALADIN, 5, 4, 24, 30, 0);
    actor.unit = sUnits[131];
    actor.unit.lck = 21;
    ExpectCurrent("red holder", 0, 0);
    Prepare(21);
    SetupUnit(2, CHARACTER_FRANZ, CLASS_CAVALIER, 5, 5, 9, 22, 0);
    target.unit = sUnits[2];
    target.unit.curHP = 0;
    ExpectCurrent("friendly victim", 0, 0);
}

static void test_selected_fogged_and_stale_snapshot_rules(void)
{
    Prepare(21);
    actor.unit.state = US_HIDDEN;
    ExpectBoth("selected hidden holder remains eligible", 500, 1);
    Prepare(21);
    target.unit.state = US_BIT9;
    ExpectBoth("fogged foe remains eligible", 500, 1);

    Prepare(21);
    sUnits[1].curHP = 0;
    ExpectCurrent("pre-dead live holder", 0, 0);
    Prepare(21);
    sUnits[1].pClassData = NULL;
    ExpectCurrent("stale live class", 0, 0);
    Prepare(21);
    sUnits[130].xPos = 6;
    ExpectCurrent("stale live position", 0, 0);
    Prepare(21);
    gBmMapUnit = NULL;
    ExpectCurrent("missing unit map", 0, 0);
    Prepare(21);
    actor.unit.xPos = -1;
    ExpectCurrent("off-map holder", 0, 0);
}

static void test_null_inputs_and_no_gold_writes(void)
{
    Prepare(21);
    CheckPointers("null actor", NULL, &target, &hit, RollSpy, 0, 0);
    CheckPointers("null target", &actor, NULL, &hit, RollSpy, 0, 0);
    CheckPointers("null hit", &actor, &target, NULL, RollSpy, 0, 0);
    CheckPointers("null roll", &actor, &target, &hit, NULL, 0, 0);
    ExpectBoth("reward is only a delta", 500, 1);
    TEST_ASSERT_EQUAL_INT(1234, gPlaySt.partyGoldAmount);
}

static void test_normal_kill_of_a_ballista_rider(void)
{
    Prepare(21);
    sUnits[130].state |= US_IN_BALLISTA;
    target.unit.state |= US_IN_BALLISTA;
    target.weaponBefore = ITEM_BALLISTA_REGULAR;
    target.weapon = 0;
    target.canCounter = 0;
    ExpectDirection("ordinary strike against a mounted target", 0, 500, 1);
    ExpectDirection("ballista initiator", 1, 0, 0);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_catalog_and_luck_boundaries);
    RUN_TEST(test_directions_followups_brave_and_last_charge);
    RUN_TEST(test_rejects_survival_misses_recoil_and_stone);
    RUN_TEST(test_rejects_invalid_factions_gates_and_weapons);
    RUN_TEST(test_selected_fogged_and_stale_snapshot_rules);
    RUN_TEST(test_null_inputs_and_no_gold_writes);
    RUN_TEST(test_normal_kill_of_a_ballista_rider);
    return UNITY_END();
}
