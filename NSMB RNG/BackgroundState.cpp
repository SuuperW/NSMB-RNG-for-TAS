#include "BackgroundState.h"

#include "RNGMethods.h"
#include "types.h"

uint BackgroundState::startLevel(uint rng)
{
	inventoryStepper = 0;
	inventoryTimer = standardRNG(rng, 90);
	rng = nsmbStep(rng);

	for (int i = 0; i < 4; i++)
	{
		backgroundTimers[i] = 0;
		backgroundSteppers[i] = 0;
	}

	// inventory RNG has 74 frames before the IGT starts
	frameCount = -74;
	return rng;
}

/// <summary>
/// This should be called after advanceState for the frame.
/// </summary>
void BackgroundState::beginPlaceInventory()
{
	if (!inventoryOccupied)
	{
		inventoryStepper = 8;
		inventoryTimer = 15;
		inventoryOccupied = true;
	}
}

/// <summary>
/// This should be called after advanceState for the frame.
/// </summary>
void BackgroundState::beginRemoveInventory()
{
	inventoryStepper = 4;
	inventoryTimer = 5;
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

int BackgroundState::getFrames() { return frameCount; }

uint BackgroundState::advanceInventoryState(uint rng)
{
	const int timerAtStep[] = { 2, 2, 2, -1, 5, 0, 21, -1, 5, -1 };
	if (inventoryTimer == 0)
	{
		inventoryTimer = timerAtStep[inventoryStepper];
		if (inventoryTimer == -1)
		{
			if (inventoryStepper == 7)
				inventoryOccupied = false;

			inventoryStepper = 0;
			inventoryTimer = standardRNG(rng, 41) + 90;
			rng = nsmbStep(rng);
		}
		else
			inventoryStepper++;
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
			if (backgroundSteppers[i] == 5)
			{
				backgroundSteppers[i] = 0;
				backgroundTimers[i] = standardRNG(rng, 128);
				rng = nsmbStep(rng);
			}
			else
			{
				backgroundSteppers[i]++;
				backgroundTimers[i] = 4;
			}
		}
		else
			backgroundTimers[i]--;
	}
	return rng;
}

/// <summary>
/// This assumes background RNG is in use, unlike other timeTo methods.
/// </summary>
int BackgroundState::timeUntilBGRNG(int id)
{
	int t = backgroundTimers[id];
	int stepsLeft = 5 - backgroundSteppers[id];
	return t + 5 * stepsLeft + 1;
}
int BackgroundState::timeToInventoryRNG()
{
	if (!inventoryOccupied)
		return -1;

	int t = inventoryTimer + 1;
	if (inventoryStepper <= 3)
	{
		int stepsLeft = 3 - inventoryStepper;
		return t + 3 * stepsLeft;
	}
	else if (inventoryStepper <= 5)
	{
		int stepsLeft = 5 - inventoryStepper;
		return t + 6 * stepsLeft + 1 + 22;
	}
	else if (inventoryStepper == 6)
		return t + 22;
	else if (inventoryStepper == 7)
		return t;
	else if (inventoryStepper <= 9)
	{
		int stepsLeft = 9 - inventoryStepper;
		return t + 6 * stepsLeft;
	}
	else
		return INT32_MAX;
}
int BackgroundState::timeToNextBGRNG()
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
int BackgroundState::timeToNextRNG()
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
