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

static void test_stunning_smile_catalog(void)
{
    TEST_ASSERT_EQUAL_INT(32, SKILL_STUNNING_SMILE);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(SKILL_STUNNING_SMILE, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_MALE_FOE_AVOID, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(20, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_STUNNING_SMILE, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
}

static void assertAvoid(int actorAvoid, int targetAvoid)
{
    struct BattleUnit actor;
    struct BattleUnit target;
    struct Unit units[ADAPTER_MAX_ID];
    u8 map[MAP_H][MAP_W];

    memcpy(&actor, &sActor, sizeof(actor));
    memcpy(&target, &sTarget, sizeof(target));
    memcpy(units, sUnits, sizeof(units));
    memcpy(map, sMapRows, sizeof(map));
    ApplySkillStunningSmile(&actor, &target);

    TEST_ASSERT_EQUAL_INT(actorAvoid, actor.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(targetAvoid, target.battleAvoidRate);
    actor.battleAvoidRate = sActor.battleAvoidRate;
    target.battleAvoidRate = sTarget.battleAvoidRate;
    TEST_ASSERT_EQUAL_MEMORY(&sActor, &actor, sizeof(actor));
    TEST_ASSERT_EQUAL_MEMORY(&sTarget, &target, sizeof(target));
    TEST_ASSERT_EQUAL_MEMORY(units, sUnits, sizeof(units));
    TEST_ASSERT_EQUAL_MEMORY(map, sMapRows, sizeof(map));
}

static void test_holder_on_either_side_reduces_foe_avoid(void)
{
    assertAvoid(21, 1);
    sCharacterData[2].number = CHARACTER_SETH;
    assertAvoid(21, 21);
    sCharacterData[130].number = CHARACTER_EIRIKA;
    assertAvoid(1, 21);
    sCharacterData[2].number = CHARACTER_EIRIKA;
    assertAvoid(1, 1);
    sCharacterData[2].attributes = CA_FEMALE;
    assertAvoid(21, 1);
}

static void test_either_female_flag_exempts_the_foe(void)
{
    sCharacterData[130].attributes = CA_FEMALE;
    assertAvoid(21, 21);
    sCharacterData[130].attributes = 0;
    sClassData[130].attributes = CA_FEMALE;
    assertAvoid(21, 21);
    sClassData[130].attributes = CA_PROMOTED;
    assertAvoid(21, 1);
}

static void test_floor_and_unarmed_target(void)
{
    sTarget.canCounter = FALSE;
    sTarget.weapon = 0;
    sTarget.battleAvoidRate = 125;
    assertAvoid(21, 105);
    sTarget.battleAvoidRate = 20;
    assertAvoid(21, 0);
    sTarget.battleAvoidRate = 1;
    assertAvoid(21, 0);
    sTarget.battleAvoidRate = 0;
    assertAvoid(21, 0);
}

static void test_selected_and_projected_actor(void)
{
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    sActor.unit.xPos = 5;
    sActor.unit.yPos = 4;
    assertAvoid(21, 1);

    sUnits[2].state = US_HIDDEN;
    sMapRows[5][4] = 0;
    makeFighter(&sActor, 2);
    assertAvoid(21, 1);
}

static void test_only_live_opposing_combatants(void)
{
    ApplySkillStunningSmile(NULL, &sTarget);
    ApplySkillStunningSmile(&sActor, NULL);
    TEST_ASSERT_EQUAL_INT(21, sTarget.battleAvoidRate);
    sMapRows[5][5] = 0;
    assertAvoid(21, 21);
    sMapRows[5][5] = 130;
    sUnits[2].curHP = 0;
    assertAvoid(21, 21);
    sUnits[2].curHP = 16;
    sTarget.unit.state = US_RESCUED;
    assertAvoid(21, 21);
    makeFighter(&sTarget, 2);
    assertAvoid(21, 21);
    SetupUnit(65, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 20, 20, 0);
    makeFighter(&sTarget, 65);
    assertAvoid(21, 21);
}

static void test_invalid_context_and_catalog_do_nothing(void)
{
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    assertAvoid(21, 21);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    assertAvoid(21, 21);
    gBmSt.gameStateBits = 0;
    sSkillGrants[0].source = 254;
    assertAvoid(21, 21);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_stunning_smile_catalog);
    RUN_TEST(test_holder_on_either_side_reduces_foe_avoid);
    RUN_TEST(test_either_female_flag_exempts_the_foe);
    RUN_TEST(test_floor_and_unarmed_target);
    RUN_TEST(test_selected_and_projected_actor);
    RUN_TEST(test_only_live_opposing_combatants);
    RUN_TEST(test_invalid_context_and_catalog_do_nothing);
    return UNITY_END();
}
