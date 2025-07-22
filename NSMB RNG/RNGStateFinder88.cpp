#include "RNGStateFinder88.h"

#include <fstream>
#include <iostream>
#include <string>

#include "RNGMethods.h"
#include "SimpleBackgroundState.h"
#include "types.h"
#include "Volcano.h"

bool fileExists(std::string file);
int bitfieldToList(byte* bitfield, std::string pathList);

extern const byte* valueToBits;// = new byte[]{ 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80 };
const int UNCOMPRESSED_SIZE = 0x100000000 / 8;

int from12EndTo87End(std::string path87End, std::string path12End)
{
	if (fileExists(path87End))
		return 1;
	if (!fileExists(path12End))
	{
		std::cout << "1-2 end file does not exist.";
		return 2;
	}
	std::cout << "Calculating possible RNG states at 8-7 end...\n";

	// Just do a bunch of RNG advances for each state
	// Then add each sucecssive state until it matches one already added.
	int steps =
		532 + // load 1-3
		1 + // load 1-T
		(14 * 5) + 3 + // 1-T bricks and some WJs
		286 + // load 1-T secret end area
		125 + // 1-Cannon
		1845 + // load 5-1
		15 + // some 5-1 BG RNG
		(886 * (2 + 2 + 1)) + // load 5-2 main area
		(4437 * (2 + 1)) + // load 5-2 underground
		40 + // some 5-2 BG RNG
		5838 + 50 + // load 5-3, some bricks and BG
		(537 * 2) + 100 + // some 5-Ghost
		(655 * 2) + // load 8-1
		2367 + 873 + // 8-2 loads
		150 + // some 8-2
		289 + 6071 + 289 + // load 8-3
		1000 + // some 8-3 BG RNG
		(699 * 2) + // load 8-4
		// 430 in 8-Caslte
		// 436 after clearing 8-Caslte
		100 + // some 8-5
		129 + // load 8-5 end area
		857 + 303 + // load 8-6
		6276 + // load 8-7
		0;

	byte* bits = new byte[UNCOMPRESSED_SIZE];
	memset(bits, 0, UNCOMPRESSED_SIZE);

	std::ifstream ifs(path12End, std::ios::binary);
	uint v = 0;
	ifs.read((char*)&v, sizeof(uint));
	while (!ifs.eof() && ifs.good())
	{
		for (int i = 0; i < steps; i++)
			v = nsmbStep(v);
		while ((bits[v >> 3] & valueToBits[v & 7]) == 0)
		{
			bits[v >> 3] = bits[v >> 3] | valueToBits[v & 7];
			v = nsmbStep(v);
		}

		ifs.read((char*)&v, sizeof(uint));
	}
	ifs.close();

	// write
	bitfieldToList(bits, path87End);
	delete[] bits;
	return 0;
}
bool IsRockSpawnedFarEnough(VolcanoSimulator& vm)
{
	RockData* rd = vm.GetRocks();
	for (int i = 0; i < 10; i++)
	{
		if (rd[i].X >= 0x8f6000 && rd[i].vSpeed == -0x1900 && rd[i].isBig == false)
			return true;
	}
	return false;
}
int TimeToHittingUpperBrick(RockData* rd, int rid)
{
	int distance = rd[rid].Y - 0xFFEA0000;
	if (distance < 0) return 0;
	int speed = -(int)rd[rid].vSpeed;
	return (distance + speed - 1) / speed;
}
int TimeToHittingLowerBrick(RockData* rd, int rid)
{
	int distance = rd[rid].Y - 0xFFE90000;
	if (distance < 0) return 0;
	int speed = -(int)rd[rid].vSpeed;
	return (distance + speed - 1) / speed;
}
int IsBigRockSpawnedFarEnough(RockData* rd)
{
	for (int i = 0; i < 10; i++)
	{
		if (rd[i].Y != 0 && rd[i].X >= 0x9e5000 && rd[i].isBig == true)
			return i;
	}
	return -1;
}
int IsSmallRockSpawnedCorrectly(RockData* rd, int idBig, int framesElapsed)
{
	int ttb = TimeToHittingUpperBrick(rd, idBig);
	for (int i = 0; i < 10; i++)
	{
		if (rd[i].Y != 0 && rd[i].X >= 0x9d0000)
		{
			uint rockSize = 0x8000; if (rd[i].isBig) rockSize *= 2;
			int framesSinceSpawn = ((rockSize - 0x00122000) - rd[i].Y) / -(int)rd[i].vSpeed - 1;
			framesElapsed -= framesSinceSpawn;
			if (framesElapsed < 0) framesElapsed = 0;
			if (rd[i].X < (uint)0x9e0000 + (framesElapsed * 0x2000) && TimeToHittingUpperBrick(rd, i) >= ttb)
				return i;
		}
	}
	return -1;
}
bool fromPipeToEnd(uint atPipe, VMExternals* vme, uint options)
{
	uint* v = new uint;
	*v = atPipe;

	// Mini area
	SimpleBackgroundState bg(v);
	bg.hasBackgroundRNG = false;
	bg.inventoryOccupied = true;
	bg.startLevel();
	bg.advanceMultiple(121);
	nsmbStepP(v); // wall jump
	bg.advanceMultiple(45);
	if (options & 1) nsmbStepP(v);
	bg.advanceMultiple(59);
	if (options & 2) nsmbStepP(v);
	bg.advanceMultiple(249);
	nsmbStepP(v); // wall jump
	bg.advanceMultiple(424);
	nsmbStepP(v); // wall jump
	bg.advanceMultiple(85);
	nsmbStepP(v); // wall jump
	bg.advanceMultiple(23);
	nsmbStepP(v); // wall jump
	bg.advanceMultiple(22);
	nsmbStepP(v); // wall jump
	bg.advanceMultiple(28);
	nsmbStepP(v); // wall jump
	bg.advanceMultiple(61);

	// Back to the main area
	bg = SimpleBackgroundState(v);
	bg.hasBackgroundRNG = false;
	bg.inventoryOccupied = true;
	bg.startLevel(); // has RNG call
	for (int i = 0; i < 921; i++) // load 8-8
		nsmbStepP(v);
	bg.advanceMultiple(96); // pipe entry has extra frames
	VolcanoSimulator vm(v);
	vm.externalFactors = vme;
	vm.FrameAdvance(); // IGT frames is still 0
	bg.beginRemoveInventory();

	for (int i = 0; i < 116; i++)
	{
		bg.advanceState();
		vm.externalFactors++;
		vm.FrameAdvance();
	}
	// collected shell

	// Spawn block at height 8 to be hit by rock id 0 if it spawns within range of the starman block
	int frame = 116;
	RockData* rd = vm.GetRocks();
	while (rd[0].Y == 0)
	{
		vm.externalFactors++;
		vm.FrameAdvance();
		frame++;
	}
	if (options & 8)
	{
		// Can't be done when _CheckPatternsForThidHalf returns true.
		// Which is what I found that works.
		if (rd[0].X < 0x790000 + 48 * 2 * 0x1000)
		{
			rd[0].X = 0x788000;
			vm.SpawnBlock(0x78, 8);
		}
	}

	if ((options & 4) && !vm._CheckPatternsForThidHalf())
	{
		delete v; return false;
	}

	// rock cannot spawn far enough prior to frame 206
	for (; frame < 205; frame++)
	{
		vm.externalFactors++;
		vm.FrameAdvance();
	}
	// First rock must spawn far enough right
	int rid1 = IsBigRockSpawnedFarEnough(rd);
	while (rid1 == -1)
	{
		int tts = vm.TimeToNextRockSpawn() + frame;
		if (tts > 273) break;
		for (; frame < tts; frame++)
		{
			vm.externalFactors++;
			vm.FrameAdvance();
		}
		rid1 = IsBigRockSpawnedFarEnough(rd);
	}
	if (rid1 == -1 || TimeToHittingUpperBrick(rd, rid1) + frame >= 266)
	{
		delete v; return false;
	}
	return vm.TimeToNextRockSpawn() < 21;

	//// Is it impossible to make things work without breaking rock 1?
	//// Yes. Breaking rock 1 was mainly a positionPattern 2 thing. I ended up with pattern 5. (Though pattern 5 might work breaking rocks 0 or 1...)
	//if (options & 8)
	//{
	//	rd[1].Y = 0;
	//	for (int i = 0; i < 16; i++)
	//		nsmbStepP(v);
	//}

	//// Second rock must break brick at least by frame 273
	//int frameAtBig = 207; // Earliest it can spawn; used to check how far I can scroll the camera for the next rock
	//int rid2 = IsSmallRockSpawnedCorrectly(rd, rid1, frame - frameAtBig);
	//while (rid2 == -1)
	//{
	//	int tts = vm.TimeToNextRockSpawn() + frame;
	//	if (tts > 273) break;
	//	for (; frame < tts; frame++)
	//		vm.FrameAdvance();
	//	int rid2 = IsSmallRockSpawnedCorrectly(rd, rid1, frame - frameAtBig);
	//}

	//delete v;
	//return rid2 != -1 && TimeToHittingLowerBrick(rd, rid2) + frame <= 273;
}
uint isGoodToPipe(uint initial, VMExternals* mcdata)
{
	uint* v = new uint;
	*v = initial;

	// check if state gives mini mushroom
	if (postStandardRNG(nsmbStepP(v), 2) != 1) // hammer bro
	{
		delete v; return 0;
	}
	SimpleBackgroundState bg(v);
	bg.hasBackgroundRNG = false;
	bg.inventoryOccupied = true;
	bg.startLevel(); // has RNG call
	for (int i = 0; i < 921; i++) // load 8-8
		nsmbStepP(v);
	if (redBlockPowerup(*v, false, true) != 1) // mini
	{
		delete v; return 0;
	}
	nsmbStepP(v);

	// set up simulators
	bg.advanceMultiple(-bg.getFrames());
	VolcanoSimulator vm(v);
	vm.externalFactors = mcdata;
	vm.FrameAdvance(); // IGT frames is still 0

	// frame advance both simulators and update VMExternals
	for (int i = 0; i < 29; i++)
	{
		bg.advanceState();
		vm.externalFactors++;
		vm.FrameAdvance();
	}
	bg.advanceState();
	vm.externalFactors++;
	vm.FrameAdvance();
	for (int i = 30; i < 126; i++)
	{
		bg.advanceState();
		vm.externalFactors++;
		vm.FrameAdvance();
	}
	bg.advanceMultiple(42); // collecting mini
	for (int i = 126; i < 128; i++)
	{
		bg.advanceState();
		vm.externalFactors++;
		vm.FrameAdvance();
	}
	bg.advanceState();
	nsmbStepP(v); // walljump (IGT frames is 128 before, 129 after; happens after inventory)
	vm.externalFactors++;
	vm.FrameAdvance();
	for (int i = 129; i < 311; i++)
	{
		bg.advanceState();
		vm.externalFactors++;
		vm.FrameAdvance();
	}
	bg.advanceState();
	nsmbStepP(v); // double jump
	vm.externalFactors++;
	vm.FrameAdvance();
	for (int i = 312; i < 583; i++)
	{
		bg.advanceState();
		vm.FrameAdvance();
		vm.externalFactors++;
	}
	bg.advanceState();
	nsmbStepP(v); // double jump
	vm.externalFactors++;
	vm.FrameAdvance();
	for (int i = 584; i < 736; i++)
	{
		bg.advanceState();
		vm.externalFactors++;
		vm.FrameAdvance();
	}

	bool goodRock = IsRockSpawnedFarEnough(vm);
	if (goodRock)
	{
		for (int i = 736; i < 850; i++) // to pipe
		{
			bg.advanceState();
			vm.externalFactors++;
			vm.FrameAdvance();
		}
		bg.advanceState();
		vm.FrameAdvance();
		bg.advanceMultiple(25); // going in pipe animation

		uint temp = *v;
		delete v;
		return temp;
	}

	delete v;
	return 0;
}

int from87EndTo88Pipe(std::string path88Pipe, std::string path87End, std::string pathMarioCamData)
{
	if (fileExists(path88Pipe))
		return 1;
	if (!fileExists(path87End))
	{
		std::cout << "8-7 end file does not exist.";
		return 2;
	}
	if (!fileExists(pathMarioCamData))
	{
		std::cout << "MarioCamData file does not exist.";
		return 2;
	}
	std::cout << "Calculating possible RNG states at 8-8 pipe...\n";

	// get mario cam data
	std::ifstream ifsMarioCam(pathMarioCamData, std::ios::binary);
	VMExternals mcdata[0x1a98 / 8];
	ifsMarioCam.read((char*)mcdata, sizeof(mcdata));
	ifsMarioCam.close();

	// set up input file reading and output file stream
	std::ifstream ifs(path87End, std::ios::binary);
	std::ofstream ofs(path88Pipe, std::ios::binary);

	uint* v = new uint;
	// loop
	while (!ifs.eof() && ifs.good())
	{
		ifs.read((char*)v, sizeof(uint));
		if (isGoodToPipe(*v, mcdata))
		{
			ofs.write((char*)v, sizeof(uint));
			//std::cout << initial << '\n';
			continue;
		}
	}

	ifs.close();
	ofs.close();

	delete v;
	return 0;
}

int from88PipeTo88End(std::string path88End, std::string path88Pipe, std::string pathMarioCamData, std::string pathDataThirdHalf)
{
	//if (fileExists(path88End))
	//	return 1;
	if (!fileExists(path88Pipe))
	{
		std::cout << "8-7 end file does not exist.";
		return 2;
	}
	if (!fileExists(pathMarioCamData))
	{
		std::cout << "MarioCamData file does not exist.";
		return 2;
	}
	std::cout << "Calculating possible RNG states at 8-8 end...\n";

	// get mario cam data
	std::ifstream ifsMarioCam(pathMarioCamData, std::ios::binary);
	VMExternals mcdata[0x1a98 / 8];
	ifsMarioCam.read((char*)mcdata, sizeof(mcdata));
	ifsMarioCam.close();
	std::ifstream ifsMarioCam2(pathDataThirdHalf, std::ios::binary);
	VMExternals mcdata2[0x8c8 / 8];
	ifsMarioCam2.read((char*)mcdata2, sizeof(mcdata2));
	ifsMarioCam2.close();

	// set up input file reading and output file stream
	std::ifstream ifs(path88Pipe, std::ios::binary);
	//std::ofstream ofs(path88End, std::ios::binary);

	uint* v = new uint;
	ifs.read((char*)v, sizeof(uint));
	// loop
	while (!ifs.eof() && ifs.good())
	{
		uint atPipe = isGoodToPipe(*v, mcdata);
		if (atPipe == 0)
			throw "Got bad 88Pipe value.";

		for (int i = 4; i < 8; i++)
		{
			if (fromPipeToEnd(atPipe, mcdata2, i))
			{
				//ofs.write((char*)v, sizeof(uint));
				//ofs.write((char*)&atPipe, sizeof(uint));
				//ofs.write((char*)&i, sizeof(uint));
				std::cout << *v << ", Pipe: " << atPipe << ", Option " << i << '\n';
			}
		}

		ifs.read((char*)v, sizeof(uint));
	}

	//ifs.read((char*)v, sizeof(uint));
	//// loop
	//uint atPipe = 0x0250632e;
	//while (atPipe != 0)
	//{
	//	for (int i = 0; i < 16; i += 8)
	//	{
	//		if (fromPipeToEnd(atPipe, mcdata2, i))
	//			std::cout << *v << ", Pipe: " << atPipe << ", Option " << i << '\n';
	//	}
	//	atPipe++;
	//}


	ifs.close();
	//ofs.close();

	delete v;
	return 0;
}