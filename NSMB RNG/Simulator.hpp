#pragma once

#include <functional>
#include <iostream>
#include <unordered_set>
#include <vector>
#include <variant>

#include "BackgroundState.h"
#include "EventChecks.hpp"

enum class RngAction : uint8_t
{
	Do,
	Skip,
	EndOfLevel, // marker just to make reading action lists easier

	// meta
	FirstMeta,
	//Cached, // if sim function returned true: we know by memoization that there is a success path, but we didn't save the actual path
	Unchosen,
};
extern std::string rngActionNames[];
static inline std::ostream& operator << (std::ostream& os, const RngAction a)
{
	return os << rngActionNames[(int)a];
}

struct RngChoice
{
	int16_t frame = -1; // The frame on which this action was started (or would be started, if ignored)
	RngAction action = RngAction::Unchosen;
	uint8_t count = 0; // Be cautions of using count when background RNG is active
};
static_assert(sizeof(RngChoice) == 4);

//using BackgroundStateRef = std::reference_wrapper<const BackgroundState>;
//using SimVarData = std::variant<
//	std::monostate,
//	BackgroundStateRef>;
using SimulatorFunction = bool (*)(uint rng, RngChoice* currentChoice);//, SimVarData userData);

// Primary simulators
bool simulate_any_percent(uint rng, RngChoice* currentChoice);

// The general purpose is probably not a good idea. We'd end up re-implementing the entire game.
class BubbleStream
{
public:
	int spawnFrame;
	int despawnFrame;
};

struct RequiredEvent
{
	int frame;
	EventChecker checker;
};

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
