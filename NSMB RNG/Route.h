#pragma once

#include "RNGMethods.h"
#include "SimpleBackgroundState.h"
#include "ToadsState.h"
#include "types.h"

static const int STEP_LOAD_11 = 745;

extern byte valueToBits[];
const int UNCOMPRESSED_SIZE = 0x100000000 / 8;

// ???
struct SectionDefinition
{
	bool hasBackgroundRNG;
	int loadingSteps;
	int framesDuration;

};

struct RouteDefinition
{
	//int* initialRngList; // [UNCOMPRESSED_SIZE / sizeof(int)];
	std::vector<int (*)(int)> sections;
};

class StateList
{
public:
	std::vector<uint> list;
	StateList()
	{
		list.reserve(0x1000);
	}

	void Do(void (*funcPtr)(uint, std::vector<uint>&));
	void DoThreaded(void (*funcPtr)(uint, std::vector<uint>&));
};

// Individual levels
void Intro(uint v, std::vector<uint>& l);
void Level_11_abc(uint v, std::vector<uint>& l);

