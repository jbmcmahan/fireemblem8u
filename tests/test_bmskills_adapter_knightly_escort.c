#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

void setUp(void) {}
void tearDown(void) {}

#if defined(KNIGHTLY_ESCORT_TEST_HACK)
enum { amount = 5, mixed = 0 };
#elif defined(MIXED_FULL_TEST_HACK)
enum { amount = 7, mixed = 1 };
#else
enum { amount = 0, mixed = 0 };
#endif

static struct BattleUnit a;
static struct BattleUnit b;

/* female: 1 = character flag, 2 = class flag, 0 = male. */
static void Spawn(int id, int x, int y, int holder, int female)
{
    SetupUnit(id, holder ? CHARACTER_EIRIKA : CHARACTER_FRANZ,
        holder ? CLASS_EIRIKA_LORD : CLASS_CAVALIER, x, y, 12, 18, 0);
    if (female == 1)
        sCharacterData[id].attributes = CA_FEMALE;
    if (female == 2)
        sClassData[id].attributes = CA_FEMALE;
}

static void CopyBattleUnit(struct BattleUnit * bu, int id)
{
    memset(bu, 0, sizeof(*bu));
    bu->unit = sUnits[id];
    bu->hpInitial = bu->unit.curHP;
    bu->weapon = ITEM_SWORD_IRON;
    bu->weaponAttributes = IA_WEAPON;
    bu->canCounter = 1;
    bu->battleHitRate = 128;
    bu->battleAvoidRate = 23;
    bu->battleAttack = 13;
    bu->battleDefense = 7;
    bu->battleCritRate = 6;
}

/* side is a faction base (0 blue, 64 green, 128 red). recipient selects
 * whether the actor copy is the woman at (2,5) instead of the holder. */
static void Begin(int side, int recipient)
{
    int foe = side == 128 ? 1 : 129;

    ResetWorld();
    Spawn(side + 1, 4, 5, 1, 1);
    Spawn(side + 2, 2, 5, 0, 1);
    Spawn(side + 3, 6, 5, 0, 2);
    Spawn(foe, recipient ? 2 : 4, 4, 0, 0);
    CopyBattleUnit(&a, side + (recipient ? 2 : 1));
    CopyBattleUnit(&b, foe);
}

static void Expect(const char * name, int left, int right)
{
    struct Unit before[ADAPTER_MAX_ID];
    struct BattleUnit ea, eb, aa, bb;
    int swap;

    memcpy(before, sUnits, sizeof(before));
    memcpy(&ea, &a, sizeof(a));
    memcpy(&eb, &b, sizeof(b));
    ea.battleHitRate += left;
    ea.battleAvoidRate += left;
    eb.battleHitRate += right;
    eb.battleAvoidRate += right;

    for (swap = 0; swap <= 1; swap++)
    {
        memcpy(&aa, &a, sizeof(a));
        memcpy(&bb, &b, sizeof(b));
        ApplySkillKnightlyEscort(swap ? &bb : &aa, swap ? &aa : &bb);
        TEST_ASSERT_EQUAL_INT_MESSAGE(ea.battleHitRate, aa.battleHitRate, name);
        TEST_ASSERT_EQUAL_INT_MESSAGE(ea.battleAvoidRate, aa.battleAvoidRate, name);
        TEST_ASSERT_EQUAL_INT_MESSAGE(eb.battleHitRate, bb.battleHitRate, name);
        TEST_ASSERT_EQUAL_INT_MESSAGE(eb.battleAvoidRate, bb.battleAvoidRate, name);
        TEST_ASSERT_TRUE_MESSAGE(memcmp(&ea, &aa, sizeof(a)) == 0, name);
        TEST_ASSERT_TRUE_MESSAGE(memcmp(&eb, &bb, sizeof(b)) == 0, name);
        TEST_ASSERT_TRUE_MESSAGE(memcmp(before, sUnits, sizeof(before)) == 0, name);
        TEST_ASSERT_EQUAL_INT_MESSAGE(0, sAddHpCalls, name);
        TEST_ASSERT_EQUAL_INT_MESSAGE(0, sProcStartBlockingCalls, name);
    }
}

#define HOLDER() Begin(0, 0)
#define RECIPIENT() Begin(0, 1)
#define YES(name) Expect((name), amount, 0)
#define NO(name) Expect((name), 0, 0)

static void test_catalog_and_defaults(void)
{
    TEST_ASSERT_EQUAL_INT(21, SKILL_KNIGHTLY_ESCORT);
#if defined(MIXED_FULL_TEST_HACK)
    TEST_ASSERT_EQUAL_INT(7, SkillKnightlyEscortBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, CHARACTER_EIRIKA, CLASS_CAVALIER));
#else
    TEST_ASSERT_EQUAL_INT(5, SkillKnightlyEscortBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, CHARACTER_EIRIKA, CLASS_CAVALIER));
#endif
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, CHARACTER_FRANZ, CLASS_CAVALIER));
#if defined(MIXED_FULL_TEST_HACK)
    TEST_ASSERT_EQUAL_INT(7, SkillKnightlyEscortBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, CHARACTER_SETH, CLASS_EIRIKA_LORD));
#else
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, CHARACTER_SETH, CLASS_EIRIKA_LORD));
#endif
}

static void test_basic_formations(void)
{
    HOLDER(); YES("holder between two women");
    RECIPIENT(); YES("women four tiles apart");
    Begin(64, 1); YES("green recipient");
    Begin(128, 1); YES("red recipient");
    HOLDER(); Spawn(4, 4, 6, 0, 2); YES("third woman");
    HOLDER(); sUnits[3].curHP = 0; NO("only one woman");
    HOLDER(); sUnits[2].curHP = 0; sUnits[3].curHP = 0; NO("no women");
    HOLDER(); sCharacterData[1].attributes = 0; YES("male holder");
    HOLDER(); sClassData[1].number = CLASS_CAVALIER; YES("character grant only");
    HOLDER(); sCharacterData[1].number = CHARACTER_SETH;
    Expect("class grant only", mixed ? amount : 0, 0);
    HOLDER(); Spawn(67, 6, 5, 0, 1); NO("other faction woman");
    HOLDER(); sCharacterData[2].attributes = 0; sClassData[2].attributes = 0; NO("one male bystander");
    RECIPIENT(); sCharacterData[2].attributes = 0; Spawn(4, 3, 5, 0, 2); NO("male bystander");
}

static void test_third_party_validity(void)
{
    HOLDER(); sUnits[2].state = US_UNSELECTABLE; YES("acted ally");
    HOLDER(); sUnits[3].state = US_RESCUED; NO("rescued woman");
    HOLDER(); sUnits[2].state = US_DEAD; NO("dead woman");
    HOLDER(); sUnits[3].state = US_NOT_DEPLOYED; NO("undeployed woman");
    HOLDER(); sUnits[2].state = US_BIT16; NO("unavailable woman");
    HOLDER(); sUnits[2].state = US_HIDDEN; NO("hidden third party");
    HOLDER(); sUnits[2].pClassData = NULL; NO("no class");
    HOLDER(); sUnits[3].pCharacterData = NULL; NO("no character");
    HOLDER(); sUnits[3].index = 2; NO("stale id");
    HOLDER(); sMapRows[5][6] = 2; NO("duplicate map id");
    HOLDER(); sClassData[3].attributes = 0; NO("class-only flag cleared");
    HOLDER(); sCharacterData[2].attributes = 0; sClassData[2].attributes = CA_FEMALE; YES("class-only woman");
    RECIPIENT(); sUnits[1].state = US_RESCUED; NO("rescued holder");
    RECIPIENT(); sUnits[1].state = US_HIDDEN; NO("hidden holder");
}

static void test_projected_combatants(void)
{
    RECIPIENT(); a.unit.xPos = 1; NO("recipient left aura");
    RECIPIENT(); a.unit.xPos = 3; YES("recipient enters aura");
    RECIPIENT(); a.unit.xPos = 3; sUnits[3].curHP = 0; NO("stale origin is not a second ally");
    RECIPIENT(); a.unit.xPos = 3; Spawn(4, 3, 5, 0, 1); sUnits[3].curHP = 0; NO("projected occupant");
    HOLDER(); a.unit.xPos = 5; NO("holder leaves formation");
    HOLDER(); a.unit.xPos = 3; NO("holder one woman only");
    HOLDER(); a.unit.xPos = 5; sUnits[2].xPos = 4; sMapRows[5][4] = 2; YES("projected holder, live woman at origin");
    HOLDER(); a.unit.state = US_HIDDEN; sMapRows[5][4] = 0;
    gActiveUnit = &sUnits[1]; gActiveUnitId = 1; YES("selected hidden actor");
    HOLDER(); a.weapon = 0; a.weaponAttributes = 0; a.canCounter = 0; YES("no counter");
    HOLDER(); a.unit.xPos = 0; a.unit.yPos = 0;
    Spawn(4, 2, 0, 0, 1); Spawn(5, 0, 2, 0, 2); YES("map edge holder");
    RECIPIENT(); Spawn(4, 3, 5, 1, 1); Spawn(5, 3, 6, 0, 1); YES("overlapping holders");
    HOLDER(); sCharacterData[129].number = CHARACTER_EIRIKA;
    Spawn(130, 2, 4, 0, 2); Spawn(131, 6, 4, 0, 1); Expect("independent sides", amount, amount);
}

static void test_fog_and_gates(void)
{
    Begin(128, 0);
    gPlaySt.chapterVisionRange = 3; sUnits[131].state = US_BIT9;
    sMapRows[5][6] = 0; sHiddenRows[5][6] = HIDDEN_BIT_UNIT; YES("fog ally");
    sHiddenRows[5][6] = HIDDEN_BIT_TRAP; NO("trap only");
    Begin(128, 1);
    gPlaySt.chapterVisionRange = 3; sUnits[129].state = US_BIT9;
    sMapRows[5][4] = 0; sHiddenRows[5][4] = HIDDEN_BIT_UNIT; YES("fog holder");
    gBmMapHidden = NULL; NO("missing marker map");
    HOLDER(); gBmMapUnit = NULL; NO("missing map");
    HOLDER(); sMapPtrs[5] = NULL; NO("missing row");
    HOLDER(); gBmSt.gameStateBits = BM_FLAG_PREPSCREEN; NO("preparations");
    HOLDER(); gBmSt.gameStateBits = BM_FLAG_LINKARENA; NO("Link Arena");
    HOLDER(); b.unit.index = a.unit.index; NO("invalid pair");
    HOLDER(); b.unit.curHP = 0; NO("dead foe");
    HOLDER(); a.unit.xPos = -1; NO("off map");
    HOLDER(); b.unit.pClassData = NULL; NO("no target class");
    HOLDER(); b.unit.xPos = 4; b.unit.yPos = 5; NO("same projected tile");
    HOLDER(); ApplySkillKnightlyEscort(NULL, &b); ApplySkillKnightlyEscort(&a, NULL);
    YES("null guards");
    HOLDER(); a.battleHitRate = 200; a.battleAvoidRate = 200;
    Expect("uncapped raw stats", amount, 0);
}

static void test_missing_combatant_rows_disable_the_bonus(void)
{
    HOLDER();
    sMapPtrs[b.unit.yPos] = NULL;
    NO("missing opponent row");

    HOLDER();
    // Keep both women on a valid row so that the missing holder row is decisive.
    sMapRows[5][2] = sMapRows[5][6] = 0;
    Spawn(2, 3, 6, 0, 1);
    Spawn(3, 5, 6, 0, 2);
    YES("two allies on another row");
    sMapPtrs[a.unit.yPos] = NULL;
    NO("missing holder row");
}

static void test_offset_sweep(void)
{
    int x;
    int y;
    char label[50];

    for (y = -3; y <= 3; y++)
    {
        for (x = -3; x <= 3; x++)
        {
            int d = (x < 0 ? -x : x) + (y < 0 ? -y : y);
            int fx = x == -2 && y == 0 ? 6 : 2;

            if (!d)
                continue;
            ResetWorld();
            Spawn(1, 4, 5, 1, 1);
            Spawn(2, 4 + x, 5 + y, 0, 1);
            Spawn(3, fx, 5, 0, 2);
            Spawn(129, 4, x == 0 && y == -1 ? 6 : 4, 0, 0);
            CopyBattleUnit(&a, 1);
            CopyBattleUnit(&b, 129);
            snprintf(label, sizeof(label), "holder at offset %d,%d", x, y);
            Expect(label, d <= 2 ? amount : 0, 0);
            CopyBattleUnit(&a, 2);
            snprintf(label, sizeof(label), "recipient at offset %d,%d", x, y);
            Expect(label, d <= 2 ? amount : 0, 0);
        }
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_catalog_and_defaults);
    RUN_TEST(test_basic_formations);
    RUN_TEST(test_third_party_validity);
    RUN_TEST(test_projected_combatants);
    RUN_TEST(test_fog_and_gates);
    RUN_TEST(test_missing_combatant_rows_disable_the_bonus);
    RUN_TEST(test_offset_sweep);
    return UNITY_END();
}
