#include "unity.h"
#include <string.h>
#include "constants/characters.h"

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sActor;
static struct BattleUnit sTarget;
static struct SkillGrant sSavedGrant;

void setUp(void)
{
    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_SOLDIER, 5, 5, 20, 20, 0);
    memset(&sActor, 0, sizeof(sActor));
    memset(&sTarget, 0, sizeof(sTarget));
    sActor.unit = sUnits[2];
    sTarget.unit = sUnits[130];
    sActor.battleHitRate = 100;
    sActor.battleAvoidRate = 50;
    sTarget.battleHitRate = 60;
    sTarget.battleAvoidRate = 40;
    sSavedGrant = sSkillGrants[0];
}

void tearDown(void)
{
    sSkillGrants[0] = sSavedGrant;
}

static void assertHit(s8 moved, int bonus)
{
    struct BattleUnit actor;
    struct BattleUnit target;
    struct Unit units[ADAPTER_MAX_ID];
    u8 map[MAP_H][MAP_W];

    memcpy(&actor, &sActor, sizeof(actor));
    memcpy(&target, &sTarget, sizeof(target));
    memcpy(units, sUnits, sizeof(units));
    memcpy(map, sMapRows, sizeof(map));
    ApplySkillCarefulAim(&actor, &target, moved);
    TEST_ASSERT_EQUAL_INT(sActor.battleHitRate + bonus, actor.battleHitRate);
    actor.battleHitRate = sActor.battleHitRate;
    TEST_ASSERT_EQUAL_MEMORY(&sActor, &actor, sizeof(actor));
    TEST_ASSERT_EQUAL_MEMORY(&sTarget, &target, sizeof(target));
    TEST_ASSERT_EQUAL_MEMORY(units, sUnits, sizeof(units));
    TEST_ASSERT_EQUAL_MEMORY(map, sMapRows, sizeof(map));
}

static void test_careful_aim_class_only_and_raw_hit(void)
{
    TEST_ASSERT_EQUAL_INT(41, SKILL_CAREFUL_AIM);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(SKILL_CAREFUL_AIM, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_STATIONARY_HIT, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(40, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_CAREFUL_AIM, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CLASS, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CLASS_EIRIKA_LORD, sSkillGrants[0].ownerId);
    assertHit(FALSE, 40);
    assertHit(TRUE, 0);
    assertHit(FALSE, 40);
    sCharacterData[2].number = CHARACTER_SETH;
    assertHit(FALSE, 40);
    sClassData[2].number = CLASS_PALADIN;
    assertHit(FALSE, 0);
    sCharacterData[2].number = CHARACTER_EIRIKA;
    assertHit(FALSE, 0);
}

static void test_hidden_actor_and_projected_attack(void)
{
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    sActor.unit.state = sUnits[2].state = US_HIDDEN;
    gBmMapUnit[5][4] = 0;
    assertHit(FALSE, 40);
    assertHit(TRUE, 0);
    sActor.unit.xPos = 5;
    sActor.unit.yPos = 4;
    assertHit(TRUE, 0);
    gActiveUnit = NULL;
    gActiveUnitId = 0;
    assertHit(FALSE, 0);
}

static void test_only_initiator_receives_bonus_in_either_phase(void)
{
    struct BattleUnit swap = sActor;

    sTarget.canCounter = TRUE;
    assertHit(FALSE, 40);
    sTarget.canCounter = FALSE;
    assertHit(FALSE, 40);
    gPlaySt.faction = FACTION_RED;
    sActor = sTarget;
    sTarget = swap;
    sTarget.canCounter = TRUE;
    assertHit(FALSE, 0);
    sClassData[130].number = CLASS_EIRIKA_LORD;
    assertHit(FALSE, 40);
    assertHit(TRUE, 0);
}

static void test_invalid_context_or_grants(void)
{
    ApplySkillCarefulAim(NULL, &sTarget, FALSE);
    ApplySkillCarefulAim(&sActor, NULL, FALSE);
    ApplySkillCarefulAim(&sActor, &sActor, FALSE);
    TEST_ASSERT_EQUAL_INT(100, sActor.battleHitRate);
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    assertHit(FALSE, 0);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    assertHit(FALSE, 0);
    gBmSt.gameStateBits = 0;
    sSkillGrants[0].source = 254;
    assertHit(FALSE, 0);
    sSkillGrants[0] = sSavedGrant;
    sActor.unit.curHP = 0;
    assertHit(FALSE, 0);
    sActor.unit.curHP = 16;
    sTarget.unit.state = US_RESCUED;
    assertHit(FALSE, 0);
    sTarget.unit.state = 0;
    gBmMapUnit[5][5] = 0;
    assertHit(FALSE, 0);
    gBmMapUnit = NULL;
    assertHit(FALSE, 0);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_careful_aim_class_only_and_raw_hit);
    RUN_TEST(test_hidden_actor_and_projected_attack);
    RUN_TEST(test_only_initiator_receives_bonus_in_either_phase);
    RUN_TEST(test_invalid_context_or_grants);
    return UNITY_END();
}
