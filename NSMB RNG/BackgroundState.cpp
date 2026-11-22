#include "BackgroundState.h"

#include "RNGMethods.h"
#include "types.h"

uint BackgroundState::startLevel(uint rng, AreaEntryMethod entry)
{
	removingInventory = false;
	inventoryTimer = standardRNG(rng, 90) + 9;
	rng = nsmbStep(rng);

	for (int i = 0; i < 4; i++)
	{
		backgroundTimers[i] = 25;
	}

	// inventory RNG has 74 frames before the IGT starts
	static const int loadTimes[] = {
		-74,
		-162, // door normal
		-165, // door shell
		-105, // pipe side
		0, // pipe up small (means the pipe is above Mario)
		-119, // pipe up big
		0, // pipe up mini
		-119, // pipe down big
		0, 0, 0, 0, 0 };
	frameCount = loadTimes[(int)entry];
	if (frameCount == 0) throw;
	return rng;
}

/// <summary>
/// This should be called after advanceState for the frame.
/// </summary>
void BackgroundState::beginPlaceInventory()
{
	if (!inventoryOccupied)
	{
		removingInventory = false;
		inventoryTimer = 15 + 6;
		inventoryOccupied = true;
	}
}

/// <summary>
/// This should be called after advanceState for the frame.
/// </summary>
void BackgroundState::beginRemoveInventory()
{
	removingInventory = true;
	inventoryTimer = 5 + 29;
}

uint BackgroundState::advanceState(uint rng)
{
	if (hasBackgroundRNG && frameCount >= 0)
		rng = advanceBGState(rng);

	if (inventoryOccupied)
		rng = advanceInventoryState(rng);

	frameCount++;
	return rng;
}

uint BackgroundState::advanceMultiple(uint rng, int frames)
{
	if (frameCount < 0)
	{
		if (frames > -frameCount)
		{
			frames += frameCount;
			rng = advanceMultiplePreBackground(-frameCount, rng);
		}
		else
		{
			rng = advanceMultiplePreBackground(frames, rng);
			return rng;
		}
	}
	
	return advanceMultipleWithBackground(frames, rng);
}
uint BackgroundState::advanceUntil(uint rng, int frameCount)
{
	return this->advanceMultiple(rng, frameCount - this->frameCount);
}

inline int BackgroundState::getFrames() const { return frameCount; }

uint BackgroundState::advanceInventoryState(uint rng)
{
	if (inventoryTimer == 0)
	{
		if (removingInventory)
			inventoryOccupied = false;

		inventoryTimer = standardRNG(rng, 41) + 90 + 9;
		rng = nsmbStep(rng);
	}
	else
		inventoryTimer--;
	return rng;
}
uint BackgroundState::advanceBGState(uint rng)
{
	for (int i = 0; i < 4; i++)
	{
		if (backgroundTimers[i] == 0)
		{
			backgroundTimers[i] = standardRNG(rng, 128) + 25;
			rng = nsmbStep(rng);
		}
		else
			backgroundTimers[i]--;
	}
	return rng;
}

/// <summary>
/// This assumes background RNG is in use, unlike other timeTo methods.
/// </summary>
int BackgroundState::timeUntilBGRNG(int id) const
{
	int t = backgroundTimers[id];
	return t + 1;
}
int BackgroundState::timeToInventoryRNG() const
{
	if (!inventoryOccupied)
		return -1;

	int t = inventoryTimer + 1;
	return t;
}
int BackgroundState::timeToNextBGRNG() const 
{
	if (!hasBackgroundRNG)
		return -1;

	int lowest = timeUntilBGRNG(0);
	for (int i = 1; i < 4; i++)
	{
		int t = timeUntilBGRNG(i);
		if (t < lowest)
			lowest = t;
	}
	return lowest;
}	
int BackgroundState::timeToNextRNG() const
{
	int inventory = timeToInventoryRNG();
	int bgMin = timeToNextBGRNG();

	if (inventory == -1)
		return bgMin;
	else if (inventory < bgMin || bgMin == -1)
		return inventory;
	else
		return bgMin;
}

uint64_t BackgroundState::hash() const
{
	uint64_t bgTimers = backgroundTimers[0] | ((uint64_t)backgroundTimers[1] << 8) | ((uint64_t)backgroundTimers[2] << 16) | ((uint64_t)backgroundTimers[3] << 24);
	return bgTimers
		| ((uint64_t)inventoryTimer << 32)
		| ((uint64_t)hasBackgroundRNG << 40)
		| ((uint64_t)inventoryOccupied << 41)
		| ((uint64_t)removingInventory << 42)
		| ((uint64_t)frameCount << 48);
}

std::vector<int> BackgroundState::bgTimes() const
{
	std::vector<int> times;
	times.reserve(5);
	times.push_back(timeUntilBGRNG(0));
	times.push_back(timeUntilBGRNG(1));
	times.push_back(timeUntilBGRNG(2));
	times.push_back(timeUntilBGRNG(3));
	if (inventoryOccupied)
		times.push_back(timeToInventoryRNG());
	return times;
}

uint BackgroundState::advanceMultiplePreBackground(int frames, uint rng)
{
	if (!inventoryOccupied)
	{
		frameCount += frames;
		return rng;
	}

	while (frames > 0)
	{
		// How many frames can we skip without a timer passing 0?
		int f = frames - 1;
		// if (-frameCount < f) This is a private method and we should never make a call which would trigger this.
		if (inventoryTimer < f)
			f = inventoryTimer;

		if (f != 0)
		{
			inventoryTimer -= f;
			frameCount += f;
		}
		// Once a timer is at 0, we use the normal advanceState to handle the steppers and RNG.
		rng = advanceState(rng);

		frames -= f + 1;
	}

	return rng;
}
uint BackgroundState::advanceMultipleWithBackground(int frames, uint rng)
{
	while (frames > 0)
	{
		// How many frames can we skip without a timer passing 0?
		int f = frames - 1;
		if (hasBackgroundRNG)
		{
			for (int i = 0; i < 4; i++)
			{
				if (backgroundTimers[i] < f)
					f = backgroundTimers[i];
			}
		}
		if (inventoryOccupied && inventoryTimer < f)
			f = inventoryTimer;

		if (f != 0)
		{
			if (hasBackgroundRNG)
			{
				for (int i = 0; i < 4; i++)
					backgroundTimers[i] -= f;
			}
			if (inventoryOccupied) inventoryTimer -= f;
			frameCount += f;
		}
		// Once a timer is at 0, we use the normal advanceState to handle the steppers and RNG.
		rng = advanceState(rng);

		frames -= f + 1;
	}

	return rng;
}

uint BackgroundStateWithRng::startLevel(AreaEntryMethod entry) { return rng = bg.startLevel(rng, entry); }

void BackgroundStateWithRng::beginPlaceInventory() { bg.beginPlaceInventory(); }
void BackgroundStateWithRng::beginRemoveInventory() { bg.beginRemoveInventory(); }

uint BackgroundStateWithRng::advanceState() { return rng = bg.advanceState(rng); }
uint BackgroundStateWithRng::advanceMultiple(int frames) { return rng = bg.advanceMultiple(rng, frames); }
uint BackgroundStateWithRng::advanceUntil(int frameCount) { return rng = bg.advanceUntil(rng, frameCount); }

int BackgroundStateWithRng::getFrames() const { return bg.getFrames(); }
int BackgroundStateWithRng::timeToNextRNG() const { return bg.timeToNextRNG(); }

uint64_t BackgroundStateWithRng::hash() const { return bg.hash(); }
