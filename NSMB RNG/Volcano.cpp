// This is a WIP decompilation.

#include "types.h"
#include "RNGMethods.h"
#include "Volcano.h"

namespace fullyEmulated
{
int* getPtrToMarioOrLuigi(int id)
{
	// placeholder while decompiling
	return NULL;
}
int findActorByType(int t, int startFromObj)
{
	return 0;
}

struct Vec2 {
	uint ptrToSomething;
	uint x;
	uint y;
};
struct Vec3Short {
	uint ptrToSomething;
	short x, y, z;
};
struct RocksCollection {
	Vec2 rockPosition[10];
	Vec2 rockVelocity[10];
	Vec2 rockSize[10];
	Vec3Short rockRotation[10];
	// 0x1E0 / 0xD4C
	ushort spawnedBigRockFlags;
	ushort activeFlags;
	ushort invisibleFlags; // 0xD50
	ushort shouldBreakFlags;
	ushort eatenByFlagpoleFlags;
	byte rockSpawnTimer;
	byte rocksRemaining; // In foreground: direction of first rock (0-2)
	byte positionPattern;
	byte sizePattern;
	byte fastBigRocksRemaining;
	byte playerId;
	byte someFlags[10]; // 0xD5C
	byte someTimer[10]; // 0xD66
	int somePhaseHasStarted; // 0xD70
};
struct VolcanoRocks;
struct RockSomething {
	byte unknown00[4];
	VolcanoRocks* parent;
	byte unknown08[4];
	uint unknown0C;
	uint unknown10;
	uint unknown14;
	uint unknown18;
	uint unknown1C;
	uint unknown20;
	byte unknown24;
	byte unknown25;
	ushort unknown26;
	ushort unknown28;
	ushort unknown2A;
	uint unknown2C;
	byte unknown30[0x74];
	byte unknownA4;
	byte unknownA5;
	byte unknownA6;
	byte unknownA7;
	byte unknownA8;
	byte unknownA9[0x7];
	// Size 0xB0
};
struct VolcanoRocks {
	byte possiblyGenericObjStuff[0x2CC];
	byte timeToForeground;
	byte unknown2CD[0x1BF];
	RockSomething unknown48C[10];
	// 0xB6C
	RocksCollection rocks;
};

uint rng;
void func_0x020a47a0(RockSomething& rockData, VolcanoRocks* volcanoRocksObj, int param_4)
{
	byte initData[] = {
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x60, 0x00, 0x00, 0x00, 0x60, 0x00, 0x00,
		0x09, 0x00, 0x93, 0x00, 0x00, 0x00, 0x00, 0x80
	};
	rockData.parent = volcanoRocksObj;
	memcpy(&rockData.unknown14, initData, 0x18);
	//rockData.unknown14 = somePtr[0];
	//rockData.unknown18 = somePtr[1];
	//rockData.unknown1C = somePtr[2];
	//rockData.unknown20 = somePtr[3];
	//rockData.unknown24 = (byte)somePtr[4];
	//rockData.unknown25 = ((byte*)somePtr)[0x11];
	//rockData.unknown26 = ((ushort*)somePtr)[0x12 / 2];
	//rockData.unknown26 = ((ushort*)somePtr)[0x14 / 2];
	//rockData.unknown26 = ((ushort*)somePtr)[0x16 / 2];
	//rockData.unknown2C = somePtr[6];
	rockData.unknownA4 = param_4; // This might just be a compiler artifact. This func is a SUB (no register saving, only called from one place)
	rockData.unknownA5 = 0;
	rockData.unknownA6 = 0;
	return;
}
void func_0x020a46bc(RockSomething& rockData)
{
	if (rockData.unknownA8 == 0)
	{
		rockData.unknown0C = 0; // A pointer to an object piece, most of the time it points to something in Mario
		// DAT_ov9_0__020caac8 = &rockData; That pointer is set
		if (rockData.unknown0C == 0)
		{
			rockData.unknown10 = 0; // Another pointer to object piece, varies more
			// _DAT_ov9_0__020caac4 = &rockData;
		}
		else
		{
			rockData.unknown10 = rockData.unknown0C + 0x10;
			//*(int*)(rockData.unknown0C + 0x10) = &rockData;
		}
		rockData.unknownA8 = 1;
		return;
	}
	// _DAT_ov9_0__020caac4 = 0;
	return;
}
void SpawnForegroundRock(VolcanoRocks volcanoRocksObj, uint rockId)
{
	byte sizes[] = {
		0, 0, 0, 1, 0, 0, 0, 0, 0, 0, // 1 0
		0, 0, 1, 0, 0, 1, 0, 0, 0, 0, // 2
		0, 0, 1, 0, 1, 0, 1, 0, 0, 0, // 3 2
		0, 0, 0, 0, 0, 1, 0, 0, 0, 0, // 1
		0, 1, 0, 0, 0, 0, 1, 0, 0, 0, // 2 4
		1, 0, 1, 0, 0, 1, 0, 0, 0, 0, // 3
		0, 1, 0, 0, 0, 0, 0, 0, 0, 0, // 1 6
		1, 0, 0, 1, 0, 0, 0, 0, 0, 0, // 2
		0, 0, 1, 0, 0, 0, 0, 1, 0, 1, // 3 8
		0, 0, 0, 0, 1, 0, 0, 1, 1, 0  // 2
	};
	byte positions[] = {
		0x8, 0xA, 0x4, 0x7, 0xC, 0x6, 0xB, 0x3, 0x9, 0x5,
		0xF, 0x6, 0x9, 0x5, 0xC, 0x2, 0x8, 0xA, 0x6, 0x7,
		0x4, 0xE, 0x5, 0xF, 0x7, 0xA, 0x6, 0xB, 0xD, 0xC,
		0x3, 0xB, 0x8, 0x1, 0xE, 0x4, 0x6, 0x9, 0x5, 0x2,
		0x8, 0x4, 0xE, 0xC, 0x9, 0x3, 0x7, 0x6, 0x2, 0x4,
		0xB, 0xA, 0x6, 0xF, 0x3, 0xD, 0xE, 0x6, 0x3, 0x1
		//   1         3         5         7         9
	};
	const int flagpoleType = 0x24; // In my objects script, flagpole is 0x31. We're using different offsets to grab type.
	const int camXPtr = 0x20cae1c;
	const int camYPtr = 0x20cad94;

	RocksCollection& rocks = volcanoRocksObj.rocks;
	uint rockBit = 1 << rockId;

	// Rock size
	int rockSize;
	bool isBig = false;
	if (sizes[rocks.sizePattern * 10 + rockId] == 0)
		rockSize = 0x8000;
	else
	{
		rocks.spawnedBigRockFlags = rocks.spawnedBigRockFlags | rockBit;
		isBig = true;
		rockSize = 0x10000;
	}
	rocks.rockSize[rockId].x = rockSize;
	rocks.rockSize[rockId].y = rockSize;


	// Set rock's X location
	int* marioPtr = getPtrToMarioOrLuigi(rocks.playerId);
	int marioXVel = *(marioPtr + 0x34);
	rocks.rockPosition[rockId].x = 0; // *(int*)(camXPtr + rocks.playerId * 4) + marioXVel * 0x20;
	rocks.rockPosition[rockId].x += positions[rocks.positionPattern * 10 + rockId] * 0x10000;
	rocks.rockPosition[rockId].y = 0; //rockSize - *(int*)(camYPtr + rocks.playerId * 4);

	uint rockX = rocks.rockPosition[rockId].x;
	int flagpole = findActorByType(flagpoleType, 0);
	if (((flagpole != 0) && (volcanoRocksObj.possiblyGenericObjStuff[0x2be] == /**(char*)(flagpole + 0x2be)*/ 0)) &&
		(/**(uint*)(flagpole + 0x60)*/0x90000 + -0x20000 < rockX)) {
		rocks.eatenByFlagpoleFlags = rocks.eatenByFlagpoleFlags | rockBit;
		return;
	}

	// Velocity
	int rand = standardRNG(rng, 3);
	rng = nsmbStep(rng);
	if (rand == 2 && isBig) {
		if (rocks.fastBigRocksRemaining == 0)
		{
			rand = standardRNG(rng, 4);
			rng = nsmbStep(rng);
			if (rand != 0)
				rand = 1;
		}
		else
			rocks.fastBigRocksRemaining--;
	}
	int speedOptions[] = { -13 * 0x100, -19 * 0x100, -25 * 0x100 };
	rocks.rockVelocity[rockId].y = speedOptions[rand];
	rocks.rockVelocity[rockId].x = 0;

	// Initial 3-axis rotation
	rand = standardRNG(rng, 16);
	rng = nsmbStep(rng);
	rocks.rockRotation[rockId].x = (short)(rand << 0xc);
	rand = standardRNG(rng, 16);
	rng = nsmbStep(rng);
	rocks.rockRotation[rockId].y = (short)(rand << 0xc);
	rand = standardRNG(rng, 16);
	rng = nsmbStep(rng);
	rocks.rockRotation[rockId].z = (short)(rand << 0xc);

	// ???
	rocks.someFlags[rockId] = 0;
	rocks.shouldBreakFlags = rocks.shouldBreakFlags & ~rockBit;
	rocks.activeFlags = rocks.activeFlags | (ushort)rockBit;
	rocks.invisibleFlags = rocks.invisibleFlags & ~rockBit;
	
	// It is probably safe to ignore these entirely.
	RockSomething varX = volcanoRocksObj.unknown48C[rockId];
	func_0x020a47a0(varX, &volcanoRocksObj, 0);
	func_0x020a46bc(varX);

	volcanoRocksObj.unknown48C[rockId].unknown14 = rockX - volcanoRocksObj.possiblyGenericObjStuff[0x60];
	volcanoRocksObj.unknown48C[rockId].unknown18 = rocks.rockPosition[rockId].y - volcanoRocksObj.possiblyGenericObjStuff[0x64];
	if (isBig)
	{
		volcanoRocksObj.unknown48C[rockId].unknown1C = 0x8000;
		volcanoRocksObj.unknown48C[rockId].unknown20 = 0x8000;
	}
	else
	{
		volcanoRocksObj.unknown48C[rockId].unknown1C = 0x4000;
		volcanoRocksObj.unknown48C[rockId].unknown20 = 0x4000;
	}
}

} // namespace

//#define DEBUGPRINTS

byte sizePatterns[] = {
	0, 0, 0, 1, 0, 0, 0, 0, 0, 0, // 0 (1)
	0, 0, 1, 0, 0, 1, 0, 0, 0, 0, // 2
	0, 0, 1, 0, 1, 0, 1, 0, 0, 0, // 3
	0, 0, 0, 0, 0, 1, 0, 0, 0, 0, // 1
	0, 1, 0, 0, 0, 0, 1, 0, 0, 0, // 2
	1, 0, 1, 0, 0, 1, 0, 0, 0, 0, // 3
	0, 1, 0, 0, 0, 0, 0, 0, 0, 0, // 1
	1, 0, 0, 1, 0, 0, 0, 0, 0, 0, // 7 (2)
	0, 0, 1, 0, 0, 0, 0, 1, 0, 1, // 3
	0, 0, 0, 0, 1, 0, 0, 1, 1, 0  // 2
};
byte positionPatterns[] = {
	0x8, 0xA, 0x4, 0x7, 0xC, 0x6, 0xB, 0x3, 0x9, 0x5, // 0
	0xF, 0x6, 0x9, 0x5, 0xC, 0x2, 0x8, 0xA, 0x6, 0x7,
	0x4, 0xE, 0x5, 0xF, 0x7, 0xA, 0x6, 0xB, 0xD, 0xC, // 2
	0x3, 0xB, 0x8, 0x1, 0xE, 0x4, 0x6, 0x9, 0x5, 0x2,
	0x8, 0x4, 0xE, 0xC, 0x9, 0x3, 0x7, 0x6, 0x2, 0x4, // 4
	0xB, 0xA, 0x6, 0xF, 0x3, 0xD, 0xE, 0x6, 0x3, 0x1
};
int speedOptions[] = { -13 * 0x100, -19 * 0x100, -25 * 0x100 };

void RockCollection::Init(VolcanoSimulator* parent, uint* rng)
{
	memset(&this->rocks, 0, sizeof(this->rocks));

	this->rng = rng;
	this->parent = parent;

	isBackground = true;
	timerToForeground = 0;
	rockSpawnTimer = 0;
	frameCount = 0;
	fastBigRocksLeft = 0;
	positionPattern = sizePattern = 0;

	// One RNG call for the direction of the first rock spewn
	nsmbStepP(this->rng);
	rocksToSpawn = 10;
	isActive = true;
}
void RockCollection::MoveToForeground()
{
	isBackground = false;
	isActive = true;
	rocksToSpawn = 7 + postStandardRNG(nsmbStepP(rng), 4);
	positionPattern = postStandardRNG(nsmbStepP(rng), 6);
	sizePattern = postStandardRNG(nsmbStepP(rng), 10);
	fastBigRocksLeft = 1;
	rockSpawnTimer = 0;
}
void RockCollection::FrameAdvance()
{
	if (isBackground)
		FrameAdvanceB();
	else
		FrameAdvanceF();

	frameCount++;
}
void RockCollection::FrameAdvanceB()
{
	// One frame after they all become invisible, they all become inactive.
	// So check that here.
	if (timerToForeground != 0)
	{
		timerToForeground--;
		if (timerToForeground == 0)
			MoveToForeground();
	}
	else
	{
		if (frameCount != 0)
		{
			bool anyActive = false;
			for (int i = 0; i < 10; i++)
			{
				if (rocks[i].Y != 0)
				{
					anyActive = true;
					break;
				}
			}
			if (!anyActive)
			{
				timerToForeground = 0x20;
				isActive = false;
				return;
			}
		}

		if (rockSpawnTimer == 0)
			SpewNextRock();
		else
			rockSpawnTimer--;
		// Move all active rocks
		for (int i = 0; i < 10; i++)
		{
			if (rocks[i].Y != 0)
			{
				rocks[i].Y += rocks[i].vSpeed;
				if (rocks[i].Y > 0xFFEFE000)
					rocks[i].Y = 0;
			}
		}
	}
}
void RockCollection::FrameAdvanceF()
{
	if (rockSpawnTimer == 0)
	{
		rockSpawnTimer = postStandardRNG(nsmbStepP(rng), 8) + 0x10;
		// Which rock will be spawned?
		if (rocksToSpawn > 0)
		{
			rocksToSpawn--;
			int rockId = GetNextRockId();
			// Location, size
			int rockSize;
			if (sizePatterns[sizePattern * 10 + rockId] == 0)
			{
				rocks[rockId].isBig = false;
				rockSize = 0x8000;
			}
			else
			{
				rocks[rockId].isBig = true;
				rockSize = 0x10000;
			}
			rocks[rockId].X = parent->externalFactors->CamX + parent->externalFactors->MarioXVel * 0x20;
			rocks[rockId].X += positionPatterns[positionPattern * 10 + rockId] * 0x10000;
			rocks[rockId].Y = rockSize - 0x00122000; // CamY never changes in 8-8, always 0x00122000

			// Velocity
			int rand = postStandardRNG(nsmbStepP(rng), 3);
			if (rand == 2 && rocks[rockId].isBig) {
				if (fastBigRocksLeft == 0)
				{
					rand = postStandardRNG(nsmbStepP(rng), 4);
					if (rand != 0)
						rand = 1;
				}
				else
					fastBigRocksLeft--;
			}
			rocks[rockId].vSpeed = speedOptions[rand];
			// Orientation
			nsmbStepP(rng);
			nsmbStepP(rng);
			nsmbStepP(rng);
		}
	}
	else if (rocksToSpawn != 0)
		rockSpawnTimer--;

	// Move all active rocks
	int activeCount = 0;
	for (int i = 0; i < 10; i++)
	{
		if (rocks[i].Y != 0)
		{
			rocks[i].Y += rocks[i].vSpeed;
			int rockBlockX = rocks[i].X >> 16;
			uint blockHeight = parent->GetBlockHeight(rockBlockX);
			uint rockBlockY = (rocks[i].Y - 0x8001) & 0xffff0000;
			bool rockBroke = false;
			// Hitting a block, for small rocks
			if (rockBlockY == blockHeight)
			{
				parent->HitBlock(rockBlockX);
				rockBroke = true;
				// RNG from block
				if (blockHeight != parent->GetBlockHeight(rockBlockX))
				{
					for (int j = 0; j < 13; j++)
						nsmbStepP(rng);
#ifdef DEBUGPRINTS
					std::cout << "broke block " << rockBlockX << '\n';
#endif
				}
			}
			// Big rocks can break up to three rocks at a time
			if (rocks[i].isBig)
			{
				// Small rock breaks X+1 at 1C0000-1CFFFF
				// Big rock breaks X+1 at   1B5000-1DBFFF
				rockBlockX = (rocks[i].X - 0xC000) >> 16;
				blockHeight = parent->GetBlockHeight(rockBlockX);
				if (rockBlockY == blockHeight)
				{
					parent->HitBlock(rockBlockX);
					rockBroke = true;
					if (blockHeight != parent->GetBlockHeight(rockBlockX))
					{
						for (int j = 0; j < 13; j++)
							nsmbStepP(rng);
					}
#ifdef DEBUGPRINTS
					std::cout << "broke block " << rockBlockX << '\n';
#endif
				}
				rockBlockX = (rocks[i].X + 0xB000) >> 16;
				blockHeight = parent->GetBlockHeight(rockBlockX);
				if (rockBlockY == blockHeight)
				{
					parent->HitBlock(rockBlockX);
					rockBroke = true;
					if (blockHeight != parent->GetBlockHeight(rockBlockX))
					{
						for (int j = 0; j < 13; j++)
							nsmbStepP(rng);
#ifdef DEBUGPRINTS
						std::cout << "broke block " << rockBlockX << '\n';
#endif
					}
				}
			}
			if (rockBroke)
			{
				rocks[i].Y = 0;
				// RNG from rock
				int rngCalls = 16;
				if (rocks[i].isBig) rngCalls = 24;
				for (int j = 0; j < rngCalls; j++)
					nsmbStepP(rng);
			}
			else if (rocks[i].Y >= 0xFFDBE000)
				activeCount++;
		}
	}
	if (activeCount == 0)
		isActive = false;
}
void RockCollection::SpewNextRock()
{
	rockSpawnTimer = postStandardRNG(nsmbStepP(rng), 4) + 2;
	int id = 10 - rocksToSpawn;
	if (id == 10)
		return;
	// size, speed, rotation
	rocks[id].Y = 0xFFEB0000;
	nsmbStepP(rng);
	rocks[id].vSpeed = postStandardRNG(nsmbStepP(rng), 4) * 0x200 + 0x2000;
	nsmbStepP(rng);
	rocksToSpawn--;
}
int RockCollection::GetNextRockId()
{
	for (int i = 0; i < 10; i++)
	{
		if (rocks[i].Y == 0)
			return i;
	}
	return -1;
}

// Block heights in 8-8
// I will need to run the simulation multiple times to add enemys
byte blockHeights[] = {
	/* enemies and scrolling options                                    0x10                                            0x20                                                                                                                                                                                                                                                       scroll                      -enemy-                  */
	/* highest block */ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 1, 1, 5, 5, 5, 5, 1, 1, 8, 8, 8, 8, 8, 8, 8, 1, 1, 4, 9, 4, 9, 4, 9, 4, 1, 1, 1, 5, 5, 9, 5, 5, 5, 5, 5, 99, 99, 1, 1, 1, 1, 99, 99, 1, 1, 1, 1, 99, 99, 1, 1, 1, 2, 7, 7, 2, 1, 1, 1, 1, 5, 1, 1, 5, 1, 1, 5, 1, 1, 1, 1, 6, 6, 6, 6, 6, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 6, 6, 6, 6, 6, 2, 2, 02, 02, 2, 2, 2, 02, 2, 02, 2, 2, 02, 02, 02, 2, 2, 02, 02, 2, 2, 1, 9, 9, 9, 9, 1, 1,
	/* second block  */ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 8, 8, 8, 8, 1, 1, 1, 1, 8, 8, 8, 8, 1, 1, 1, 1, 1, 1, 1, 1, 8, 8, 1, 5, 1, 8, 8, 1, 1, 4, 4, 4, 4, 4, 4, 4, 1, 1, 1, 1, 5, 5, 5, 1, 5, 5, 5, 99, 99, 1, 1, 1, 1, 99, 99, 1, 1, 1, 1, 99, 99, 1, 1, 1, 2, 7, 7, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 99, 99, 2, 2, 2, 99, 0, 99, 2, 2, 99, 99, 99, 2, 2, 99, 99, 2, 2, 1, 8, 6, 6, 8, 1, 1,
	/* unbreakable   */ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 8, 8, 8, 8, 1, 1, 1, 1, 8, 8, 8, 8, 1, 1, 1, 1, 1, 1, 1, 1, 8, 8, 1, 1, 1, 8, 8, 1, 1, 4, 4, 4, 4, 4, 4, 4, 1, 1, 1, 1, 5, 5, 5, 1, 5, 5, 5, 99, 99, 1, 1, 1, 1, 99, 99, 1, 1, 1, 1, 99, 99, 1, 1, 1, 2, 7, 7, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 99, 99, 2, 2, 2, 99, 0, 99, 2, 2, 99, 99, 99, 2, 2, 99, 99, 2, 2, 1, 7, 1, 1, 7, 1, 1
};
// Block is interest is at 145 (0x91)
RockData* VolcanoSimulator::GetRocks()
{
	if (rockCollections.begin() == rockCollections.end()) return 0;
	return rockCollections.front()->rocks;
}
VolcanoSimulator::VolcanoSimulator(uint* rng)
{
	// Inital camera position in 8-8
	CamY = 0x00122000;
	externalFactors = &defaultExternals;
	externalFactors->CamX = 0x00010000;
	externalFactors->MarioXVel = 0;

	// Often it will seem like 31 is correct, due to mismatching frame boundaries.
	timeToNextEruption = 30;
	this->rng = rng;
	memcpy(blocks, blockHeights, sizeof(blockHeights) / 3);
	// Our first frame advance happens before the emulated frame boundary, so we'll see a frame of volcano activity before IGT Frames goes to 1
	frameCount = -1;

	// Ensure everything is initialized
	framesOfScreenShake = 0;
	waitingForForeground = 0;
	memset(blocksBroken, 0, sizeof(blocksBroken));
}
VolcanoSimulator::~VolcanoSimulator()
{
	for (RockCollection* rc : rockCollections)
		delete rc;
}
void VolcanoSimulator::DespawnRocks(RockCollection* rc)
{
	rockCollections.remove(rc);
	delete rc;
}
void VolcanoSimulator::FrameAdvance()
{
	bool anyWaitingForForeground = false;
	// We make manual use of an interator instead of a for loop
	// This is because removing the current value might invalidate the iterator
	auto it = rockCollections.begin();
	while (it != rockCollections.end())
	{
		RockCollection* rc = *it;
		it++;

		if (!rc->isActive)
		{
			// Despawn if it is inactive and not the background rocks destined for the foreground.
			if (!rc->isBackground || (rc != waitingForForeground && waitingForForeground != 0))
			{
				DespawnRocks(rc);
				continue;
			}
			else
			{
				// Make a note of if it is destined for the foreground
				waitingForForeground = rc;
				anyWaitingForForeground = true;
			}
		}

		rc->FrameAdvance();
	};
	if (!anyWaitingForForeground)
		waitingForForeground = 0;

	timeToNextEruption--;
	if (timeToNextEruption == 0)
	{
		int eX = (externalFactors->CamX >> 12) & 0x3ff;
		int eruptions;
		if (eX < 0x10 || eX >= 0x21C)
			eruptions = 1;
		else
			eruptions = 2;
		while (eruptions > 0)
		{
			RockCollection* rc = new RockCollection();
			rc->Init(this, rng);
			rockCollections.push_back(rc);
			eruptions--;
		}

		timeToNextEruption = 448;
		framesOfScreenShake = 60;
	}

	if (framesOfScreenShake != 0)
	{
		// Actual in-game forumula uses a fixed point value to scale the screen shake
		// The scale is decreased each frame by the formula
		// newScale = ROUND(scale*(4000/4096))
		// scale = min(newScale, scale - (96/4096))
		// unitl 0, at which point screen shake stops.
		framesOfScreenShake--;
		nsmbStepP(rng);
	}

	frameCount++;
}
void VolcanoSimulator::HitBlock(int X)
{
	if (blocksBroken[X] < 2) blocksBroken[X]++;
	blocks[X] = blockHeights[X + sizeof(blockHeights) / 3 * blocksBroken[X]];
}
uint VolcanoSimulator::GetBlockHeight(int X)
{
	int heightInBlocks = blocks[X];
	return 0xFFE10000 + heightInBlocks * 0x10000;
}
int VolcanoSimulator::GetFrameCount()
{
	return frameCount;
}

bool RockCollection::DoneSpawning()
{
	return !isBackground && rocksToSpawn == 0;
}
bool VolcanoSimulator::DoneSpawningThisEruption()
{
	if (rockCollections.begin() == rockCollections.end())
		return true;
	RockCollection* rc = rockCollections.front();
	return rc->DoneSpawning();
}
int RockCollection::TimeToNextRockSpawn()
{
	if (isBackground) return 25;
	return rockSpawnTimer + 1;
}
int VolcanoSimulator::TimeToNextRockSpawn()
{
	if (rockCollections.begin() == rockCollections.end()) return 100;
	return rockCollections.front()->TimeToNextRockSpawn();
}
bool RockCollection::_CheckPatternsForThidHalf()
{
	return (positionPattern == 5) // Originally I thought pattern 2 would be best. It might still work, but 5 is easier.
		&& (sizePattern == 0 || sizePattern == 7);
}
bool VolcanoSimulator::_CheckPatternsForThidHalf()
{
	if (rockCollections.begin() == rockCollections.end()) return false;
	return rockCollections.front()->_CheckPatternsForThidHalf();
}
void VolcanoSimulator::SpawnBlock(int x, int y)
{
	blocks[x] = y;
}
