#ifndef FE8U_HOST_STUB_BMITEM_H
#define FE8U_HOST_STUB_BMITEM_H

#include "global.h"

struct Unit;

int GetItemHpBonus(int item);
u16 GetUnitEquippedWeapon(struct Unit * unit);
int GetItemIndex(int item);
int GetItemMaxRange(int item);
int GetItemEncodedRange(int item);

#endif
