#include "unity.h"
#include <string.h>
#include "constants/characters.h"

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sActor;
static struct BattleUnit sTarget;
static s8 sCosts[TERRAIN_COUNT];
static struct SkillGrant sSavedGrant;

void setUp(void)
{
    ResetWorld();
    gPlaySt.chapterWeatherId = 0;
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_ARMOR_KNIGHT, 5, 5, 20, 20, 0);
    memset(&sActor, 0, sizeof(sActor));
    memset(&sTarget, 0, sizeof(sTarget));
    memset(sCosts, 1, sizeof(sCosts));
    sCosts[TERRAIN_MOUNTAIN] = -1;
    sClassData[130].pMovCostTable[0] = sCosts;
    sActor.unit = sUnits[2];
    sTarget.unit = sUnits[130];
    sActor.terrainId = TERRAIN_MOUNTAIN;
    sTarget.terrainId = TERRAIN_PLAINS;
    sActor.battleSpeed = 11;
    sActor.battleAvoidRate = 45;
    sActor.battleHitRate = 120;
    sTarget.battleSpeed = 11;
    sTarget.battleAvoidRate = 28;
    sSavedGrant = sSkillGrants[0];
}

void tearDown(void)
{
    sSkillGrants[0] = sSavedGrant;
    gPlaySt.chapterWeatherId = 0;
}

static void assertBonus(int speed)
{
    struct BattleUnit actor;
    struct BattleUnit target;
    struct Unit units[ADAPTER_MAX_ID];
    u8 map[MAP_H][MAP_W];

    memcpy(&actor, &sActor, sizeof(actor));
    memcpy(&target, &sTarget, sizeof(target));
    memcpy(units, sUnits, sizeof(units));
    memcpy(map, sMapRows, sizeof(map));
    ApplySkillAirRaid(&actor, &target);
    TEST_ASSERT_EQUAL_INT(sActor.battleSpeed + speed, actor.battleSpeed);
    TEST_ASSERT_EQUAL_INT(sActor.battleAvoidRate + 2 * speed, actor.battleAvoidRate);
    actor.battleSpeed = sActor.battleSpeed;
    actor.battleAvoidRate = sActor.battleAvoidRate;
    TEST_ASSERT_EQUAL_MEMORY(&sActor, &actor, sizeof(actor));
    TEST_ASSERT_EQUAL_MEMORY(&sTarget, &target, sizeof(target));
    TEST_ASSERT_EQUAL_MEMORY(units, sUnits, sizeof(units));
    TEST_ASSERT_EQUAL_MEMORY(map, sMapRows, sizeof(map));
}

static void test_air_raid_catalog_is_class_only(void)
{
    TEST_ASSERT_EQUAL_INT(37, SKILL_AIR_RAID);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(SKILL_AIR_RAID, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_IMPASSABLE_TERRAIN_SPEED, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(5, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_AIR_RAID, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CLASS, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CLASS_EIRIKA_LORD, sSkillGrants[0].ownerId);
    assertBonus(5);
    sCharacterData[2].number = CHARACTER_SETH;
    assertBonus(5);
    sClassData[2].number = CLASS_PALADIN;
    assertBonus(0);
}

static void test_only_foe_cost_at_initiator_terrain_matters(void)
{
    sTarget.canCounter = FALSE;
    assertBonus(5);
    sCosts[TERRAIN_MOUNTAIN] = 0;
    assertBonus(5);
    sCosts[TERRAIN_MOUNTAIN] = 1;
    assertBonus(0);
    sCosts[TERRAIN_MOUNTAIN] = 120;
    assertBonus(0);
    sCosts[TERRAIN_PLAINS] = -1;
    assertBonus(0);
    sActor.terrainId = TERRAIN_PLAINS;
    assertBonus(5);
}

static void test_weather_and_invalid_terrain(void)
{
    static const s8 rain[TERRAIN_COUNT] = { [TERRAIN_MOUNTAIN] = 7 };
    static const s8 snow[TERRAIN_COUNT] = { [TERRAIN_MOUNTAIN] = -1 };

    gPlaySt.chapterWeatherId = WEATHER_RAIN;
    assertBonus(0);
    sClassData[130].pMovCostTable[1] = rain;
    assertBonus(0);
    sClassData[130].pMovCostTable[2] = snow;
    gPlaySt.chapterWeatherId = WEATHER_SNOW;
    assertBonus(5);
    gPlaySt.chapterWeatherId = WEATHER_SNOWSTORM;
    assertBonus(5);
    sActor.terrainId = TERRAIN_NONE;
    assertBonus(0);
    sActor.terrainId = TERRAIN_COUNT;
    assertBonus(0);
    sActor.terrainId = 0xFF;
    assertBonus(0);
}

static void test_projected_initiator_and_enemy_phase(void)
{
    struct BattleUnit swap;

    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    sActor.unit.state = sUnits[2].state = US_HIDDEN;
    gBmMapUnit[5][4] = 0;
    sActor.unit.xPos = 5;
    sActor.unit.yPos = 4;
    assertBonus(5);
    assertBonus(5);
    sActor.unit.state = sUnits[2].state = 0;
    sActor.unit.xPos = 4;
    sActor.unit.yPos = 5;
    gBmMapUnit[5][4] = 2;
    gPlaySt.faction = FACTION_RED;
    swap = sActor;
    sActor = sTarget;
    sTarget = swap;
    sClassData[2].pMovCostTable[0] = sCosts;
    sActor.terrainId = TERRAIN_MOUNTAIN;
    assertBonus(0);
    sClassData[130].number = CLASS_EIRIKA_LORD;
    assertBonus(5);
}

static void test_invalid_context_and_bad_catalog(void)
{
    ApplySkillAirRaid(NULL, &sTarget);
    ApplySkillAirRaid(&sActor, NULL);
    ApplySkillAirRaid(&sActor, &sActor);
    TEST_ASSERT_EQUAL_INT(11, sActor.battleSpeed);
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    assertBonus(0);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    assertBonus(0);
    gBmSt.gameStateBits = 0;
    sTarget.unit.state = US_RESCUED;
    assertBonus(0);
    sTarget.unit.state = 0;
    sTarget.unit.curHP = 0;
    assertBonus(0);
    sTarget.unit.curHP = 20;
    sSkillGrants[0].source = 254;
    assertBonus(0);
    sSkillGrants[0] = sSavedGrant;
    gBmMapUnit[5][5] = 0;
    assertBonus(0);
    gBmMapUnit = NULL;
    assertBonus(0);
}

static void test_ui_unchanged(void)
{
    struct BattleUnit before;
    memcpy(&before, &sActor, sizeof(before));
    ApplySkillRawCritBonus(&sActor);
    TEST_ASSERT_EQUAL_MEMORY(&before, &sActor, sizeof(before));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_air_raid_catalog_is_class_only);
    RUN_TEST(test_only_foe_cost_at_initiator_terrain_matters);
    RUN_TEST(test_weather_and_invalid_terrain);
    RUN_TEST(test_projected_initiator_and_enemy_phase);
    RUN_TEST(test_invalid_context_and_bad_catalog);
    RUN_TEST(test_ui_unchanged);
    return UNITY_END();
}
