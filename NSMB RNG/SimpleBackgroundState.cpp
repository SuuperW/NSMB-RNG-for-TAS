#include "SimpleBackgroundState.h"

#include "RNGMethods.h"
#include "types.h"

const int inventoryStepperSkip = 3 * 3;
const int inventoryPlaceSkip = 6;
const int inventoryRemoveSkip = 6 + 1 + 22;
const int backgroundStepperSkip = 5 * 5;

SimpleBackgroundState::SimpleBackgroundState(uint* rng)
{
	this->rng = rng;
}

void SimpleBackgroundState::startLevel()
{
	inventoryBeingRemoved = false;
	inventoryTimer = standardRNG(*rng, 90) + inventoryStepperSkip;
	nsmbStepP(rng);

	for (int i = 0; i < 4; i++)
		backgroundTimers[i] = backgroundStepperSkip;

	// inventory RNG has 74 frames before the IGT starts
	frameCount = -74;
}

/// <summary>
/// This should be called after advanceState for the frame.
/// </summary>
void SimpleBackgroundState::beginPlaceInventory()
{
	if (!inventoryOccupied)
	{
		inventoryTimer = 15 + inventoryPlaceSkip;
		inventoryOccupied = true;
	}
}

/// <summary>
/// This should be called after advanceState for the frame.
/// </summary>
void SimpleBackgroundState::beginRemoveInventory()
{
	inventoryTimer = 5 + inventoryRemoveSkip;
	inventoryBeingRemoved = true;
}

void SimpleBackgroundState::advanceState()
{
	if (hasBackgroundRNG && frameCount >= 0)
		advanceBGState();

	if (inventoryOccupied)
		advanceInventoryState();

	frameCount++;
}

void SimpleBackgroundState::advanceMultiple(int frames)
{
	if (frameCount < 0)
	{
		if (frames > -frameCount)
		{
			frames += frameCount;
			advanceMultiplePreBackground(-frameCount);
		}
		else
		{
			advanceMultiplePreBackground(frames);
			return;
		}
	}

	advanceMultipleWithBackground(frames);
}

int SimpleBackgroundState::getFrames() { return frameCount; }

void SimpleBackgroundState::advanceInventoryState()
{
	if (inventoryTimer == 0)
	{
		if (inventoryBeingRemoved)
		{
			inventoryOccupied = false;
			inventoryBeingRemoved = false;
		}

		inventoryTimer = standardRNG(*rng, 41) + 90 + inventoryStepperSkip;
		nsmbStepP(rng);
	}
	else
		inventoryTimer--;
}
void SimpleBackgroundState::advanceBGState()
{
	for (int i = 0; i < 4; i++)
	{
		if (backgroundTimers[i] == 0)
		{
			backgroundTimers[i] = standardRNG(*rng, 128) + backgroundStepperSkip;
			nsmbStepP(rng);
		}
		else
			backgroundTimers[i]--;
	}
}

/// <summary>
/// This assumes background RNG is in use, unlike other timeTo methods.
/// </summary>
int SimpleBackgroundState::timeUntilBGRNG(int id)
{
	return backgroundTimers[id] + 1;
}
int SimpleBackgroundState::timeToInventoryRNG()
{
	if (!inventoryOccupied)
		return -1;

	return inventoryTimer + 1;
}
int SimpleBackgroundState::timeToNextBGRNG()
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
int SimpleBackgroundState::timeToNextRNG()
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

void SimpleBackgroundState::advanceMultiplePreBackground(int frames)
{
	if (!inventoryOccupied)
	{
		frameCount += frames;
		return;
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
		advanceState();

		frames -= f + 1;
	}

}
void SimpleBackgroundState::advanceMultipleWithBackground(int frames)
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
		advanceState();

		frames -= f + 1;
	}
}
