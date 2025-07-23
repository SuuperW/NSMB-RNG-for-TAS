#include "Route.h"
#include "RNGMethods.h"
#include "ToadsState.h"
#include "types.h"

const byte* valueToBits = new byte[]{ 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80 };

void StateList::Do(void (*funcPtr)(uint, std::vector<uint>&))
{
	int nextProgressReport = 0x10000;
	std::cout << std::hex;

	std::vector<uint> resultList;
	resultList.reserve(0x1000);
	for (uint i = 0; i < list.size(); i++)
	{
		funcPtr(list[i], resultList);

		// Progress report
		if (i > nextProgressReport)
		{
			std::cout << nextProgressReport << "\n";
			nextProgressReport += 0x10000;
		}
	}

	std::swap(list, resultList);
}



void Intro(uint v, std::vector<uint>& l)
{
	l.push_back(predictOpeningCutsceneRNG(v));
}

void Level_11_abc(uint v, std::vector<uint>& l)
{
	uint required = v;
	// Load the level then die twice, each time the flying block must move left
	const int deathCount = (STEP_LOAD_11 + 2) * 2;
	for (int i = 0; i < deathCount; i++)
		required = nsmbStep(required);
	// Load the level again, this time with flying block
	for (int i = 0; i < STEP_LOAD_11 + 1; i++)
		required = nsmbStep(required);
	// We need the shell here.
	int powerup = postRedBlockPowerup(required, true, false);
	if (powerup != ENEMY_POWERUP_SHELL)
	{
		return;
	}
	// There is one required brick hit.
	for (int i = 0; i < STEPS_BRICK; i++)
		required = nsmbStep(required);
	// We will need the flying block to move to 1-4
	int endValue = nsmbStep(required);
	if (postStandardRNG(endValue, 3) == 1)
	{
		l.push_back(endValue);
	}
	// Options: 1 brick hit.
	for (int i = 0; i < STEPS_BRICK; i++)
		required = nsmbStep(required);
	endValue = nsmbStep(required);
	if (postStandardRNG(endValue, 3) == 1)
	{
		l.push_back(endValue);
	}
}
