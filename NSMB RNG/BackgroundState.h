#pragma once

#include "types.h"

class BackgroundState
{
public:
	uint rng = 0;
	bool hasBackgroundRNG = false;
	bool inventoryOccupied = false;

	/// <summary>
	/// This would happen before any level-specific loading RNG calls
	/// </summary>
	void startLevel();

	/// <summary>
	/// This should be called after advanceState for the frame.
	/// </summary>
	void beginPlaceInventory();

	/// <summary>
	/// This should be called after advanceState for the frame.
	/// </summary>
	void beginRemoveInventory();

	void advanceState();
	void advanceMultiple(int frames);

	int getFrames();

private:
	int frameCount = 0;

	int inventoryTimer = 0;
	int inventoryStepper = 0;

	int backgroundTimers[4] = { 0, 0, 0, 0 };
	int backgroundSteppers[4] = { 0, 0, 0, 0 };

	void advanceInventoryState();
	void advanceBGState();

	/// <summary>
	/// This assumes background RNG is in use, unlike other timeTo methods.
	/// </summary>
	int timeUntilBGRNG(int id);
	int timeToInventoryRNG();
	int timeToNextBGRNG();
	int timeToNextRNG();

	void advanceMultiplePreBackground(int frames);
	void advanceMultipleWithBackground(int frames);
};

