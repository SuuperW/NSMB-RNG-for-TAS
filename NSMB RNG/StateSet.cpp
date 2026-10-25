#include "StateSet.h"

byte bit[] = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80};

StateSet::StateSet()
{
	memset(bitset, 0, sizeof(bitset));
}

static inline bool valueNeedsOffset(uint unshiftedState)
{
	if (unshiftedState > MAX_SHIFTABLE) return false;
	return (shiftset[unshiftedState >> 3] & bit[unshiftedState & 7]) != 0;
}

bool StateSet::containsState(uint state) const
{
	uint v = state >> 2;
	int index = v >> 3;
	if (valueNeedsOffset(state)) index += NO_SHIFT_SIZE;
	return (bitset[index] & bit[v & 7]) != 0;
}

void StateSet::addState(uint state)
{
	uint v = state >> 2;
	int index = v >> 3;
	if (valueNeedsOffset(state)) index += NO_SHIFT_SIZE;
	bitset[index] = bitset[index] | bit[v & 7];
}
