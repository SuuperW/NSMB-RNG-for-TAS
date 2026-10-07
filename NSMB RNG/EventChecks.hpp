#pragma once

#include "types.h"

// no mega
uint broGivesMini(uint rng);
uint getsLeftOverworldMovement(uint rng);

bool doesStateGiveBlueFor12_100(uint rng);

uint doesStateGiveBlueFor12_any(uint rng);
uint getsShellFor1T_any(uint rng);
uint getsMovementAfter1T_any(uint rng);
uint getsMovementAfter51_any(uint rng);
uint getsShellFor53_any(uint rng);
uint getsGoodSkeet82(uint rng);
uint getsShellFor83(uint rng);
uint getsMovementAfter8C(uint rng);

/// <summary>
/// Input: Starting RNG state.
/// Output: If success, ending RNG state. Otherwise 0.
/// </summary>
using EventChecker = uint (*)(uint);
extern EventChecker allEventsAny[9];
