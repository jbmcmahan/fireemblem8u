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

static void test_share_spoils_catalog(void)
{
    TEST_ASSERT_EQUAL_INT(30, SKILL_SHARE_SPOILS);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(SKILL_SHARE_SPOILS, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_ADJACENT_ALLY_TRADEOFF, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(10, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_SHARE_SPOILS, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
}

static void assertRates(int actorBonus, int actorCrit, int targetBonus, int targetCrit)
{
    struct BattleUnit actor;
    struct BattleUnit target;
    struct Unit units[ADAPTER_MAX_ID];
    u8 map[MAP_H][MAP_W];

    memcpy(&actor, &sActor, sizeof(actor));
    memcpy(&target, &sTarget, sizeof(target));
    memcpy(units, sUnits, sizeof(units));
    memcpy(map, sMapRows, sizeof(map));
    ApplySkillShareSpoils(&actor, &target);

    TEST_ASSERT_EQUAL_INT(sActor.battleHitRate + actorBonus, actor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(sActor.battleAvoidRate + actorBonus, actor.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(actorCrit, actor.battleCritRate);
    TEST_ASSERT_EQUAL_INT(sTarget.battleHitRate + targetBonus, target.battleHitRate);
    TEST_ASSERT_EQUAL_INT(sTarget.battleAvoidRate + targetBonus, target.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(targetCrit, target.battleCritRate);
    actor.battleHitRate = sActor.battleHitRate;
    actor.battleAvoidRate = sActor.battleAvoidRate;
    actor.battleCritRate = sActor.battleCritRate;
    target.battleHitRate = sTarget.battleHitRate;
    target.battleAvoidRate = sTarget.battleAvoidRate;
    target.battleCritRate = sTarget.battleCritRate;
    TEST_ASSERT_EQUAL_MEMORY(&sActor, &actor, sizeof(actor));
    TEST_ASSERT_EQUAL_MEMORY(&sTarget, &target, sizeof(target));
    TEST_ASSERT_EQUAL_MEMORY(units, sUnits, sizeof(units));
    TEST_ASSERT_EQUAL_MEMORY(map, sMapRows, sizeof(map));
}

static void test_one_or_more_adjacent_allies_apply_once(void)
{
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 3, 4, 20, 20, 0);
    SetupUnit(3, CHARACTER_FRANZ, CLASS_CAVALIER, 2, 5, 20, 20, 0);
    SetupUnit(129, CHARACTER_ONEILL, CLASS_BRIGAND, 4, 6, 20, 20, 0);
    assertRates(0, 14, 0, 14);

    SetupUnit(65, CHARACTER_FRANZ, CLASS_CAVALIER, 4, 4, 20, 20, US_UNSELECTABLE);
    assertRates(10, 4, 0, 14);
    SetupUnit(4, CHARACTER_GILLIAM, CLASS_ARMOR_KNIGHT, 3, 5, 20, 20, 0);
    assertRates(10, 4, 0, 14);
    sCharacterData[2].number = CHARACTER_SETH;
    assertRates(0, 14, 0, 14);
}

static void test_both_sides_check_their_own_allies_and_crit_floor(void)
{
    sCharacterData[130].number = CHARACTER_EIRIKA;
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 6, 20, 20, 0);
    SetupUnit(65, CHARACTER_FRANZ, CLASS_CAVALIER, 5, 6, 20, 20, 0);
    assertRates(10, 4, 0, 14);
    SetupUnit(131, CHARACTER_ONEILL, CLASS_BRIGAND, 6, 5, 20, 20, 0);
    assertRates(10, 4, 10, 4);
    sActor.battleCritRate = 0;
    sTarget.battleCritRate = 9;
    sTarget.canCounter = FALSE;
    sTarget.weapon = 0;
    assertRates(10, 0, 10, 0);
    sMapRows[6][4] = 0;
    sTarget.battleCritRate = 10;
    assertRates(0, 0, 10, 0);
}

static void test_only_visible_deployed_allies_count(void)
{
    static const u32 excluded[] =
    {
        US_RESCUED, US_HIDDEN, US_DEAD, US_NOT_DEPLOYED, US_BIT16, US_BIT9,
    };
    int i;

    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 20, 20, 0);
    gPlaySt.faction = FACTION_RED;
    gPlaySt.chapterVisionRange = 3;
    for (i = 0; i < (int)ARRAY_COUNT(excluded); i++)
    {
        sUnits[1].state = excluded[i];
        assertRates(0, 14, 0, 14);
    }
    sMapRows[4][4] = 0;
    sHiddenRows[4][4] = HIDDEN_BIT_UNIT;
    assertRates(0, 14, 0, 14);
    sMapRows[4][4] = 1;
    sUnits[1].state = 0;
    sUnits[1].curHP = 0;
    assertRates(0, 14, 0, 14);
    sUnits[1].curHP = 20;
    sUnits[1].xPos = 2;
    assertRates(0, 14, 0, 14);
    SetupUnit(63, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 20, 20, 0);
    assertRates(0, 14, 0, 14);
}

static void test_projected_tile_excludes_self_and_rechecks_neighbors(void)
{
    // The actor's live tile is beside the projected tile.
    sActor.unit.yPos = 4;
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 3, 5, 20, 20, 0);
    assertRates(0, 14, 0, 14);
    SetupUnit(3, CHARACTER_FRANZ, CLASS_CAVALIER, 5, 4, 20, 20, 0);
    assertRates(10, 4, 0, 14);
    assertRates(10, 4, 0, 14);
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    sActor.unit.state = sUnits[2].state = US_HIDDEN;
    sMapRows[5][4] = 0;
    assertRates(10, 4, 0, 14);
    sMapRows[4][5] = 0;
    assertRates(0, 14, 0, 14);
}

static void test_invalid_pair_and_catalog_do_nothing(void)
{
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 3, 5, 20, 20, 0);
    ApplySkillShareSpoils(NULL, &sTarget);
    ApplySkillShareSpoils(&sActor, NULL);
    TEST_ASSERT_EQUAL_INT(117, sActor.battleHitRate);
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    assertRates(0, 14, 0, 14);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    assertRates(0, 14, 0, 14);
    gBmSt.gameStateBits = 0;
    sUnits[130].curHP = 0;
    assertRates(0, 14, 0, 14);
    sUnits[130].curHP = 20;
    sMapRows[5][5] = 0;
    assertRates(0, 14, 0, 14);
    sMapRows[5][5] = 130;
    sSkillGrants[0].source = 254;
    assertRates(0, 14, 0, 14);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_share_spoils_catalog);
    RUN_TEST(test_one_or_more_adjacent_allies_apply_once);
    RUN_TEST(test_both_sides_check_their_own_allies_and_crit_floor);
    RUN_TEST(test_only_visible_deployed_allies_count);
    RUN_TEST(test_projected_tile_excludes_self_and_rechecks_neighbors);
    RUN_TEST(test_invalid_pair_and_catalog_do_nothing);
    return UNITY_END();
}
