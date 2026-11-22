#pragma once

#include <vector>

#include "types.h"

constexpr int INVENTORY_REOMOVE_TIME = 36;

enum class AreaEntryMethod
{
	NormalLoad = 0,
	DoorNormal,
	DoorShell,
	PipeSide,
	PipeUpSmall,
	PipeUpBig,
	PipeUpMini,
	PipeDown,
};

class BackgroundState
{
public:
	bool hasBackgroundRNG = false;
	bool inventoryOccupied = false;

	/// <summary>
	/// This should happen before any level-specific loading RNG calls
	/// </summary>
	uint startLevel(uint rng, AreaEntryMethod entry);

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

	inline int getFrames() const;
	int timeToNextRNG() const;

	uint64_t hash() const;

private:
	int frameCount = 0;

	int inventoryTimer = 0;
	bool removingInventory = false;

	uint8_t backgroundTimers[4] = { 0, 0, 0, 0 };

	uint advanceInventoryState(uint rng);
	uint advanceBGState(uint rng);

	/// <summary>
	/// This assumes background RNG is in use, unlike other timeTo methods.
	/// </summary>
	int timeUntilBGRNG(int id) const;
	int timeToInventoryRNG() const;
	int timeToNextBGRNG() const;

	// for debug
	std::vector<int> bgTimes() const;

	uint advanceMultiplePreBackground(int frames, uint rng);
	uint advanceMultipleWithBackground(int frames, uint rng);
};

class BackgroundStateWithRng
{
public:
	uint rng = 0;
	BackgroundState bg;

	/// <summary>
	/// This should happen before any level-specific loading RNG calls
	/// </summary>
	uint startLevel(AreaEntryMethod entry);

	/// <summary>
	/// This should be called after advanceState for the frame.
	/// </summary>
	void beginPlaceInventory();

	/// <summary>
	/// This should be called after advanceState for the frame.
	/// </summary>
	void beginRemoveInventory();

	uint advanceState();
	uint advanceMultiple(int frames);
	uint advanceUntil(int frameCount);

	int getFrames() const;
	int timeToNextRNG() const;

	uint64_t hash() const;
};
