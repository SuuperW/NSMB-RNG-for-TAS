#include "Simulator.hpp"

#include "EventChecks.hpp"
#include "loads.hpp"
#include "RNGMethods.h"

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
	_rngState = _background.startLevel(_rngState);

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

std::vector<uint> Simulate81EndTo82End(uint rng)
{
	std::vector<uint> endRngs;
	// overworld after exiting 8-1
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) != 0)
		return endRngs;
	// first load of level
	rng = nsmbStep(rng);
	for (int i = 0; i < TILES_82_MAIN; i++)
		rng = nsmbStep(rng);
	// load sub area
	BackgroundState bg_rng;
	bg_rng.hasBackgroundRNG = true;
	bg_rng.inventoryOccupied = false;
	rng = bg_rng.startLevel(rng);
	for (int i = 0; i < TILES_82_SUB; i++)
		rng = nsmbStep(rng);
	// skeet in first area (it goes into wall instantly, so result doesn't matter)
	rng = nsmbStep(rng);
	// start BG RNG
	rng = bg_rng.advanceUntil(rng, 0);
	//		18 bubbles, first after 15th BG RNG frame (2 calls per bubble), 16 frames apart
	rng = bg_rng.advanceUntil(rng, 15);
	for (int bubble = 0; bubble < 8; bubble++)
	{
		rng = nsmbStep(rng);
		rng = nsmbStep(rng);
		rng = bg_rng.advanceMultiple(rng, 16);
	}
	// 9th bubble
	rng = nsmbStep(rng);
	rng = nsmbStep(rng);
	rng = bg_rng.advanceMultiple(rng, 4);
	//		After 147 frames: skeet
	rng = nsmbStep(rng);
	rng = bg_rng.advanceMultiple(rng, 12);
	for (int bubble = 0; bubble < 9; bubble++)
	{
		rng = nsmbStep(rng);
		rng = nsmbStep(rng);
		rng = bg_rng.advanceMultiple(rng, 16);
	}
	//		Goes for 496 frames in the first room
	rng = bg_rng.advanceUntil(rng, 496);
	int roomStartFrames = bg_rng.getFrames();
	//		BG RNG does not reset on room change, just pauses
	//		After 16 frames: wall jump
	rng = bg_rng.advanceMultiple(rng, 16);
	//		Goes for 126 frames in the second room
	rng = bg_rng.advanceUntil(rng, roomStartFrames + 126);
	roomStartFrames = bg_rng.getFrames();
	//		Third room
	//		After 162 frames: brick break (12 of them, 9 frames apart)
	rng = bg_rng.advanceMultiple(rng, 162);
	for (int i = 0; i < 12; i++)
	{
		rng = nsmbStep(rng, 14);
		rng = bg_rng.advanceMultiple(rng, 9);
	}
	//		Goes for 288 frames in the third room
	rng = bg_rng.advanceUntil(rng, roomStartFrames + 288);
	roomStartFrames = bg_rng.getFrames();
	//		the skeet we want, and the other skeet in that room
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 17) != 16)
		return endRngs;
	//		Goes for 154 frames in the fourth room
	rng = bg_rng.advanceUntil(rng, roomStartFrames + 154);
	roomStartFrames = bg_rng.getFrames();
	//		the skeet in the 5th room
	rng = nsmbStep(rng);
	//		After 253 frames: wall jump
	rng = bg_rng.advanceMultiple(rng, 253);
	rng = nsmbStep(rng);
	//		Goes for 274 frames in 5th room
	rng = bg_rng.advanceUntil(rng, roomStartFrames + 274);
	roomStartFrames = bg_rng.getFrames();
	//		1 more frame of BG RNG before unloading sub area
	rng = bg_rng.advanceState(rng);
	// load main area again
	rng = nsmbStep(rng);
	for (int i = 0; i < TILES_82_MAIN; i++)
		rng = nsmbStep(rng);

	// option: double jump
	// the overworld we want
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) == 0)
		endRngs.push_back(rng);
	rng = nsmbStep(rng);
	if (postStandardRNG(rng, 2) == 0)
		endRngs.push_back(rng);

	return endRngs;
}
