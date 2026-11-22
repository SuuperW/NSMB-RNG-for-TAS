#include "Simulator.hpp"

#include <bit>
#include <unordered_map>

#include "Broozer.hpp"
#include "EventChecks.hpp"
#include "LavaBubble.hpp"
#include "loads.hpp"
#include "RNGMethods.h"
#include "StateSet.h"
#include "ToadsState.h"
#include "WaterSimulator83.hpp"

std::string rngActionNames[] = { "Do", "Skip", "EndOfLevel", "_Meta_", "Chached", "Unchosen", "Invalid" };

#define MEMO(funcName) bool funcName(uint rng, RngChoice* currentChoice)\
{\
	static StateSet memo;\
	if (currentChoice->action == RngAction::Unchosen)\
	{\
		if (memo.containsState(rng))\
		{\
			return false;\
		}\
	}\
	bool result = _## funcName(rng, currentChoice);\
	if (!result) memo.addState(rng);\
	return result;\
}
// If we cached success:
// currentChoice->action = RngAction::Cached;
// return true;

// Commone code at the start of simulator functions.
#define CHOICE_SETUP RngChoice* nextChoice = currentChoice + 1;\
bool unchosen = currentChoice->action == RngAction::Unchosen;

uint GeneralSimulator::check(uint startingRng)
{
	// setup
	_currentFrame = 0;
	_rngCalls = 0;
	_fixedRngIndex = 0;
	_eventIndex = 0;
	_rngState = startingRng;
	_background = BackgroundState();
	_background.hasBackgroundRNG = hasBackgroundRng;
	_background.inventoryOccupied = hasInventory;

	if (fixedRngFrames[fixedRngFrames.size() - 1] != INT_MAX)
		fixedRngFrames.push_back(INT_MAX);

	// inventory
	_rngState = _background.startLevel(_rngState, AreaEntryMethod::NormalLoad);

	// tiles
	for (int i = 0; i < loadingRngCalls; i++)
		_rngState = nsmbStep(_rngState);
	_rngCalls += loadingRngCalls;

	// inventory is the first thing that starts
	_rngState = _background.advanceMultiple(_rngState, -_background.getFrames());

	for (int i = 0; i < frameCount; i++)
	{
		FrameAdvance();
	}

	return _rngState;
}

void GeneralSimulator::FrameAdvance()
{
	// background
	_rngState = _background.advanceState(_rngState);

	// optionals probably go here
	// so do required events

	// skeeter (fixed rng for now), bubbles
	// things probably happen in spawn order
	while (fixedRngFrames[_fixedRngIndex] == _currentFrame)
	{
		_fixedRngIndex++;
		_rngState = nsmbStep(_rngState);
	}
	for (int i = 0; i < bubbles.size(); i++)
	{
		int bubbleFrame = bubbles[i].spawnFrame - _currentFrame;
		if (bubbleFrame > 0 && bubbles[i].despawnFrame < _currentFrame && (bubbleFrame % 16) == 0)
		{
			_rngState = nsmbStep(_rngState);
			_rngState = nsmbStep(_rngState);
		}
	}

	_currentFrame++;
}

// 8-Castle: optional DJ at 749-750 / next jump
// and around 903
// and in last room

// 8-Tower: optional double jump at 1015
// probably optional DJ at end after BJR kill

constexpr int START_FRAMES_8C_BOSS = 1009;
bool _simulate8Castle_end(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	rng = bg.advanceUntil(rng, 593);
	// screen shakes
	for (int i = 0; i < 19; i++)
	{
		rng = bg.advanceState(rng);
		rng = nsmbStep(rng);
	}
	rng = bg.advanceMultiple(rng, 319 - 4);
	// blocks break
	for (int i = 0; i < 12; i++)
	{
		rng = bg.advanceMultiple(rng, 5);
		rng = nsmbStep(rng, 13);
	}
	for (int i = 0; i < 2; i++)
	{
		rng = bg.advanceMultiple(rng, 5);
		rng = nsmbStep(rng, 10);
	}
	rng = bg.advanceMultiple(rng, 139);
	// screen shakes
	for (int i = 0; i < 54; i++)
	{
		rng = bg.advanceState(rng);
		rng = nsmbStep(rng);
	}
	rng = bg.advanceMultiple(rng, 6);
	rng = nsmbStep(rng, 8); // dry bowser defeat
	rng = bg.advanceMultiple(rng, 255 - 7);
	// blocks break
	for (int i = 0; i < 4; i++)
	{
		rng = bg.advanceMultiple(rng, 8);
		rng = nsmbStep(rng, 13);
	}
	rng = bg.advanceMultiple(rng, 318);

	// check spawn + movement
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 8) != 0)
		return false;
	rng = nsmbStep(rng, 436); // screen shake on world map
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 0)
		return false;

	currentChoice->action = RngAction::EndOfLevel;
	currentChoice->frame = 1929;

	// next level
	//bool success = simulate8Castle(rng, nextChoice);
	//if (!success && unchosen) currentChoice->action = RngAction::Unchosen;
	//return success;
	return true;
}
bool _simulate8Castle_lastDJ(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	rng = bg.advanceUntil(rng, 1182 - START_FRAMES_8C_BOSS);
	// optional dobule jump
	currentChoice->frame = 1182;
	if (unchosen || currentChoice->action == RngAction::Do)
	{
		uint doRng = nsmbStep(rng);
		currentChoice->action = RngAction::Do;
		bool success = _simulate8Castle_end(doRng, nextChoice, bg);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate8Castle_end(rng, nextChoice, bg);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
bool _simulate8Castle_boss(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// load level
	BackgroundState bg;
	bg.hasBackgroundRNG = false;
	bg.inventoryOccupied = true;
	rng = bg.startLevel(rng, AreaEntryMethod::NormalLoad);
	// no tiles

	rng = bg.advanceUntil(rng, 1032 - START_FRAMES_8C_BOSS);
	rng = nsmbStep(rng); // wall jump

	int doubleJumpFrames[] = { 1078, 1130 };
	// unimplemented option: technically there are other possible timings for the double jumps
	
	RngChoice* originalChoice = currentChoice;
	for (int i = 0; i < std::size(doubleJumpFrames); i++)
	{
		rng = bg.advanceUntil(rng, doubleJumpFrames[i] - START_FRAMES_8C_BOSS);
		currentChoice->frame = doubleJumpFrames[i];

		// option 1: don't do the double jump
		if (unchosen || currentChoice->action == RngAction::Skip)
		{
			currentChoice->action = RngAction::Skip;
			bool success = _simulate8Castle_lastDJ(rng, nextChoice, bg);
			if (success || !unchosen) return success;
		}

		// option 2: do
		currentChoice->action = RngAction::Do;
		rng = nsmbStep(rng);
		currentChoice = nextChoice;
		nextChoice = currentChoice + 1;
	}

	// this is for all double jumps taken
	bool success = _simulate8Castle_lastDJ(rng, currentChoice, bg);
	if (success) return true;

	if (unchosen) { RngChoice* c = originalChoice; while (c < nextChoice) { c->action = RngAction::Unchosen; c++; } }
	return false;
}
inline bool _simulate8Castle(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// load level
	BackgroundState bg;
	bg.hasBackgroundRNG = false;
	bg.inventoryOccupied = true;
	rng = bg.startLevel(rng, AreaEntryMethod::NormalLoad);
	// no tiles

	rng = bg.advanceUntil(rng, 301);
	LavaBubble bubbleA(0x47000, 0x4800);
	rng = bubbleA.frameAdvance(rng);
	while (bg.getFrames() < 369)
	{
		rng = bg.advanceState(rng);
		rng = bubbleA.frameAdvance(rng);
	}
	LavaBubble bubbleB(0x67000, 0x5400);
	while (bg.getFrames() < 429)
	{
		rng = bg.advanceState(rng);
		rng = bubbleA.frameAdvance(rng);
		rng = bubbleB.frameAdvance(rng);
	}
	// bubbleA despawns
	while (bg.getFrames() < 498)
	{
		rng = bg.advanceState(rng);
		rng = bubbleB.frameAdvance(rng);
	}
	// bubbleB despawns
	rng = bg.advanceUntil(rng, 509);
	bubbleA = LavaBubble(0x57000, 0x4e00);
	while (bg.getFrames() < 602)
	{
		rng = bg.advanceState(rng);
		rng = bubbleA.frameAdvance(rng);
	}
	bubbleB = LavaBubble(0x37000, 0x4000);
	while (bg.getFrames() < 638)
	{
		rng = bg.advanceState(rng);
		rng = bubbleA.frameAdvance(rng);
		rng = bubbleB.frameAdvance(rng);
	}
	// bubbleA despawns
	while (bg.getFrames() < 679)
	{
		rng = bg.advanceState(rng);
		rng = bubbleB.frameAdvance(rng);
	}
	rng = bg.advanceState(rng);
	rng = nsmbStep(rng); // double jump on rope
	rng = bubbleB.frameAdvance(rng);
	while (bg.getFrames() < 736)
	{
		rng = bg.advanceState(rng);
		rng = bubbleB.frameAdvance(rng);
	}
	bubbleA = LavaBubble(0x57000, 0x4e00);
	while (bg.getFrames() < 738)
	{
		rng = bg.advanceState(rng);
		rng = bubbleB.frameAdvance(rng);
		rng = bubbleA.frameAdvance(rng);
	}
	// bubbleB despawns
	// unimplemented option: double jump at 749 or 782, then 814
	while (bg.getFrames() < 772)
	{
		rng = bg.advanceState(rng);
		rng = bubbleA.frameAdvance(rng);
	}
	bubbleB = LavaBubble(0x47000, 0x4800);
	while (bg.getFrames() < 830)
	{
		rng = bg.advanceState(rng);
		rng = bubbleA.frameAdvance(rng);
		rng = bubbleB.frameAdvance(rng);
	}
	LavaBubble bubbleC(0x67000, 0x5400);
	while (bg.getFrames() < 879)
	{
		rng = bg.advanceState(rng);
		rng = bubbleA.frameAdvance(rng);
		rng = bubbleB.frameAdvance(rng);
		rng = bubbleC.frameAdvance(rng);
	}
	// bubbleA despawns
	while (bg.getFrames() < 898)
	{
		rng = bg.advanceState(rng);
		rng = bubbleB.frameAdvance(rng);
		rng = bubbleC.frameAdvance(rng);
	}
	bubbleA = LavaBubble(0x77000, 0x5a00);
	// unimplemented option: double jump at 903 instead of at rope later
	while (bg.getFrames() < 906)
	{
		rng = bg.advanceState(rng);
		rng = bubbleB.frameAdvance(rng);
		rng = bubbleC.frameAdvance(rng);
		rng = bubbleA.frameAdvance(rng);
	}
	// bubbleB despawns
	while (bg.getFrames() < 931)
	{
		rng = bg.advanceState(rng);
		rng = bubbleC.frameAdvance(rng);
		rng = bubbleA.frameAdvance(rng);
	}
	rng = bg.advanceState(rng);
	rng = nsmbStep(rng); // double jump at rope
	rng = bubbleC.frameAdvance(rng);
	rng = bubbleA.frameAdvance(rng);
	while (bg.getFrames() < 953)
	{
		rng = bg.advanceState(rng);
		rng = bubbleC.frameAdvance(rng);
		rng = bubbleA.frameAdvance(rng);
	}
	// bubbleC despawns
	while (bg.getFrames() < 1007)
	{
		rng = bg.advanceState(rng);
		rng = bubbleA.frameAdvance(rng);
	}
	// door
	rng = bg.advanceMultiple(rng, 79);

	return _simulate8Castle_boss(rng, currentChoice); // we made no rng choices here yet
}
MEMO(simulate8Castle)

bool _simulate84_end(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	rng = bg.advanceMultiple(rng, 482); // after flagpole

	// check red block movement
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 0)
		return false;

	currentChoice->action = RngAction::EndOfLevel;
	currentChoice->frame = 1316;

	// next level
	bool success = simulate8Castle(rng, nextChoice);
	if (!success && unchosen) currentChoice->action = RngAction::Unchosen;
	return success;
}
bool _simulate84_lastDJ(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	if (bg.getFrames() < 185)
	{
		// brick break
		rng = bg.advanceUntil(rng, 185);
		rng = nsmbStep(rng, 14);
	}

	rng = bg.advanceUntil(rng, 1316);
	// optional dobule jump
	currentChoice->frame = 1316;
	if (unchosen || currentChoice->action == RngAction::Do)
	{
		uint doRng = nsmbStep(rng);
		currentChoice->action = RngAction::Do;
		bool success = _simulate84_end(doRng, nextChoice, bg);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate84_end(rng, nextChoice, bg);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
inline bool _simulate84(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// load level
	BackgroundState bg;
	bg.hasBackgroundRNG = false;
	bg.inventoryOccupied = true;
	rng = bg.startLevel(rng, AreaEntryMethod::NormalLoad);
	rng = nsmbStep(rng, TILES_84_MAIN);

	int doubleJumpFrames[] = { 86, 142, 243, 296, 371, 439, 563, 583, 635, 720 };
	// To avoid having 2^11 checks, only the last double jump may be done if any prior one was skipped. That should cover all states.
	// unimplemented option: technically there are other possible timings for the double jumps
	
	RngChoice* originalChoice = currentChoice;
	for (int i = 0; i < 2; i++)
	{
		rng = bg.advanceUntil(rng, doubleJumpFrames[i]);
		currentChoice->frame = doubleJumpFrames[i];

		// option 1: don't do the double jump
		if (unchosen || currentChoice->action == RngAction::Skip)
		{
			currentChoice->action = RngAction::Skip;
			bool success = _simulate84_lastDJ(rng, nextChoice, bg);
			if (success || !unchosen) return success;
		}

		// option 2: do
		currentChoice->action = RngAction::Do;
		rng = nsmbStep(rng);
		currentChoice = nextChoice;
		nextChoice = currentChoice + 1;
	}

	// brick break
	rng = bg.advanceUntil(rng, 185);
	rng = nsmbStep(rng, 14);

	for (int i = 2; i < std::size(doubleJumpFrames); i++)
	{
		rng = bg.advanceUntil(rng, doubleJumpFrames[i]);
		currentChoice->frame = doubleJumpFrames[i];

		// option 1: don't do the double jump
		if (unchosen || currentChoice->action == RngAction::Skip)
		{
			currentChoice->action = RngAction::Skip;
			bool success = _simulate84_lastDJ(rng, nextChoice, bg);
			if (success || !unchosen) return success;
		}

		// option 2: do
		currentChoice->action = RngAction::Do;
		rng = nsmbStep(rng);
		currentChoice = nextChoice;
		nextChoice = currentChoice + 1;
	}

	// this is for all double jumps taken
	bool success = _simulate84_lastDJ(rng, currentChoice, bg);
	if (success) return true;

	if (unchosen) { RngChoice* c = originalChoice; while (c < nextChoice) { c->action = RngAction::Unchosen; c++; } }
	return false;
}
MEMO(simulate84)

bool _simulate83_end(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	rng = bg.advanceMultiple(rng, 482); // after flagpole

	// no checks, but the red block with only 1 option calls RNG to choose among its 1 option
	rng = nsmbStep(rng);

	currentChoice->action = RngAction::EndOfLevel;
	currentChoice->frame = 4063;

	// next level
	bool success = simulate84(rng, nextChoice);
	if (!success && unchosen) currentChoice->action = RngAction::Unchosen;
	return success;
}
bool _simulate83_endArea(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP
	constexpr int START_FRAME = 3947;

	// load area
	BackgroundState bg;
	bg.hasBackgroundRNG = false;
	bg.inventoryOccupied = true;
	rng = bg.startLevel(rng, AreaEntryMethod::PipeSide);
	rng = nsmbStep(rng, TILES_83_MAIN);

	rng = bg.advanceUntil(rng, 3953 - START_FRAME);
	rng = nsmbStep(rng); // wall jump

	rng = bg.advanceUntil(rng, 4063 - START_FRAME);
	// optional dobule jump
	currentChoice->frame = 4063;
	if (unchosen || currentChoice->action == RngAction::Do)
	{
		uint doRng = nsmbStep(rng);
		currentChoice->action = RngAction::Do;
		bool success = _simulate83_end(doRng, nextChoice, bg);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate83_end(rng, nextChoice, bg);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
inline bool _simulate83(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// load level
	BackgroundState bg;
	bg.hasBackgroundRNG = false;
	bg.inventoryOccupied = false;
	rng = bg.startLevel(rng, AreaEntryMethod::NormalLoad);
	rng = nsmbStep(rng, TILES_83_MAIN);

	rng = bg.advanceUntil(rng, 0); // should be nothing until we get shell
	rng = nsmbStep(rng); // hammer bro
	rng = nsmbStep(rng, 14); // brick
	rng = nsmbStep(rng); // hammer bro powerup
	if (postHammerBroPowerup(rng, false) != ENEMY_POWERUP_SHELL)
		return false;

	rng = bg.advanceUntil(rng, 81);
	bg.beginPlaceInventory();
	rng = bg.advanceUntil(rng, 106);
	rng = bg.advanceMultiple(rng, 33); // pipe entry

	// choices of when to scroll the camera
	BackgroundStateWithRng bgWithState = get83BgFirstPart(rng);
	if (unchosen || standard83.checkChoice(currentChoice))
	{
		WaterSimulator83 sim(standard83, bgWithState);
		uint rng2 = sim.run();
		nextChoice = standard83.choiceReport(currentChoice);
		bool success = _simulate83_endArea(rng2, nextChoice);
		if (success) return true;
		if (unchosen) { RngChoice* c = currentChoice; while (c < nextChoice) { c->action = RngAction::Unchosen; c++; } }
	}
	if (unchosen || moreBubbles4_83.checkChoice(currentChoice))
	{
		WaterSimulator83 sim(moreBubbles4_83, bgWithState);
		uint rng2 = sim.run();
		nextChoice = moreBubbles4_83.choiceReport(currentChoice);
		bool success = _simulate83_endArea(rng2, nextChoice);
		if (success) return true;
		if (unchosen) { RngChoice* c = currentChoice; while (c < nextChoice) { c->action = RngAction::Unchosen; c++; } }
	}

	return false;
}
MEMO(simulate83)

bool _simulate8Tower_end(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// simulation is already complete

	// checks
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 0)
		return false;
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 1)
		return false;

	currentChoice->action = RngAction::EndOfLevel;
	currentChoice->frame = 1478;

	// next level
	bool success = simulate83(rng, nextChoice);
	if (!success && unchosen) currentChoice->action = RngAction::Unchosen;
	return success;
}
bool _simulate8Tower_bjr(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// inventory for loading the bjr area
	rng = nsmbStep(rng);
	// one BJR call
	rng = nsmbStep(rng);

	// optional wall jump after kill
	currentChoice->frame = 1435;
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate8Tower_end(rng, nextChoice);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Do)
	{
		uint rng2 = nsmbStep(rng);
		currentChoice->action = RngAction::Do;
		bool success = _simulate8Tower_end(rng2, nextChoice);
		if (success) return true;
	}

	if (unchosen) { currentChoice->action = RngAction::Unchosen; }
	return false;
}
inline bool _simulate8Tower(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// no background RNG
	rng = nsmbStep(rng); // inventory (not occupied)
	// no tiles

	// hammer bro
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 3) == 0) // this is maybe for number of hammer throws between animation RNG?
		rng = nsmbStep(rng);
	rng = nsmbStep(rng);

	// two required wall jumps
	rng = nsmbStep(rng, 2);

	// optional double jump before doors
	currentChoice->frame = 1014;
	if (unchosen || currentChoice->action == RngAction::Do)
	{
		uint rng2 = nsmbStep(rng);
		currentChoice->action = RngAction::Do;
		bool success = _simulate8Tower_bjr(rng2, nextChoice);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate8Tower_bjr(rng, nextChoice);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
MEMO(simulate8Tower)

bool _simulate82_end_validate(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// simulation is already complete

	// checks
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 0)
		return false;

	currentChoice->action = RngAction::EndOfLevel;
	currentChoice->frame = 1657;

	// next level
	bool success = simulate8Tower(rng, nextChoice);
	if (!success && unchosen) currentChoice->action = RngAction::Unchosen;
	return success;
}
inline uint _simulate82_preSkeet(uint rng, BackgroundState& bg)
{
	// first load of level
	rng = nsmbStep(rng, 1 + TILES_82_MAIN);
	// load sub area
	rng = bg.startLevel(rng, AreaEntryMethod::PipeSide);
	for (int i = 0; i < TILES_82_SUB; i++)
		rng = nsmbStep(rng);
	// skeet in first area (it goes into wall instantly, so result doesn't matter)
	rng = nsmbStep(rng);
	// start BG RNG
	rng = bg.advanceUntil(rng, 0);
	// 18 bubbles, first after 15th BG RNG frame (2 calls per bubble), 16 frames apart
	rng = bg.advanceUntil(rng, 15);
	for (int bubble = 0; bubble < 8; bubble++)
	{
		rng = nsmbStep(rng);
		rng = nsmbStep(rng);
		rng = bg.advanceMultiple(rng, 16);
	}
	// 9th bubble
	rng = nsmbStep(rng);
	rng = nsmbStep(rng);
	rng = bg.advanceMultiple(rng, 4);
	// After 147 frames: skeet then remaining bubbles
	rng = nsmbStep(rng);
	rng = bg.advanceMultiple(rng, 12);
	// unimplemented option: we could let a 19th bubble spawn
	for (int bubble = 0; bubble < 9; bubble++)
	{
		rng = nsmbStep(rng);
		rng = nsmbStep(rng);
		rng = bg.advanceMultiple(rng, 16);
	}
	// Required wall jump
	rng = bg.advanceUntil(rng, 453);
	rng = nsmbStep(rng);
	// Goes for 511 frames in the first room
	rng = bg.advanceUntil(rng, 511);
	int roomStartFrames = bg.getFrames();
	// BG RNG does not reset on room change, just pauses
	// Goes for 125 frames in the second room
	rng = bg.advanceUntil(rng, roomStartFrames + 125);
	roomStartFrames = bg.getFrames();
	// Third room
	// After 163 frames: brick break (12 of them, 9 frames apart)
	rng = bg.advanceMultiple(rng, 163);
	for (int i = 0; i < 12; i++)
	{
		rng = nsmbStep(rng, 14);
		rng = bg.advanceMultiple(rng, 9);
	}
	// Goes for 389 frames in the third room
	rng = bg.advanceUntil(rng, roomStartFrames + 389);

	return rng;
}
inline uint _simulate82_postSkeet(uint rng, BackgroundState& bg)
{
	// Goes for 154 frames in the fourth room
	int roomStartFrames = bg.getFrames();
	rng = bg.advanceUntil(rng, roomStartFrames + 154);
	roomStartFrames = bg.getFrames();
	// the skeet in the 5th room
	rng = nsmbStep(rng);
	// After 253 frames: wall jump
	rng = bg.advanceMultiple(rng, 253);
	rng = nsmbStep(rng);
	// Goes for 274 frames in 5th room
	rng = bg.advanceUntil(rng, roomStartFrames + 274);
	roomStartFrames = bg.getFrames();
	// 1 more frame of BG RNG before unloading sub area
	rng = bg.advanceState(rng);
	// load main area again
	rng = nsmbStep(rng, 1 + TILES_82_MAIN);

	return rng;
}
inline bool _simulate82(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// simulate
	BackgroundState bg;
	bg.hasBackgroundRNG = true;
	bg.inventoryOccupied = false;

	rng = _simulate82_preSkeet(rng, bg);

	// check: the skeet we want
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 17) != 16)
		return false;
	// the other skeet in that room
	rng = nsmbStep(rng);
	
	rng = _simulate82_postSkeet(rng, bg);

	// option: double jump
	currentChoice->frame = 1657;
	if (unchosen || currentChoice->action == RngAction::Do)
	{
		uint doRng = nsmbStep(rng);
		currentChoice->action = RngAction::Do;
		bool success = _simulate82_end_validate(doRng, nextChoice);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate82_end_validate(rng, nextChoice);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
MEMO(simulate82)

bool _simulate81_end_validate(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// simulation is already complete

	// checks
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 0)
		return false;

	currentChoice->action = RngAction::EndOfLevel;
	currentChoice->frame = 1132;

	// next level
	bool success = simulate82(rng, nextChoice);
	if (!success && unchosen) currentChoice->action = RngAction::Unchosen;
	return success;
}
bool _simulate81_end_dj(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	// simulate to next choice: begin remove inventory at 264
	if (bg.getFrames() < 264)
	{
		rng = bg.advanceUntil(rng, 264);
		bg.beginRemoveInventory();
	}
	rng = bg.advanceUntil(rng, 264 + INVENTORY_REOMOVE_TIME);

	// optional double jump at end
	currentChoice->frame = 1131;
	if (unchosen || currentChoice->action == RngAction::Do)
	{
		uint doRng = nsmbStep(rng);
		currentChoice->action = RngAction::Do;
		bool success = _simulate81_end_validate(doRng, nextChoice);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate81_end_validate(rng, nextChoice);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
// TODO: both 81_do and 81_skip can do a double jump at frame ??? instead of the range given here
bool _simulate81_do(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	// simulate to next choice: first double jump was taken, optional double jump from 297-303 (can't do earlier one because it would be a triple)
	rng = bg.advanceUntil(rng, 264);
	bg.beginRemoveInventory();
	rng = bg.advanceUntil(rng, 298);

	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		// not doing DJ at all
		currentChoice->frame = 298;
		currentChoice->action = RngAction::Skip;
		bool success = _simulate81_end_dj(rng, nextChoice, bg);
		if (success) return true;
	}
	bool haveOptionForAfterInventory = bg.timeToNextRNG() <= 5; // this should actually always be true, because of inventory removal time
	if (haveOptionForAfterInventory && (unchosen || currentChoice->frame == 303))
	{
		// doing DJ after inventory timer
		BackgroundState do_bg = bg;
		uint doRng = do_bg.advanceMultiple(rng, 5);
		doRng = nsmbStep(doRng);
		currentChoice->frame = 303;
		currentChoice->action = RngAction::Do;
		bool success = _simulate81_end_dj(doRng, nextChoice, do_bg);
		if (success) return true;
	}
	if (unchosen || currentChoice->frame == 298)
	{
		// doing DJ before inventory timer
		uint doRng = nsmbStep(rng);
		currentChoice->frame = 298;
		currentChoice->action = RngAction::Do;
		bool success = _simulate81_end_dj(doRng, nextChoice, bg);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
bool _simulate81_skip(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	// simulate to next choice: first double jump was skipped, optional double jump from 174-181
	rng = bg.advanceUntil(rng, 174);

	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		// not doing DJ at all
		currentChoice->frame = 174;
		currentChoice->action = RngAction::Skip;
		bool success = _simulate81_end_dj(rng, nextChoice, bg);
		if (success) return true;
	}
	bool haveOptionForAfterInventory = bg.timeToNextRNG() <= 7;
	if (haveOptionForAfterInventory && (unchosen || currentChoice->frame == 181))
	{
		// doing DJ after inventory timer
		BackgroundState do_bg = bg;
		uint doRng = do_bg.advanceMultiple(rng, 7);
		doRng = nsmbStep(doRng);
		currentChoice->frame = 181;
		currentChoice->action = RngAction::Do;
		bool success = _simulate81_end_dj(doRng, nextChoice, do_bg);
		if (success) return true;
	}
	if (unchosen || currentChoice->frame == 174)
	{
		// doing DJ before inventory timer
		uint doRng = nsmbStep(rng);
		currentChoice->frame = 174;
		currentChoice->action = RngAction::Do;
		bool success = _simulate81_end_dj(doRng, nextChoice, bg);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
inline bool _simulate81(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// load 8-1: 655 tiles
	BackgroundState bg_rng;
	bg_rng.inventoryOccupied = true;
	rng = bg_rng.startLevel(rng, AreaEntryMethod::NormalLoad);
	rng = nsmbStep(rng, TILES_81);

	// optional double jump at frame 90
	rng = bg_rng.advanceUntil(rng, 90);
	currentChoice->frame = 90;

	if (unchosen || currentChoice->action == RngAction::Do)
	{
		uint doRng = nsmbStep(rng);
		currentChoice->action = RngAction::Do;
		bool success = _simulate81_do(doRng, nextChoice, bg_rng);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate81_skip(rng, nextChoice, bg_rng);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
MEMO(simulate81)

bool _simulate5Cannon_2(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	// simulate
	rng = bg.advanceUntil(rng, 690);

	// no options, no checks
	currentChoice->action = RngAction::EndOfLevel;
	currentChoice->frame = bg.getFrames();

	// next level
	bool success = simulate81(rng, nextChoice);
	if (!success && unchosen) currentChoice->action = RngAction::Unchosen;
	return success;
}
bool simulate5Cannon(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// setup
	BackgroundState bg_rng;
	bg_rng.hasBackgroundRNG = false;
	bg_rng.inventoryOccupied = true;
	rng = bg_rng.startLevel(rng, AreaEntryMethod::NormalLoad);
	// no tiles, no checks

	// option: double jump at frame 89
	rng = bg_rng.advanceUntil(rng, 89);
	currentChoice->frame = 89;

	if (unchosen || currentChoice->action == RngAction::Do)
	{
		uint doRng = nsmbStep(rng);
		currentChoice->action = RngAction::Do;
		bool success = _simulate5Cannon_2(doRng, nextChoice, bg_rng);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate5Cannon_2(rng, nextChoice, bg_rng);
		if (success) return true;
	}
	
	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
//MEMO(simulate5Cannon) Not enough stuff happening here to be worth a memo.

uint _simulate5GhostMain(uint rng)
{
	// load level
	BackgroundState bg;
	bg.hasBackgroundRNG = false;
	bg.inventoryOccupied = true;
	rng = bg.startLevel(rng, AreaEntryMethod::NormalLoad);
	// no tiles
	Broozer broozerA(0xA8000, true); // broozer at bottom
	broozerA.blockLeft = 0x6CFFF;
	Broozer broozerB(0xD8000, true); // broozer on stairs
	broozerB.blockRight = 0x134000;
	rng = broozerB.startWalking(rng);
	rng = broozerA.startWalking(rng);
	rng = bg.advanceUntil(rng, 0);

	int frame = -1; // broozers (and Mario) move 1 frame early
	rng = broozerB.frameAdvance(rng);
	rng = broozerA.frameAdvance(rng);
	broozerB.speedMultiplier = 3662; // yup, after
	frame++;

	// bottom Broozer attacks
	for (; frame < 4; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
	}
	rng = bg.advanceState(rng);
	rng = nsmbStep(rng); // wall jump
	rng = broozerB.frameAdvance(rng);
	rng = broozerA.frameAdvance(rng);
	frame++;
	for (; frame < 9; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
	}
	broozerA.beginAttack();
	rng = broozerA.frameAdvance(rng); // attack jump is 1 frame shorter than normal due to stairs
	broozerA.speedMultiplier = 3662;
	for (; frame < 43; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
	}
	broozerA.speedMultiplier = 0x1000;
	for (; frame < 46; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
	}
	// broozer on stairs attacks
	broozerB.beginAttack(-1);
	broozerB.speedMultiplier = 0x1000; // Somehow.
	// broozerB turns toward player with no delay because it is off-screen
	// lower one doesn't turn because it will stop within the 31-frame delay for on-screen
	broozerB.direction = 1;
	for (; frame < 70; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
	}
	rng = nsmbStep(rng); // hammer bro	
	for (; frame < 83; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
	}
	rng = broozerB.endAttack(rng);
	for (; frame < 84; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
	}
	rng = broozerA.endAttack(rng);
	for (; frame < 88; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
	}
	broozerB.beginAttack(1); // technically we have an option to delay this a little
	broozerB.speedMultiplier = 3662; // it begins attack in air above stairs

	for (; frame < 113; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
	}
	rng = broozerB.endAttack(rng);
	for (; frame < 147; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
	}
	rng = bg.advanceState(rng);
	rng = nsmbStep(rng); // bro item
	// check for mini
	if (postHammerBroPowerup(rng, false) != ENEMY_POWERUP_MINI)
		return 0;
	rng = broozerB.frameAdvance(rng);
	rng = broozerA.frameAdvance(rng);
	frame++;

	for (; frame < 177; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
	}
	rng = bg.advanceMultiple(rng, 42); // inventory timer goes during powerup animation
	for (; frame < 200; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
	}
	Broozer broozerC(0x150800, false); // broozer breaking the blocks
	rng = broozerC.startWalking(rng);
	for (; frame < 206; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
	}
	broozerB.beginAttack();
	for (; frame < 207; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
	}
	broozerC.beginAttack();
	broozerC.direction = 0; // some time during the attack jump
	for (; frame < 271; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
	}
	rng = broozerC.breakWall(rng);
	for (; frame < 287; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
	}
	rng = broozerB.endAttack(rng);
	for (; frame < 295; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
	}
	rng = bg.advanceState(rng);
	rng = nsmbStep(rng); // wall jump
	rng = broozerB.frameAdvance(rng);
	rng = broozerA.frameAdvance(rng);
	rng = broozerC.frameAdvance(rng);
	frame++;
	for (; frame < 310; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
	}
	rng = broozerC.breakWall(rng);
	for (; frame < 362; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
	}
	broozerC.direction = 1;
	for (; frame < 369; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
	}
	Broozer broozerG = Broozer(0x148000, false); // broozer on stairs
	rng = broozerA.startWalking(rng);
	for (; frame < 403; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
	}
	Broozer broozerD(0xA8000, false);
	broozerD.blockRight = 0xC4000;
	rng = broozerD.startWalking(rng); // broozer near blocks
	// unimplemented option: broozer near blocks can be spawned earlier, which makes it break 2 walls
	for (; frame < 362; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerA.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
	}
	// broozerA despawns
	for (; frame < 374; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
	}
	broozerG.beginAttack(1); // start position offset, delay attack 1f because it's in air above stairs
	broozerG.speedMultiplier = 3662;
	for (; frame < 379; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
	}
	rng = broozerC.endAttack(rng); // it will always leave home, minimum walk distance is exactly that distance; then despawn during next walk
	for (; frame < 451; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
	}
	broozerD.beginAttack();
	broozerD.direction = 1;
	broozerD.blockRight += 0x10000;
	for (; frame < 456; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
	}
	Broozer broozerE(0x108000, false); // broozer on steep stairs
	rng = broozerE.startWalking(rng);
	for (; frame < 461; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerE.frameAdvance(rng);
	}
	broozerG.direction = 0;
	for (; frame < 462; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerE.frameAdvance(rng);
	}
	broozerE.speedMultiplier = 2896;
	for (; frame < 464; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerE.frameAdvance(rng);
	}
	broozerE.beginAttack();
	broozerE.direction = 0;
	for (; frame < 476; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerE.frameAdvance(rng);
	}
	// broozerB despawns
	for (; frame < 477; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerE.frameAdvance(rng);
	}
	rng = broozerG.endAttack(rng);
	for (; frame < 487; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerE.frameAdvance(rng);
	}
	rng = bg.advanceState(rng);
	rng = broozerC.frameAdvance(rng);
	rng = broozerD.frameAdvance(rng);
	rng = broozerD.breakWall(rng);
	rng = broozerG.frameAdvance(rng);
	rng = broozerE.frameAdvance(rng);
	frame++;
	for (; frame < 525; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerE.frameAdvance(rng);
	}
	rng = broozerD.endAttack(rng);
	for (; frame < 527; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerE.frameAdvance(rng);
	}
	broozerB = Broozer(0x138000, true); // broozer on the normal path
	broozerB.blockLeft = 0xfcfff;
	broozerB.blockRight = 0x134000; // yes, it starts inside a block
	rng = broozerB.startWalking(rng);
	for (; frame < 542; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerE.frameAdvance(rng);
		rng = broozerB.frameAdvance(rng);
	}
	// broozerE stunned by ground pound
	for (; frame < 546; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerE.frameAdvance(rng);
		rng = broozerB.frameAdvance(rng);
	}
	broozerB.beginAttack();
	for (; frame < 556; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerB.frameAdvance(rng);
	}
	Broozer broozerF(0x108000, false); // the one that opens the secret
	rng = broozerF.startWalking(rng);
	for (; frame < 559; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerF.frameAdvance(rng);
	}
	broozerF.beginAttack();
	broozerF.direction = 0;
	for (; frame < 560; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerC.frameAdvance(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerF.frameAdvance(rng);
	}
	// broozerC despawns
	for (; frame < 573; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerF.frameAdvance(rng);
	}
	rng = broozerB.endAttack(rng);
	for (; frame < 580; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerF.frameAdvance(rng);
	}
	rng = broozerF.breakWall(rng);
	for (; frame < 606; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerF.frameAdvance(rng);
	}
	// Idk why, but: broozerE.x -= 90; Doesn't matter though.
	rng = broozerE.endAttack(rng); // wasn't attacking, but homeX gets updated after end of stun
	rng = bg.advanceState(rng);
	rng = nsmbStep(rng); // wall jump
	rng = broozerD.frameAdvance(rng);
	rng = broozerG.frameAdvance(rng);
	rng = broozerB.frameAdvance(rng);
	rng = broozerF.frameAdvance(rng);
	frame++;
	for (; frame < 615; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerE.frameAdvance(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerF.frameAdvance(rng);
	}
	rng = broozerF.breakWall(rng);
	// unimplemented option: we could have an option of two double jumps somewhere in here
	for (; frame < 654; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerE.frameAdvance(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerF.frameAdvance(rng);
	}
	rng = broozerF.breakWall(rng);
	for (; frame < 692; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerE.frameAdvance(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerF.frameAdvance(rng);
	}
	rng = broozerF.breakWall(rng);
	for (; frame < 731; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerE.frameAdvance(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerF.frameAdvance(rng);
	}
	rng = broozerF.breakWall(rng);
	for (; frame < 751; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerE.frameAdvance(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerF.frameAdvance(rng);
	}
	rng = bg.advanceState(rng);
	rng = nsmbStep(rng); // required wall jump
	rng = broozerD.frameAdvance(rng);
	rng = broozerG.frameAdvance(rng);
	rng = broozerE.frameAdvance(rng);
	rng = broozerB.frameAdvance(rng);
	rng = broozerF.frameAdvance(rng);
	for (; frame < 769; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerE.frameAdvance(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerF.frameAdvance(rng);
	}
	rng = broozerF.breakWall(rng);
	for (; frame < 814; frame++)
	{
		rng = bg.advanceState(rng);
		rng = broozerD.frameAdvance(rng);
		rng = broozerG.frameAdvance(rng);
		rng = broozerE.frameAdvance(rng);
		rng = broozerB.frameAdvance(rng);
		rng = broozerF.frameAdvance(rng);
	}
	// door; background state continues
	rng = bg.advanceMultiple(rng, 78);

	return rng;
}
inline bool _simulate5Ghost(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	rng = _simulate5GhostMain(rng);
	if (rng == 0) return false;

	// load elevator area
	BackgroundState bg;
	bg.hasBackgroundRNG = false;
	bg.inventoryOccupied = true;
	rng = bg.startLevel(rng, AreaEntryMethod::NormalLoad);
	// no tiles
	rng = bg.advanceUntil(rng, 0);

	constexpr int ELEVATOR_START = 816;
	rng = bg.advanceUntil(rng, 894 - ELEVATOR_START);
	rng = nsmbStep(rng); // wall jump
	rng = bg.advanceUntil(rng, 156);
	rng = nsmbStep(rng); // wall jump
	rng = bg.advanceUntil(rng, 236);
	rng = nsmbStep(rng); // wall jump
	rng = bg.advanceUntil(rng, 311);
	rng = nsmbStep(rng); // wall jump
	rng = bg.advanceUntil(rng, 388);
	rng = nsmbStep(rng); // wall jump
	rng = bg.advanceUntil(rng, 1283 - ELEVATOR_START);
	rng = nsmbStep(rng); // wall jump
	rng = bg.advanceUntil(rng, 1429 - ELEVATOR_START);
	rng = nsmbStep(rng); // wall jump
	rng = bg.advanceUntil(rng, 1507 - ELEVATOR_START);
	rng = nsmbStep(rng); // wall jump
	rng = bg.advanceUntil(rng, 1569 - ELEVATOR_START);
	// door
	rng = bg.advanceMultiple(rng, 79);

	// end area
	bg = BackgroundState();
	bg.hasBackgroundRNG = false;
	bg.inventoryOccupied = true;
	rng = bg.startLevel(rng, AreaEntryMethod::DoorNormal);
	rng = nsmbStep(rng, TILES_5G_END);
	rng = bg.advanceUntil(rng, 616);

	// no options
	currentChoice->action = RngAction::EndOfLevel;
	currentChoice->frame = 1701;

	bool success = simulate5Cannon(rng, nextChoice);
	if (!success && unchosen) currentChoice->action = RngAction::Unchosen;
	return success;
}
MEMO(simulate5Ghost)

bool _simulate53_end(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	bg.hasBackgroundRNG = false; // stops at flagpole, only inventory continues
	rng = bg.advanceMultiple(rng, 482);

	// check hammer bro movement
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 3) != 0)
		return false;

	currentChoice->frame = 1191;
	currentChoice->action = RngAction::EndOfLevel;

	bool success = simulate5Ghost(rng, nextChoice);
	if (!success && unchosen) currentChoice->action = RngAction::Unchosen;
	return success;
}
bool _simulate53_part2(uint rng, RngChoice* currentChoice, BackgroundState& bg)
{
	CHOICE_SETUP

	rng = bg.advanceUntil(rng, 1191);

	// optional double jump at end
	currentChoice->frame = 1191;
	if (unchosen || currentChoice->action == RngAction::Do)
	{
		uint rng2 = nsmbStep(rng);
		currentChoice->action = RngAction::Do;
		bool success = _simulate53_end(rng2, nextChoice, bg);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate53_end(rng, nextChoice, bg);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
inline bool _simulate53(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// setup
	BackgroundState bg_rng;
	bg_rng.hasBackgroundRNG = true;
	bg_rng.inventoryOccupied = false;
	rng = bg_rng.startLevel(rng, AreaEntryMethod::NormalLoad);
	rng = nsmbStep(rng, TILES_53);

	// red block item check
	RedBlockResult red = redBlockPowerup(rng, false, false);
	rng = red.outRng;
	if (red.powerup != ENEMY_POWERUP_SHELL)
		return 0;

	// simulate to the choice
	rng = bg_rng.advanceUntil(rng, 119);
	bg_rng.beginPlaceInventory();
	rng = bg_rng.advanceUntil(rng, 120);
	rng = nsmbStep(rng); // wall jump
	rng = bg_rng.advanceUntil(rng, 261);
	rng = nsmbStep(rng); // throw shell
	rng = bg_rng.advanceUntil(rng, 729);
	rng = nsmbStep(rng, 14); // break brick for corner boost
	rng = bg_rng.advanceUntil(rng, 854);

	// choices: 1 brick now, 1 brick after 1 frame, 2 bricks after 2 frames
	// cannot skip
	int chosenFrame = currentChoice->frame;
	currentChoice->action = RngAction::Do;
	if (unchosen || chosenFrame == 854)
	{
		BackgroundState bg2 = bg_rng;
		uint rng2 = nsmbStep(rng, 14);
		currentChoice->frame = 854;
		bool success = _simulate53_part2(rng2, nextChoice, bg2);
		if (success) return true;
	}
	// This one is only worth checking if BG rng will happen in that 1 frame.
	if ((unchosen && bg_rng.timeToNextRNG() == 1) || chosenFrame == 855)
	{
		BackgroundState bg2 = bg_rng;
		uint rng2 = bg2.advanceState(rng);
		rng2 = nsmbStep(rng2, 14);
		currentChoice->frame = 855;
		bool success = _simulate53_part2(rng2, nextChoice, bg2);
		if (success) return true;
	}
	if (unchosen || chosenFrame == 856)
	{
		BackgroundState bg2 = bg_rng;
		uint rng2 = bg2.advanceMultiple(rng, 2);
		rng2 = nsmbStep(rng2, 14 * 2);
		currentChoice->frame = 856;
		bool success = _simulate53_part2(rng2, nextChoice, bg2);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
MEMO(simulate53);

constexpr int FRAMES_52_MAIN = 78;
constexpr int FRAMES_52_LAST = 1332;
bool _simulate52_end(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// bg has already completed
	// check overworld movement
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 3) != 1)
		return false;
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 1)
		return false;

	currentChoice->frame = 1478;
	currentChoice->action = RngAction::EndOfLevel;

	bool success = simulate53(rng, nextChoice);
	if (!success && unchosen) currentChoice->action = RngAction::Unchosen;
	return success;
}
bool _simulate52_more(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	rng = bg.advanceUntil(rng, 592 - FRAMES_52_MAIN);
	rng = nsmbStep(rng, 14); // brick in pirahna section
	rng = bg.advanceUntil(rng, 774 - FRAMES_52_MAIN);
	rng = nsmbStep(rng, 14); // corner boost
	rng = bg.advanceUntil(rng, 804 - FRAMES_52_MAIN);
	rng = nsmbStep(rng, 14); // corner boost
	rng = bg.advanceUntil(rng, 920 - FRAMES_52_MAIN);
	rng = nsmbStep(rng); // required double jump
	rng = bg.advanceUntil(rng, 1162 - FRAMES_52_MAIN);
	rng = nsmbStep(rng, 14); // corner boost

	// unimplemented option: double jump at 1203

	rng = bg.advanceUntil(rng, 1262 - FRAMES_52_MAIN);
	rng = nsmbStep(rng, 14); // brick to push Mario down
	rng = bg.advanceUntil(rng, 1271 - FRAMES_52_MAIN);
	rng = nsmbStep(rng); // double jump
	rng = bg.advanceUntil(rng, 1296 - FRAMES_52_MAIN);
	rng = nsmbStep(rng); // wall jump
	rng = bg.advanceUntil(rng, 1330 - FRAMES_52_MAIN);
	rng = bg.advanceMultiple(rng, 3); // 2 after timer stops, plus one more at unload

	// load main area
	bg = BackgroundState();
	bg.hasBackgroundRNG = true;
	rng = bg.startLevel(rng, AreaEntryMethod::NormalLoad);
	rng = nsmbStep(rng, TILES_52_MAIN);

	rng = bg.advanceUntil(rng, 29);
	rng = nsmbStep(rng); // wall jump

	// optinal double jump at f90 or f146
	rng = bg.advanceUntil(rng, 90);
	if (unchosen || (currentChoice->action == RngAction::Do && currentChoice->frame == 90 + FRAMES_52_LAST))
	{
		currentChoice->frame = 90 + FRAMES_52_LAST;
		currentChoice->action = RngAction::Do;
		uint rng2 = nsmbStep(rng);
		BackgroundState bg2 = bg;
		rng2 = bg2.advanceUntil(rng2, 146); // _end expects BG RNG to be completed
		bool success = _simulate52_end(rng2, nextChoice);
		if (success) return true;
	}
	rng = bg.advanceUntil(rng, 146);
	if (unchosen || (currentChoice->action == RngAction::Do && currentChoice->frame == 146 + FRAMES_52_LAST))
	{
		currentChoice->frame = 146 + FRAMES_52_LAST;
		currentChoice->action = RngAction::Do;
		uint rng2 = nsmbStep(rng);
		bool success = _simulate52_end(rng2, nextChoice);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->frame = 146 + FRAMES_52_LAST;
		currentChoice->action = RngAction::Skip;
		bool success = _simulate52_end(rng, nextChoice);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
bool _simulate52_middle(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	rng = bg.advanceUntil(rng, 567 - FRAMES_52_MAIN);

	// optional double jump
	currentChoice->frame = 567;
	if (unchosen || currentChoice->action == RngAction::Do)
	{
		currentChoice->action = RngAction::Do;
		uint rng2 = nsmbStep(rng);
		bool success = _simulate52_more(rng2, nextChoice, bg);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate52_more(rng, nextChoice, bg);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
bool _simulate52_afterBricks(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	// last jump at bricks
	rng = bg.advanceUntil(rng, 171 - FRAMES_52_MAIN);
	rng = nsmbStep(rng, 14 * 2);
	// corner boost
	rng = bg.advanceUntil(rng, 293 - FRAMES_52_MAIN);
	rng = nsmbStep(rng, 14);
	
	// optional double jump
	rng = bg.advanceUntil(rng, 270);
	currentChoice->frame = 270 + FRAMES_52_MAIN;
	if (unchosen || currentChoice->action == RngAction::Do)
	{
		currentChoice->action = RngAction::Do;
		uint rng2 = nsmbStep(rng);
		bool success = _simulate52_middle(rng2, nextChoice, bg);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate52_middle(rng, nextChoice, bg);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
bool _simulate52_lastBricks(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	bool canDoFirstFrame = bg.getFrames() <= 84;
	rng = bg.advanceUntil(rng, 84);

	currentChoice->action = RngAction::Do; // this is unskipable, but we can choose this frame or next
	if (canDoFirstFrame && (unchosen || currentChoice->frame == 84 + FRAMES_52_MAIN))
	{
		currentChoice->frame = 84 + FRAMES_52_MAIN;
		uint rng2 = nsmbStep(rng, 14);
		bool success = _simulate52_afterBricks(rng2, nextChoice, bg);
		if (success) return true;
	}
	uint rng_old = rng;
	rng = bg.advanceState(rng);
	if (rng != rng_old)
	{
		if (unchosen || currentChoice->frame == 85 + FRAMES_52_MAIN)
		{
			currentChoice->frame = 85 + FRAMES_52_MAIN;
			rng = nsmbStep(rng, 14);
			bool success = _simulate52_afterBricks(rng, nextChoice, bg);
			if (success) return true;
		}
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
constexpr int FIRST_BRICK_FRAME = 34;
bool _simulate52_bricks(uint rng, RngChoice* currentChoice, BackgroundState bg, uint brokenBricks)
{
	CHOICE_SETUP

	// which bricks are broken with a hit on which frame
	static const uint8_t bricksBrokenByFrame[] = {
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 10 frames for just the first one
		3, 3, 3,
		2, 2, 2, 2, 2, 2,
		6, 6, 6,
		4, 4, 4, 4, 4,
		0xC, 0xC,
		8, 8, 8, 8, 8,
		0x18, 0x18,
		0x10, 0x10, 0x10, 0x10, 0x10,
		0x30, 0x30,
		0x20
	};
	static const uint8_t framesForBrickChange[] = {
		9, 8, 7, 6, 5, 4, 3, 2, 1, 0,
		2, 1, 0,
		5, 4, 3, 2, 1, 0,
		2, 1, 0,
		4, 3, 2, 1, 0,
		1, 0,
		4, 3, 2, 1, 0,
		1, 0,
		4, 3, 2, 1, 0,
		1, 0,
		0
	};
	static_assert(std::size(bricksBrokenByFrame) == std::size(framesForBrickChange));

	// +1 frame: Don't check the same frame that may have just been skipped.
	rng = bg.advanceState(rng);

	int bbfIndex = bg.getFrames() - FIRST_BRICK_FRAME;
	if (bbfIndex >= std::size(framesForBrickChange))
	{
		// we have no more continuous options
		// do nothing to currentChoice, let next call set it
		return _simulate52_lastBricks(rng, currentChoice, bg);
	}

	// find next option (advancing until 1 more frame would be a potentially different RNG)
	int framesForBg = bg.timeToNextRNG() - 1;
	int framesForBricks = framesForBrickChange[bbfIndex];
	int irrelevantFrames = std::min(framesForBg, framesForBricks);

	// option 2: don't break it yet
	if (unchosen || currentChoice->frame > bg.getFrames() + FRAMES_52_MAIN)
	{
		BackgroundState bg2 = bg;
		uint rng2 = bg2.advanceMultiple(rng, irrelevantFrames);
		// do nothing to currentChoice, let next call set it
		bool success = _simulate52_bricks(rng2, currentChoice, bg2, brokenBricks);
		if (success) return true;
	}
	// option 1: take the brick
	if (unchosen || (currentChoice->frame == bg.getFrames() + FRAMES_52_MAIN && currentChoice->action == RngAction::Do))
	{
		// no point in doing it if we took it because it only breaks 1 brick but the earlier one is already broken
		// this doesn't seem to really speed it up
		bool tookForBrick = framesForBricks > framesForBg;
		uint newBrokenBricks = brokenBricks | bricksBrokenByFrame[bbfIndex];
		bool lastBrickBroken = (brokenBricks | bricksBrokenByFrame[bbfIndex - 1]) == newBrokenBricks;
		bool onlyBreaks1 = std::popcount(bricksBrokenByFrame[bbfIndex]) == 1;
		bool noPoint = tookForBrick && onlyBreaks1 && lastBrickBroken;
		if (!noPoint)
		{
			currentChoice->frame = bg.getFrames() + FRAMES_52_MAIN;
			currentChoice->action = RngAction::Do;
			for (int b = 0; b < std::popcount(newBrokenBricks) - std::popcount(brokenBricks); b++)
				rng = nsmbStep(rng, 14);
			// minimum 8 frames between jumps; 7 here because 1 will be done in next call
			rng = bg.advanceMultiple(rng, 7);
			bool success = _simulate52_bricks(rng, nextChoice, bg, newBrokenBricks);
			if (success) return true;
		}
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
inline bool _simulate52(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// setup
	BackgroundState bg_rng;
	bg_rng.hasBackgroundRNG = true;
	rng = bg_rng.startLevel(rng, AreaEntryMethod::NormalLoad);
	rng = nsmbStep(rng, TILES_52_MAIN);

	// to pipe
	rng = bg_rng.advanceUntil(rng, 79);

	// sub area
	bg_rng = BackgroundState();
	bg_rng.hasBackgroundRNG = true;
	rng = bg_rng.startLevel(rng, AreaEntryMethod::PipeUpBig);
	rng = nsmbStep(rng, TILES_52_SUB);

	// to first possible brick break
	rng = bg_rng.advanceUntil(rng, FIRST_BRICK_FRAME - 1); // -1: _bricks will always advance 1 frame before testing brick breaks

	return _simulate52_bricks(rng, currentChoice, bg_rng, 0);
}
MEMO(simulate52);

bool _simulate51_end(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// check overworld movement
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 4) != 3)
		return false;
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 0)
		return false;

	currentChoice->frame = 1175;
	currentChoice->action = RngAction::EndOfLevel;

	bool success = simulate52(rng, nextChoice);
	if (!success && unchosen) currentChoice->action = RngAction::Unchosen;
	return success;
}
inline bool _simulate51(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// setup
	BackgroundState bg_rng;
	bg_rng.hasBackgroundRNG = true;
	bg_rng.inventoryOccupied = true;
	rng = bg_rng.startLevel(rng, AreaEntryMethod::NormalLoad);
	rng = nsmbStep(rng, TILES_51);

	rng = bg_rng.advanceUntil(rng, 22);
	bg_rng.beginRemoveInventory();
	rng = bg_rng.advanceUntil(rng, 1175);

	// optional double jump at end
	currentChoice->frame = 1175;
	if (unchosen || currentChoice->action == RngAction::Do)
	{
		uint rng2 = nsmbStep(rng);
		currentChoice->action = RngAction::Do;
		bool success = _simulate51_end(rng2, nextChoice);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate51_end(rng, nextChoice);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
MEMO(simulate51)

bool _simulate1Cannon_2(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	// simulate
	rng = bg.advanceUntil(rng, 691);

	// no options, no checks
	currentChoice->action = RngAction::EndOfLevel;
	currentChoice->frame = bg.getFrames();

	// next level
	bool success = simulate51(rng, nextChoice);
	if (!success && unchosen) currentChoice->action = RngAction::Unchosen;
	return success;
}
bool simulate1Cannon(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// setup
	BackgroundState bg_rng;
	bg_rng.hasBackgroundRNG = false;
	bg_rng.inventoryOccupied = true;
	rng = bg_rng.startLevel(rng, AreaEntryMethod::NormalLoad);
	rng = nsmbStep(rng, TILES_1CANNON);

	// option: double jump at frame 89-115
	rng = bg_rng.advanceUntil(rng, 89);

	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->frame = 89;
		currentChoice->action = RngAction::Skip;
		bool success = _simulate1Cannon_2(rng, nextChoice, bg_rng);
		if (success) return true;
	}
	if (unchosen || (currentChoice->action == RngAction::Do && currentChoice->frame == 89))
	{
		currentChoice->frame = 89;
		currentChoice->action = RngAction::Do;
		uint rng2 = nsmbStep(rng);
		bool success = _simulate1Cannon_2(rng2, nextChoice, bg_rng);
		if (success) return true;
	}
	if (unchosen || (currentChoice->action == RngAction::Do && currentChoice->frame == 115))
	{
		currentChoice->frame = 115;
		currentChoice->action = RngAction::Do;
		uint rng2 = bg_rng.advanceUntil(rng, 115);
		rng2 = nsmbStep(rng2);
		bool success = _simulate1Cannon_2(rng2, nextChoice, bg_rng);
		if (success) return true;
	}
	
	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
//MEMO(simulate1Cannon) Not enough stuff happening here to be worth a memo.

bool _simulate1Tower_end(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	rng = bg.advanceUntil(rng, 650);

	// overworld spawn + movement
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 4) != 1)
		return false;
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 0)
		return false;

	currentChoice->frame = 1455;
	currentChoice->action = RngAction::EndOfLevel;

	bool success = simulate1Cannon(rng, nextChoice);
	if (!success && unchosen) currentChoice->action = RngAction::Unchosen;
	return success;
}
inline bool _simulate1Tower(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// setup
	BackgroundState bg_rng;
	bg_rng.hasBackgroundRNG = false;
	bg_rng.inventoryOccupied = false;
	rng = bg_rng.startLevel(rng, AreaEntryMethod::NormalLoad);
	// no tiles

	// shell from red block
	auto redResult = redBlockPowerup(rng, false, false);
	rng = redResult.outRng;
	if (redResult.powerup != ENEMY_POWERUP_SHELL)
		return false;

	// unimplemented option:
	// There are various wall jump options while waiting for cycles. Most easy would be one at 153.

	rng = bg_rng.advanceUntil(rng, 74);
	bg_rng.beginPlaceInventory();

	rng = bg_rng.advanceUntil(rng, 300);
	rng = nsmbStep(rng); // required wall jump
	rng = bg_rng.advanceUntil(rng, 416);
	rng = nsmbStep(rng); // required? wall jump
	rng = bg_rng.advanceUntil(rng, 586);
	rng = nsmbStep(rng); // required? double jump
	rng = bg_rng.advanceUntil(rng, 642);
	rng = nsmbStep(rng); // required wall jump
	rng = bg_rng.advanceUntil(rng, 659);
	rng = nsmbStep(rng); // required wall jump
	rng = bg_rng.advanceUntil(rng, 675);
	rng = nsmbStep(rng); // required wall jump
	rng = bg_rng.advanceUntil(rng, 796);
	rng = nsmbStep(rng); // required wall jump
	rng = bg_rng.advanceUntil(rng, 818);
	rng = nsmbStep(rng); // required wall jump
	rng = bg_rng.advanceUntil(rng, 840);
	rng = nsmbStep(rng); // required wall jump

	// door
	rng = bg_rng.advanceUntil(rng, 857);
	rng = bg_rng.advanceMultiple(rng, 114); // transition time
	// to the wall jump in brick room
	rng = bg_rng.advanceMultiple(rng, 226);
	{
		const int TRANSITION_FRAMES = bg_rng.getFrames() - 975;
		rng = nsmbStep(rng);

		rng = bg_rng.advanceUntil(rng, 1053 + TRANSITION_FRAMES);
		rng = nsmbStep(rng, 14); // brick
		rng = bg_rng.advanceUntil(rng, 1085 + TRANSITION_FRAMES);
		rng = nsmbStep(rng, 14); // brick
		rng = bg_rng.advanceUntil(rng, 1116 + TRANSITION_FRAMES);
		rng = nsmbStep(rng, 14); // brick
		rng = bg_rng.advanceUntil(rng, 1176 + TRANSITION_FRAMES);
		rng = nsmbStep(rng); // required wall jump
		rng = bg_rng.advanceUntil(rng, 1237 + TRANSITION_FRAMES);
		rng = nsmbStep(rng, 14 * 2); // bricks
		rng = bg_rng.advanceUntil(rng, 1285 + TRANSITION_FRAMES);
		rng = bg_rng.advanceMultiple(rng, 32); // pipe
	}

	bg_rng = BackgroundState();
	bg_rng.hasBackgroundRNG = false;
	bg_rng.inventoryOccupied = true;
	rng = bg_rng.startLevel(rng, AreaEntryMethod::PipeUpBig);
	rng = nsmbStep(rng, TILES_1TOWER_SUB);
	rng = bg_rng.advanceUntil(rng, 0);
	{
		const int FRAMES_END = 1287;

		// optional double jump f1408 or end (f1452)
		rng = bg_rng.advanceUntil(rng, 1408 - FRAMES_END);
		if (unchosen || currentChoice->action == RngAction::Skip)
		{
			currentChoice->frame = 1408;
			currentChoice->action = RngAction::Skip;
			bool success = _simulate1Tower_end(rng, nextChoice, bg_rng);
			if (success) return true;
		}
		if (unchosen || (currentChoice->action == RngAction::Do && currentChoice->frame == 1408))
		{
			currentChoice->frame = 1408;
			currentChoice->action = RngAction::Do;
			uint rng2 = nsmbStep(rng);
			bool success = _simulate1Tower_end(rng2, nextChoice, bg_rng);
			if (success) return true;
		}
		if (unchosen || (currentChoice->action == RngAction::Do && currentChoice->frame == 1452))
		{
			currentChoice->frame = 1452;
			currentChoice->action = RngAction::Do;
			uint rng2 = bg_rng.advanceUntil(rng, 1453 - FRAMES_END);
			rng2 = nsmbStep(rng2);
			bool success = _simulate1Tower_end(rng2, nextChoice, bg_rng);
			if (success) return true;
		}
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
MEMO(simulate1Tower);

bool _simulate12_end(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// overworld movement
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 3) != 0)
		return false;

	currentChoice->frame = 1621;
	currentChoice->action = RngAction::EndOfLevel;

	bool success = simulate1Tower(rng, nextChoice);
	if (!success && unchosen) currentChoice->action = RngAction::Unchosen;
	return success;
}
bool _simulate12_flagpole(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	rng = bg.advanceUntil(rng, 1512);
	rng = bg.advanceMultiple(rng, 2); // goes for 1 frame after actorTimer, then 1 more again right before unload

	// load end area
	rng = nsmbStep(rng); // inventory timer (no BG here)
	rng = nsmbStep(rng, TILES_12_SUB);
	
	// optinal double jump
	currentChoice->frame = 1620;
	if (unchosen || currentChoice->action == RngAction::Do)
	{
		uint rng2 = nsmbStep(rng);
		currentChoice->action = RngAction::Do;
		bool success = _simulate12_end(rng2, nextChoice);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate12_end(rng, nextChoice);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
bool _simulate12_hyperspeed(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	rng = bg.advanceUntil(rng, 598);
	rng = nsmbStep(rng); // throw koopa shell

	// no brick break option due to coins
	rng = bg.advanceUntil(rng, 1006);
	rng = nsmbStep(rng); // wall jump with star

	const int FIRST_BRICK = 1197;
	rng = bg.advanceUntil(rng, FIRST_BRICK);
	// earliest brick breaking option
	const int bricksBroken[] = { 1, 2, 1, 1, 1, 2 };
	int framesToBg = bg.timeToNextRNG();

	//if (unchosen || (currentChoice->action == RngAction::Skip))
	//{
	//	currentChoice->action = RngAction::Skip;
	//	currentChoice->frame = FIRST_BRICK;
	//	bool success = _simulate12_flagpole(rng, nextChoice, bg);
	//	if (success) return true;
	//}
	if (unchosen)
	{
		currentChoice->action = RngAction::Do;
		uint tried = 0;
		for (int i = 0; i < std::size(bricksBroken); i++)
		{
			int bricks = bricksBroken[bg.getFrames() - FIRST_BRICK];
			bool checkThisFrame = (tried & (1 << bricks)) == 0;
			checkThisFrame = checkThisFrame && bricks == 1; // if we break 1, we get exactly 69,000 points at 1-T end

			if (checkThisFrame)
			{
				tried = tried | (1 << bricks);
				currentChoice->frame = bg.getFrames();
				uint rng2 = nsmbStep(rng, bricks * 14);
				bool success = _simulate12_flagpole(rng2, nextChoice, bg);
				if (success) return true;
			}

			uint nextRng = bg.advanceState(rng);
			if (nextRng != rng) tried = 0;
			rng = nextRng;
		}
	}
	else if (currentChoice->action == RngAction::Do)
	{
		uint rng2 = bg.advanceUntil(rng, currentChoice->frame);
		rng2 = nsmbStep(rng2, bricksBroken[currentChoice->frame - FIRST_BRICK] * 14);
		bool success = _simulate12_flagpole(rng2, nextChoice, bg);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
bool _simulate12_preHyperspeed(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	rng = bg.advanceUntil(rng, 394);
	rng = nsmbStep(rng, 14); // required brick

	rng = bg.advanceUntil(rng, 429);
	rng = nsmbStep(rng, 14); // brick for corner boost

	rng = bg.advanceUntil(rng, 449);
	// optinal double jump
	currentChoice->frame = 449;
	if (unchosen || currentChoice->action == RngAction::Do)
	{
		uint rng2 = nsmbStep(rng);
		currentChoice->action = RngAction::Do;
		bool success = _simulate12_hyperspeed(rng2, nextChoice, bg);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate12_hyperspeed(rng, nextChoice, bg);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
bool _simulate12_goomba(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	rng = bg.advanceUntil(rng, 381);
	// optinal double jump
	currentChoice->frame = 381;
	if (unchosen || currentChoice->action == RngAction::Do)
	{
		uint rng2 = nsmbStep(rng);
		currentChoice->action = RngAction::Do;
		bool success = _simulate12_preHyperspeed(rng2, nextChoice, bg);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate12_preHyperspeed(rng, nextChoice, bg);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
bool _simulate12_scoreAvoidingBrick(uint rng, RngChoice* currentChoice, BackgroundState bg)
{
	CHOICE_SETUP

	rng = bg.advanceUntil(rng, 293);
	rng = nsmbStep(rng, 14); // brick, we cannot break a later one because those have coins

	rng = bg.advanceUntil(rng, 318);
	rng = nsmbStep(rng, 14); // corner boosting brick, no timing option

	rng = bg.advanceUntil(rng, 334);
	// optinal double jump
	currentChoice->frame = 334;
	if (unchosen || currentChoice->action == RngAction::Do)
	{
		uint rng2 = nsmbStep(rng);
		currentChoice->action = RngAction::Do;
		bool success = _simulate12_goomba(rng2, nextChoice, bg);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate12_goomba(rng, nextChoice, bg);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
inline bool _simulate12(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// setup
	BackgroundState bg;
	bg.hasBackgroundRNG = true;
	bg.inventoryOccupied = false;
	rng = bg.startLevel(rng, AreaEntryMethod::NormalLoad);
	rng = nsmbStep(rng, TILES_12_MAIN);


	// shell from red block
	rng = bg.advanceUntil(rng, 51);
	auto redResult = redBlockPowerup(rng, false, false);
	rng = redResult.outRng;
	if (redResult.powerup != ENEMY_POWERUP_SHELL)
		return false;

	rng = bg.advanceUntil(rng, 165);
	rng = nsmbStep(rng); // wall jump on flying block

	// technically there is an option to do this 1 frame sooner, but I think we have enough
	rng = bg.advanceUntil(rng, 287);
	// optinal double jump
	currentChoice->frame = 287;
	if (unchosen || currentChoice->action == RngAction::Do)
	{
		uint rng2 = nsmbStep(rng);
		currentChoice->action = RngAction::Do;
		bool success = _simulate12_scoreAvoidingBrick(rng2, nextChoice, bg);
		if (success) return true;
	}
	if (unchosen || currentChoice->action == RngAction::Skip)
	{
		currentChoice->action = RngAction::Skip;
		bool success = _simulate12_scoreAvoidingBrick(rng, nextChoice, bg);
		if (success) return true;
	}

	if (unchosen) currentChoice->action = RngAction::Unchosen;
	return false;
}
MEMO(simulate12)

// 1-1: There are five double jumps I can control:
// One near the start, before the hill; barely works with avoiding coin
// Two after the hill; TJS is not required
// One after the big jump
// One before the flagpole.
bool _simulate11_end(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// overworld movement
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 0)
		return false;
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 3) != 0)
		return false;

	currentChoice->frame = 1315;
	currentChoice->action = RngAction::EndOfLevel;

	bool success = simulate12(rng, nextChoice);
	if (!success && unchosen) currentChoice->action = RngAction::Unchosen;
	return success;
}
inline bool _simulate11(uint rng, RngChoice* currentChoice)
{
	CHOICE_SETUP

	// setup
	rng = nsmbStep(rng); // inventory, no bg
	rng = nsmbStep(rng, TILES_11_MAIN);

	rng = nsmbStep(rng, 3); // two required double jumps, 1 required wall jump

	currentChoice->frame = 100;
	if (unchosen)
	{
		for (int i = 0; i <= 5; i++)
		{
			currentChoice->action = i == 0 ? RngAction::Skip : RngAction::Do;
			currentChoice->count = i;
			bool success = _simulate11_end(rng, nextChoice);
			if (success) return true;

			rng = nsmbStep(rng);
		}
	}
	else
	{
		rng = nsmbStep(rng, currentChoice->action == RngAction::Do ? currentChoice->count : 0);
		bool success = _simulate11_end(rng, nextChoice);
		if (success) return true;
	}

	if (unchosen) { currentChoice->action = RngAction::Unchosen; currentChoice->count = 0; }
	return false;
}
MEMO(simulate11)

uint simulate_intro(uint rng)
{
	rng = nsmbStep(rng); // method below expects us to pass in a state after the first RNG call
	return predictOpeningCutsceneRNG(rng);
}

bool simulate_any_percent(uint rng, RngChoice* currentChoice)
{
	rng = simulate_intro(rng);
	return simulate11(rng, currentChoice);
}

/* 
Simulation functions:
Check if a given starting RNG can fulfill requirements, and track optional RNGs that make it work.
	"starting RNG" can be any mid-point defined by another simulating function, when a function is only part of a level
	If a RNG choice is given, follow that one instead of searching options.

RngChoice { u16 frame, 1-byte-enum action, u8 count }
	Be cautions of using count when background RNG is active
action enum values:
	skip (avoid the RNG call)
	do (make the RNG call)
	end of level (helpful when reading choice list)
	... are any more are needed?
	meta values, used so that simulation checkers + memo code know which way to go

Input:
	RNG state
	pointer to current RngChoice (Unchosen if searching, a concrete choice if re-finding after a memo cache)
	... mid-level functions may contain extras, such as a BackgroundState
Return: bool + chosen option will be written to the RngChoice (choice value should be ignored if return value is false)

bool simulateLevelA(uint rng, RngChoice* currentChoice)
	Memoization, if this is the start of an area (or depends solely on input rng)

	Perform any setup
	Perform any checks for required events
	Perform any simulation (plus more checks if needed)

	Clear next choice, if doing a search
	At an optional RNG:
		For each choice:
			make choice
			if (simulateLevelA_sub(currentRng, choice, userData))
				set success, break
		if (!success) return false;
	If no optional RNG, simulate until next level
	Add choice with end of level value
	return simulateLevelB(currentRng, choice, NULL);
}
*/
