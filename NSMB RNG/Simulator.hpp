#pragma once

#include <vector>

#include "BackgroundState.h"
#include "EventChecks.hpp"

class BubbleStream
{
public:
	int spawnFrame;
	int despawnFrame;
};

class RequiredEvent
{
public:
	int frame;
	EventChecker checker;
};

/// <summary>
/// Input: Starting RNG state.
/// Output: If success, ending RNG state. Otherwise 0.
/// </summary>
using SegmentSimulator = std::vector<uint> (*)(uint);

std::vector<uint> Simulate81EndTo82End(uint rng);

// The general purpose is probably not a good idea. We'd end up re-implementing the entire game.
class GeneralSimulator
{
public:
	int frameCount;
	int loadingRngCalls;
	std::vector<int> fixedRngFrames;

	std::vector<BubbleStream> bubbles;
	bool hasInventory;
	bool hasBackgroundRng;

	std::vector<int> optionalRngFrames; // double jumps can be much more complicated

	std::vector<RequiredEvent> requiredEvents;

	uint check(uint rng);

private:
	int _rngCalls;
	int _currentFrame;
	uint _rngState;

	int _fixedRngIndex;
	int _eventIndex;

	BackgroundState _background;

	void FrameAdvance();
};
