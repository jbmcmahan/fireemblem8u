#ifndef ENGINE_MECHANICS_ENGAGE_METER_H
#define ENGINE_MECHANICS_ENGAGE_METER_H

#include "gba/types.h"

enum
{
    ENGAGE_METER_CAPACITY = 8,
    ENGAGE_METER_TURNS = 3,
    ENGAGE_METER_BLUE_MAX = 62,
    ENGAGE_METER_SAVE_COUNT = 51,
};

// Index by blue deployment ID. Zero is full, 1..8 are steps missing,
// 9..11 mean engaged with 1..3 player turns remaining.
extern u8 gEngageMeter[ENGAGE_METER_BLUE_MAX + 2];

struct EngageMeterSuspend
{
    u32 tag;
    u32 time;
    u32 blockChecksum;
    u8 steps[(ENGAGE_METER_SAVE_COUNT + 1) / 2];
    u16 checksum;
};

void EngageMeterReset(void);
void EngageMeterForget(u8 id);
void EngageMeterMove(u8 oldId, u8 newId);
int EngageMeterCharge(u8 id, int capacity);
int EngageMeterTurns(u8 id);
s8 EngageMeterSpend(u8 id, int capacity);
void EngageMeterAdvance(u8 id, int capacity);
void EngageMeterTick(u8 id, int capacity);
void EngageMeterPack(struct EngageMeterSuspend * save, u32 time, u32 blockChecksum);
void EngageMeterUnpack(const struct EngageMeterSuspend * save, u32 time, u32 blockChecksum);

#endif
