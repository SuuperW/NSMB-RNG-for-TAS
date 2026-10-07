#pragma once

#include <vector>

#include "types.h"

const int STEPS_BRICK = 14;

static inline uint nsmbStep(uint v)
{
	ulong r = ((ulong)0x0019660D * v + (uint)0x3C6EF35F);
	return (r + (r >> 32)) & 0xffffffff;
}
static inline uint nsmbStep(uint v, int count)
{
	for (int i = 0; i < count; i++) v = nsmbStep(v);
	return v;
}
static inline uint nsmbStepP(uint* v)
{
	ulong r = ((ulong)0x0019660D * *v + (uint)0x3C6EF35F);
	*v = (r + (r >> 32)) & 0xffffffff;
	return *v;
}

int postStandardRNG(uint postStepRNG, int exclusiveMaxValue);
int standardRNG(uint preStepRNG, int exclusiveMaxValue);

const int ENEMY_POWERUP_FIRE = 0;
const int ENEMY_POWERUP_MINI = 1;
const int ENEMY_POWERUP_1UP = 2;
const int ENEMY_POWERUP_SHELL = 3;
const int ENEMY_POWERUP_MEGA = 4;

struct RedBlockResult
{
	int powerup;
	uint outRng;
};

RedBlockResult redBlockPowerup(uint initialRNG, bool allowMegas, bool allowMinis = false);
// The return value is composed of two values.
// val & 0x7 is the powerup ID.
// bit 0x8 being set indicates that two RNG calls were used.
int postRedBlockPowerup(uint postRNG, bool allowMegas, bool allowMinis = false);
int hammerBroPowerup(uint initialRNG, bool allowMegas);
int postHammerBroPowerup(uint postRng, bool allowMegas);

std::vector<uint> reverseStep(uint v);
std::vector<uint> getPrecedingStates(uint state, int precedingBy);
