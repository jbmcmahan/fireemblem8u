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
    sSavedGrant = sSkillGrants[0];
}

void tearDown(void)
{
    sSkillGrants[0] = sSavedGrant;
}

static void test_party_animal_catalog(void)
{
    TEST_ASSERT_EQUAL_INT(26, SKILL_PARTY_ANIMAL);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(SKILL_PARTY_ANIMAL, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_NEARBY_HIT_AVOID, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(3, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_PARTY_ANIMAL, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
}

static void assertBonuses(int actorBonus, int targetBonus)
{
    struct BattleUnit actor;
    struct BattleUnit target;
    struct Unit units[ADAPTER_MAX_ID];
    u8 map[MAP_H][MAP_W];

    memcpy(&actor, &sActor, sizeof(actor));
    memcpy(&target, &sTarget, sizeof(target));
    memcpy(units, sUnits, sizeof(units));
    memcpy(map, sMapRows, sizeof(map));
    ApplySkillPartyAnimal(&actor, &target);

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

static void test_counts_foes_and_allies_for_each_holder(void)
{
    assertBonuses(3, 0);
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 3, 4, 20, 20, US_UNSELECTABLE);
    SetupUnit(65, CHARACTER_FRANZ, CLASS_CAVALIER, 4, 7, 20, 20, 0);
    SetupUnit(129, CHARACTER_GILLIAM, CLASS_BRIGAND, 4, 4, 20, 20, 0);
    SetupUnit(131, CHARACTER_ONEILL, CLASS_BRIGAND, 6, 6, 20, 20, 0);
    assertBonuses(12, 0);

    // The unit at (6, 6) is three tiles from the actor but two from the target.
    sCharacterData[130].number = CHARACTER_EIRIKA;
    assertBonuses(12, 9);
    sCharacterData[2].number = CHARACTER_SETH;
    assertBonuses(0, 9);
}

static void test_empty_and_full_diamond(void)
{
    static const u8 positions[][2] =
    {
        { 4, 3 }, { 3, 4 }, { 4, 4 }, { 5, 4 }, { 2, 5 }, { 3, 5 },
        { 6, 5 }, { 3, 6 }, { 4, 6 }, { 5, 6 }, { 4, 7 },
    };
    int i;

    for (i = 0; i < 11; i++)
        SetupUnit(i + 3, CHARACTER_SETH, CLASS_PALADIN,
            positions[i][0], positions[i][1], 20, 20, 0);
    assertBonuses(36, 0);

    setUp();
    sMapRows[5][5] = 0;
    sUnits[130].xPos = sTarget.unit.xPos = 7;
    sMapRows[5][7] = 130;
    assertBonuses(0, 0);
}

static void test_only_visible_eligible_bystanders_count(void)
{
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 20, 20, US_RESCUED);
    SetupUnit(3, CHARACTER_SETH, CLASS_PALADIN, 3, 5, 20, 20, US_HIDDEN);
    SetupUnit(4, CHARACTER_SETH, CLASS_PALADIN, 4, 6, 20, 20, US_NOT_DEPLOYED);
    SetupUnit(5, CHARACTER_SETH, CLASS_PALADIN, 4, 7, 0, 20, 0);
    SetupUnit(6, CHARACTER_SETH, CLASS_PALADIN, 2, 5, 20, 20, 0);
    sUnits[6].xPos = 1;
    SetupUnit(193, CHARACTER_SETH, CLASS_PALADIN, 4, 3, 20, 20, 0);
    SetupUnit(129, CHARACTER_ONEILL, CLASS_BRIGAND, 3, 4, 20, 20, US_BIT9);
    gPlaySt.chapterVisionRange = 3;
    sMapRows[4][3] = 0;
    sHiddenRows[4][3] = HIDDEN_BIT_UNIT;
    assertBonuses(3, 0);
    gPlaySt.faction = FACTION_RED;
    sMapRows[4][3] = 129;
    assertBonuses(3, 0);
}

static void test_projected_and_selected_actor_count_once(void)
{
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    sCharacterData[130].number = CHARACTER_EIRIKA;
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 3, 5, 20, 20, 0);
    sActor.unit.xPos = 5;
    sActor.unit.yPos = 4;
    assertBonuses(3, 6);

    sUnits[2].state = US_HIDDEN;
    sMapRows[5][4] = 0;
    makeFighter(&sActor, 2);
    assertBonuses(6, 6);
}

static void test_invalid_pair_and_catalog_do_nothing(void)
{
    ApplySkillPartyAnimal(NULL, &sTarget);
    ApplySkillPartyAnimal(&sActor, NULL);
    TEST_ASSERT_EQUAL_INT(117, sActor.battleHitRate);
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    assertBonuses(0, 0);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    assertBonuses(0, 0);
    gBmSt.gameStateBits = 0;
    sUnits[130].curHP = 0;
    assertBonuses(0, 0);
    sUnits[130].curHP = 20;
    sMapRows[5][5] = 0;
    assertBonuses(0, 0);
    sMapRows[5][5] = 130;
    sSkillGrants[0].source = 254;
    assertBonuses(0, 0);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_party_animal_catalog);
    RUN_TEST(test_counts_foes_and_allies_for_each_holder);
    RUN_TEST(test_empty_and_full_diamond);
    RUN_TEST(test_only_visible_eligible_bystanders_count);
    RUN_TEST(test_projected_and_selected_actor_count_once);
    RUN_TEST(test_invalid_pair_and_catalog_do_nothing);
    return UNITY_END();
}
