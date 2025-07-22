#pragma once

#include <vector>

#include "types.h"

const int STEPS_BRICK = 14;

uint nsmbStep(uint v);
uint nsmbStepP(uint* v);

int postStandardRNG(uint postStepRNG, int maxValue);
int standardRNG(uint preStepRNG, int maxValue);

const int ENEMY_POWERUP_FIRE = 0;
const int ENEMY_POWERUP_MINI = 1;
const int ENEMY_POWERUP_1UP = 2;
const int ENEMY_POWERUP_SHELL = 3;
const int ENEMY_POWERUP_MEGA = 4;

// The return value is composed of two values.
// val & 0x7 is the powerup ID.
// bit 0x8 being set indicates that two RNG calls were used.
int redBlockPowerup(uint initialRNG, bool allowMegas, bool allowMinis = false);
int postRedBlockPowerup(uint postRNG, bool allowMegas, bool allowMinis = false);
int hammerBroPowerup(uint initialRNG);

std::vector<uint> reverseStep(uint v);
std::vector<uint> getPrecedingStates(uint state, int precedingBy);
