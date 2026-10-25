#pragma once

#include "types.h"
#include "shiftset.hpp"

/*
StateSet is a mutable set of RNG states.
A simple way of doing this would be 1 bit per state, with a plain bitset.
But given that the vast majority of sequential RNG states are actually 5 apart, we can reduce the size of the bitset by doing a right shift by 2 bits.
The ones that aren't 5 apart need a little extra. Some states would get mapped to the same bit!
For each pair of states that get mapped to the same bit, one of them is in "shiftset", which is a plain bitset.

We append extra bits to the >>2 bitset. Enough to cover all the values in shiftset.
If a state is in shiftset, we index into the extra space at the end instead of the main portion.
*/

constexpr uint NO_SHIFT_SIZE = 0x100000000 >> 5;

struct StateSet
{
public:
	StateSet();

	void addState(uint state);
	bool containsState(uint state) const;

private:
	// maybe best to turn this into a pointer? std::unique_ptr?
	// Look at how I want to use it.
	uint8_t bitset[NO_SHIFT_SIZE + ((SHIFT_SET_SIZE + 3) >> 2)];
};
