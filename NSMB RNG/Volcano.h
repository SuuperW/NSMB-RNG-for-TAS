#pragma once

#include "types.h"
#include <list>

struct RockData {
	uint X, Y;
	uint vSpeed;
	bool isBig;
};

class VolcanoSimulator;
class RockCollection {
public:
	RockData rocks[10];
	bool isActive;
	bool isBackground;

	void Init(VolcanoSimulator* parent, uint* rng);
	void FrameAdvance();
	bool DoneSpawning();
	int TimeToNextRockSpawn();

	bool _CheckPatternsForThidHalf();

private:
	VolcanoSimulator* parent;

	int timerToForeground;
	uint* rng;
	int rockSpawnTimer;
	int rocksToSpawn;
	int positionPattern;
	int sizePattern;
	int fastBigRocksLeft;

	int frameCount;

	void SpewNextRock();
	int GetNextRockId();
	void MoveToForeground();
	void FrameAdvanceB();
	void FrameAdvanceF();
};

struct VMExternals {
	int CamX, MarioXVel;
};
class VolcanoSimulator {
public:
	VMExternals* externalFactors;

	VolcanoSimulator(uint* rng);
	~VolcanoSimulator();

	RockData* GetRocks();
	void Init(uint* rng);
	void FrameAdvance();

	void HitBlock(int X);
	uint GetBlockHeight(int X);
	void SpawnBlock(int x, int y);
	int GetFrameCount();

	bool DoneSpawningThisEruption();
	int TimeToNextRockSpawn();

	bool _CheckPatternsForThidHalf();

private:
	std::list<RockCollection*> rockCollections;
	byte blocks[163];
	byte blocksBroken[sizeof(blocks)];

	uint* rng;
	VMExternals defaultExternals;

	int frameCount;
	int timeToNextEruption;
	RockCollection* waitingForForeground;
	int CamY;

	int framesOfScreenShake;

	void DespawnRocks(RockCollection* rc);
};
