#pragma once

#include "types.h"

class BackgroundState
{
public:
	bool hasBackgroundRNG = false;
	bool inventoryOccupied = false;

	/// <summary>
	/// This would happen before any level-specific loading RNG calls
	/// </summary>
	uint startLevel(uint rng);

	/// <summary>
	/// This should be called after advanceState for the frame.
	/// </summary>
	void beginPlaceInventory();

	/// <summary>
	/// This should be called after advanceState for the frame.
	/// </summary>
	void beginRemoveInventory();

	uint advanceState(uint rng);
	uint advanceMultiple(uint rng, int frames);
	uint advanceUntil(uint rng, int frameCount);

	int getFrames();

private:
	int frameCount = 0;

	int inventoryTimer = 0;
	int inventoryStepper = 0;

	int backgroundTimers[4] = { 0, 0, 0, 0 };
	int backgroundSteppers[4] = { 0, 0, 0, 0 };

	uint advanceInventoryState(uint rng);
	uint advanceBGState(uint rng);

	/// <summary>
	/// This assumes background RNG is in use, unlike other timeTo methods.
	/// </summary>
	int timeUntilBGRNG(int id);
	int timeToInventoryRNG();
	int timeToNextBGRNG();
	int timeToNextRNG();

	uint advanceMultiplePreBackground(int frames, uint rng);
	uint advanceMultipleWithBackground(int frames, uint rng);
};

