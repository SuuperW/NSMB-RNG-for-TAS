#include <vector>

#include "RNGMethods.h"
#include "types.h"


int standardRNG(uint preStepRNG, int exclusiveMaxValue)
{
	return (exclusiveMaxValue * (nsmbStep(preStepRNG) & 0x7fff)) >> 15;
}
int postStandardRNG(uint postStepRNG, int exclusiveMaxValue)
{
	return (exclusiveMaxValue * (postStepRNG & 0x7fff)) >> 15;
}

// The return value is composed of two values.
// val & 0x7 is the powerup ID.
// bit 0x8 being set indicates that two RNG calls were used.
int postRedBlockPowerup(uint postRNG, bool allowMegas, bool allowMinis)
{
	// There are two arrays of powerups. One of them contains megas.
	// 0 = fire, 1 = mini, 2 = 1 - up, 3 = shell, 4 = mega
	byte powerupsNoMega[] = { 0, 0, 0, 3, 3, 3, 2, 1, 1, 1 };
	byte powerupsMega[] = { 0, 0, 3, 3, 4, 4, 4, 4, 1, 1 };
	byte* powerups = powerupsNoMega;
	int maxNonMini = 7;
	if (allowMegas)
	{
		powerups = powerupsMega;
		maxNonMini = 8;
	}

	// first rng calculation
	int powerupIndex = postStandardRNG(postRNG, 0x7fff);
	powerupIndex = powerupIndex % 10;
	int extraStep = 0;

	if (!allowMinis && powerups[powerupIndex] == ENEMY_POWERUP_MINI)
	{
		// If index is forbidden, there is another rng calculation.
		// This one is similar to the previous one, except it uses a lower mod value.
		uint rand = standardRNG(postRNG, 0x7fff);
		powerupIndex = rand % maxNonMini;
		extraStep = 1;
	}

	return powerups[powerupIndex] | (extraStep << 3);
}
RedBlockResult redBlockPowerup(uint initialRng, bool allowMegas, bool allowMinis)
{
	// There are two arrays of powerups. One of them contains megas.
	// 0 = fire, 1 = mini, 2 = 1 - up, 3 = shell, 4 = mega
	byte powerupsNoMega[] = { 0, 0, 0, 3, 3, 3, 2, 1, 1, 1 };
	byte powerupsMega[] = { 0, 0, 3, 3, 4, 4, 4, 4, 1, 1 };
	byte* powerups = powerupsNoMega;
	int maxNonMini = 7;
	if (allowMegas)
	{
		powerups = powerupsMega;
		maxNonMini = 8;
	}

	// first rng calculation
	uint rng = nsmbStep(initialRng);
	int powerupIndex = postStandardRNG(rng, 0x7fff);
	powerupIndex = powerupIndex % 10;

	if (!allowMinis && powerups[powerupIndex] == ENEMY_POWERUP_MINI)
	{
		// If index is forbidden, there is another rng calculation.
		// This one is similar to the previous one, except it uses a lower mod value.
		rng = nsmbStep(rng);
		uint rand = postStandardRNG(rng, 0x7fff);
		powerupIndex = rand % maxNonMini;
	}

	return { .powerup = powerups[powerupIndex], .outRng = rng };
}
int hammerBroPowerup(uint initialRNG, bool allowMegas)
{
	const byte powerupsNoMega[] = { 0, 0, 0, 1, 1, 1, 3, 3, 3, 2 };
	const byte powerupsYesMega[] = { 0, 0, 1, 1, 3, 3, 4, 4, 4, 4 };
	const int id = standardRNG(initialRNG, 10);
	return allowMegas ? powerupsYesMega[id] : powerupsNoMega[id];
}
int postHammerBroPowerup(uint postRng, bool allowMegas)
{
	const byte powerupsNoMega[] = { 0, 0, 0, 1, 1, 1, 3, 3, 3, 2 };
	const byte powerupsYesMega[] = { 0, 0, 1, 1, 3, 3, 4, 4, 4, 4 };
	const int id = postStandardRNG(postRng, 10);
	return allowMegas ? powerupsYesMega[id] : powerupsNoMega[id];
}

std::vector<uint> reverseStep(uint v)
{
	const uint m = 0x0019660D;
	const ulong twoP32 = 0x100000000;

	const uint bigStep = (uint)(twoP32 / m);
	const uint bigStepOffset = (uint)(twoP32 - (bigStep * m));

	uint tryMe = (v - nsmbStep(0)) / m;

	while (tryMe < 0x33333333)
	{
		uint result = nsmbStep(tryMe);
		// We added one so that we can easily check if r is within 1 of v.
		uint diff = result + 1 - v; // uint arithmetic may underflow

		if (diff <= 2)
			break;
		// Underflow, result was less than v: Get back above v.
		else if (diff >= 0x80000000)
			tryMe += 1;
		// Result was greater than v: Go to next value known to be before or at the next match.
		else
		{
			uint bigStepsCount = (diff + bigStepOffset - 1) / bigStepOffset;
			tryMe += bigStep * bigStepsCount;
		}

	}

	std::vector<uint> allResults;
	if (tryMe >= 0x33333333)
		return allResults;
	else
	{
		uint tryMeToo = tryMe;
		while (tryMeToo >= tryMe) // loop until tryMeToo overflows
		{
			if (nsmbStep(tryMeToo) == v)
				allResults.push_back(tryMeToo);

			tryMeToo += 0x33333333;
		}
		return allResults;
	}
}
std::vector<uint> getPrecedingStates(uint state, int precedingBy)
{
	std::vector<uint> results;
	results.push_back(state);
	while (precedingBy > 0)
	{
		std::vector<uint> backOneStep;
		for (uint v : results)
		{
			std::vector<uint> temp = reverseStep(v);
			backOneStep.insert(backOneStep.end(), temp.begin(), temp.end());
		}
		results = backOneStep;
		precedingBy--;
	}

	std::vector<uint> resultsMinusDeadEnds;
	for (uint v : results)
	{
		if (reverseStep(v).size() != 0)
			resultsMinusDeadEnds.push_back(v);
	}
	return resultsMinusDeadEnds;
}
