#include "engine_mechanics/engage_meter.h"

#define ENGAGE_METER_TAG 0x31474E45u

u8 gEngageMeter[ENGAGE_METER_BLUE_MAX + 2];

static s8 ValidSlot(u8 id)
{
    return id > 0 && id <= ENGAGE_METER_BLUE_MAX;
}

void EngageMeterReset(void)
{
    unsigned i;

    for (i = 0; i < sizeof(gEngageMeter); i++)
        gEngageMeter[i] = 0;
}

void EngageMeterForget(u8 id)
{
    if (ValidSlot(id))
        gEngageMeter[id] = 0;
}

void EngageMeterMove(u8 oldId, u8 newId)
{
    if (oldId == newId)
        return;

    if (ValidSlot(newId))
        gEngageMeter[newId] = ValidSlot(oldId) ? gEngageMeter[oldId] : 0;

    EngageMeterForget(oldId);
}

int EngageMeterCharge(u8 id, int capacity)
{
    if (!ValidSlot(id) || capacity <= 0 || capacity > ENGAGE_METER_CAPACITY
        || gEngageMeter[id] >= capacity)
        return 0;

    return capacity - gEngageMeter[id];
}

int EngageMeterTurns(u8 id)
{
    if (!ValidSlot(id) || gEngageMeter[id] <= ENGAGE_METER_CAPACITY
        || gEngageMeter[id] > ENGAGE_METER_CAPACITY + ENGAGE_METER_TURNS)
        return 0;

    return gEngageMeter[id] - ENGAGE_METER_CAPACITY;
}

s8 EngageMeterSpend(u8 id, int capacity)
{
    if (capacity <= 0 || EngageMeterCharge(id, capacity) != capacity)
        return 0;

    gEngageMeter[id] = ENGAGE_METER_CAPACITY + ENGAGE_METER_TURNS;
    return 1;
}

void EngageMeterAdvance(u8 id, int capacity)
{
    if (!ValidSlot(id) || capacity <= 0 || capacity > ENGAGE_METER_CAPACITY
        || gEngageMeter[id] == 0 || gEngageMeter[id] > ENGAGE_METER_CAPACITY)
        return;

    // Account for a shorter meter after a class change.
    gEngageMeter[id] = capacity - EngageMeterCharge(id, capacity) - 1;
}

void EngageMeterTick(u8 id, int capacity)
{
    int turns = EngageMeterTurns(id);

    if (turns && capacity > 0 && capacity <= ENGAGE_METER_CAPACITY)
        gEngageMeter[id] = turns == 1 ? capacity : ENGAGE_METER_CAPACITY + turns - 1;
}

// The standard suspend checksum does not cover the optional meter records.
static u16 MeterChecksum(const struct EngageMeterSuspend * save)
{
    unsigned i;
    u16 result = 0;

    for (i = 0; i < sizeof(save->steps); i++)
        result = result * 31 + save->steps[i];

    return result;
}

void EngageMeterPack(struct EngageMeterSuspend * save, u32 time, u32 blockChecksum)
{
    unsigned i;

    if (!save)
        return;

    save->tag = ENGAGE_METER_TAG;
    save->time = time;
    save->blockChecksum = blockChecksum;
    for (i = 0; i < sizeof(save->steps); i++)
    {
        unsigned id = 2 * i + 1;

        save->steps[i] = gEngageMeter[id] & 0xF;
        if (id < ENGAGE_METER_SAVE_COUNT)
            save->steps[i] |= gEngageMeter[id + 1] << 4;
    }
    save->checksum = MeterChecksum(save);
}

void EngageMeterUnpack(const struct EngageMeterSuspend * save, u32 time, u32 blockChecksum)
{
    int i;

    EngageMeterReset();
    if (!save || save->tag != ENGAGE_METER_TAG || save->time != time
        || save->blockChecksum != blockChecksum || save->checksum != MeterChecksum(save))
        return;

    for (i = 0; i < ENGAGE_METER_SAVE_COUNT; i++)
    {
        int state = (save->steps[i / 2] >> (4 * (i & 1))) & 0xF;

        if (state <= ENGAGE_METER_CAPACITY + ENGAGE_METER_TURNS)
            gEngageMeter[i + 1] = state;
    }
}
