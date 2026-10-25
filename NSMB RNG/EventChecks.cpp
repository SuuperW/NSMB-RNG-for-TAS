#include "EventChecks.hpp"

#include "RNGMethods.h"
#include "Simulator.hpp"

uint broGivesMini(uint rng)
{
	rng = nsmbStep(rng);
	return (postHammerBroPowerup(rng, false) == ENEMY_POWERUP_MINI) ? rng : 0;
}
uint getsLeftOverworldMovement(uint rng)
{
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 0)
		return 0;
	return rng;
}

bool doesStateGiveBlueFor12_100(uint rng)
{
	// First, the two red blocks must move
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 0)
		return false;
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 3) != 1)
		return false;
	// Then, load 1-2 and wait until red ? spawns.
	// Fortunately, the red ? spawns 2 frames before earliest possible RNG-ed BG call.
	for (int i = 0; i < 2554; i++)
		rng = nsmbStep(rng);

	RedBlockResult rbr = redBlockPowerup(rng, false, false);
	return rbr.powerup == ENEMY_POWERUP_SHELL;
}

uint doesStateGiveBlueFor12_any(uint rng)
{
	// First, the two red blocks must move
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 0)
		return 0;
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 3) != 0)
		return 0;
	// Then, load 1-2 and wait until red ? spawns.
	// Fortunately, the red ? spawns 2 frames before earliest possible RNG-ed BG call.
	for (int i = 0; i < 2554; i++)
		rng = nsmbStep(rng);

	RedBlockResult rbr = redBlockPowerup(rng, false, false);
	bool success = rbr.powerup == ENEMY_POWERUP_SHELL;
	if (success) return rbr.outRng;
	else return 0;
}
uint getsShellFor1T_any(uint rng)
{
	// First, the red block must move
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 3) != 0)
		return 0;
	// Then, load 1-T
	for (int i = 0; i < 1; i++) // just inventory!
		rng = nsmbStep(rng);

	RedBlockResult rbr = redBlockPowerup(rng, false, false);
	bool success = rbr.powerup == ENEMY_POWERUP_SHELL;
	if (success) return rbr.outRng;
	else return 0;
}
uint getsMovementAfter1T_any(uint rng)
{
	// spawn
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 4) != 1)
		return 0;
	// move
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 0)
		return 0;

	return rng;
}
uint getsMovementAfter51_any(uint rng)
{
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 4) != 3)
		return 0;
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 0)
		return 0;

	return rng;
}
uint getsShellFor53_any(uint rng)
{
	// movement
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 3) != 1)
		return 0;
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 1)
		return 0;
	// load 5-3
	for (int i = 0; i < 5838; i++)
		rng = nsmbStep(rng);

	RedBlockResult rbr = redBlockPowerup(rng, false, false);
	bool success = rbr.powerup == ENEMY_POWERUP_SHELL;
	if (success) return rbr.outRng;
	else return 0;
}
uint getsGoodSkeet82(uint rng)
{
	rng = nsmbStep(rng);
	bool success = postStandardRNG(rng, 17) == 16;
	return success ? rng : 0;
}
uint getsShellFor83(uint rng)
{
	// movement
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 0)
		return 0;
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 1)
		return 0;
	// load 8-3
	for (int i = 0; i < 304; i++)
		rng = nsmbStep(rng);

	rng = nsmbStep(rng);
	int powerup = postHammerBroPowerup(rng, false);
	bool success = powerup == ENEMY_POWERUP_SHELL;
	if (success) return rng;
	else return 0;
}
uint getsMovementAfter8C(uint rng)
{
	// spawn
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 8) != 0)
		return 0;
	// movement
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 0)
		return 0;

	return rng;
}

uint simulationChecks(uint rng)
{
	return 1;
	//std::vector<uint> simOutput;
	//simOutput = simulate81EndTo82End(rng);
	//if (simOutput.size() == 0) return 0;
	//else return 1;
}

EventChecker allEventsAny[9] = {
	doesStateGiveBlueFor12_any,
	getsShellFor1T_any,
	getsMovementAfter1T_any,
	getsMovementAfter51_any,
	getsShellFor53_any,
	//getsGoodSkeet82,
	getsShellFor83,
	getsMovementAfter8C,
	broGivesMini,
	simulationChecks,
};
