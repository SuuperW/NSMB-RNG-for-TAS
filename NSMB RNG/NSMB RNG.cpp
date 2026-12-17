#include <chrono>
#include <iostream>
#include <fstream>
#include <string>
#include <set>
#include <variant>

#include "EventChecks.hpp"
#include "Route.h"
#include "RNGMethods.h"
#include "SimpleBackgroundState.h"
#include "ToadsState.h"
#include "types.h"
#include "Volcano.h"
#include "RNGStateFinder88.h"
#include "Simulator.hpp"

std::string basePath = "C:\\Users\\W\\Documents\\dev\\NSMB manip TAS RNG\\";

bool fileExists(std::string file)
{
	std::ifstream ifs(file, std::ios::binary);
	bool good = ifs.good();
	ifs.close();
	return good;
}

std::vector<uint> readHexFile(const std::string& filename)
{
	std::ifstream file(filename);
	std::vector<uint> numbers;

	if (!file)
		throw std::runtime_error("Failed to open file: " + filename);

	std::string line;
	while (std::getline(file, line))
	{
		if (line.empty()) continue;
		numbers.push_back(std::stoul(line, nullptr, 16));
	}

	return numbers;
}

bool createUncompressedFileAll1Steps(std::string path)
{
	if (fileExists(path))
		return false;

	byte* bits = new byte[UNCOMPRESSED_SIZE];
	memset(bits, 0, UNCOMPRESSED_SIZE);
	for (uint i = 0; i != UINT32_MAX; i++)
	{
		uint r = nsmbStep(i);
		bits[r >> 3] = bits[r >> 3] | valueToBits[r & 7];
	}
	uint last = nsmbStep(UINT32_MAX);
	bits[last >> 3] = bits[last >> 3] | valueToBits[last & 7];

	std::ofstream fs(path, std::ios::binary);
	fs.write((const char*)bits, UNCOMPRESSED_SIZE);
	fs.close();

	delete [] bits;
	return true;
}

int compressAll1Steps(std::string pathUncompressed, std::string pathCompressed)
{
	if (fileExists(pathCompressed))
		return 1;
	if (!fileExists(pathUncompressed))
	{
		std::cout << "Uncompressed file does not exist.";
		return 2;
	}

	// Format: [4 bytes|RNG value] [4 bytes|number of values after adding 5 each time|minimum 0]
	byte* bits = new byte[UNCOMPRESSED_SIZE];
	std::ifstream ifs(pathUncompressed, std::ios::binary);
	ifs.read((char*)bits, UNCOMPRESSED_SIZE);
	ifs.close();

	std::ofstream ofs(pathCompressed, std::ios::binary);

	uint lastValue = 0; // I know that neither 0 or 5 is the actual first value, so setting 0 should work.
	int count = -1;
	for (uint i = 0; i < UNCOMPRESSED_SIZE; i++)
	{
		for (int b = 0; b < 8; b++)
		{
			bool bitIsSet = (bits[i] & valueToBits[b]) != 0;
			if (bitIsSet)
			{
				uint v = i * 8 + b;
				if (v == lastValue + 5)
					count++;
				else
				{
					// Don't write -1 before first value is written
					if (count != -1)
						// Write count
						ofs.write((char*)&count, sizeof(int));
					// Write next value
					ofs.write((char*)&v, sizeof(uint));
					// Reset count
					count = 0;
				}
				lastValue = v;
			}
		}
	}
	// Write the last count
	ofs.write((char*)&count, sizeof(int));

	ofs.close();
	delete [] bits;
	return 0;
}

int createFile12Blue(std::string path12Blue, std::string pathSingleStep)
{
	if (fileExists(path12Blue))
		return 1;
	if (!fileExists(pathSingleStep))
	{
		std::cout << "Compressed single step file does not exist.";
		return 2;
	}

	std::ifstream ifs(pathSingleStep, std::ios::binary);
	ifs.seekg(0, ifs.end);
	int singleSize = (int)ifs.tellg();
	ifs.seekg(0);
	byte* singles = new byte[singleSize];
	ifs.read((char*)singles, singleSize);
	ifs.close();

	// Since this may take quite some time, I'll include a little progress reporting.
	std::cout << "Finding RNG values after 1-1 load...\n";
	ulong lastProgressReport = 1;

	byte* bits = new byte[UNCOMPRESSED_SIZE];
	memset(bits, 0, UNCOMPRESSED_SIZE);
	const int RNG_LOAD_1_1 = 746;
	const int RNG_WITHIN_1_1 = 891 + 28;
	int index = 0;
	while (index < singleSize)
	{
		uint startRNG = *(uint*)(singles + index);
		index += 4;
		int countRead = *(uint*)(singles + index) + 1;
		index += 4;

		for (int i = 0; i < countRead; i++)
		{
			// Get the RNG value after loading 1-1
			uint rng = predictOpeningCutsceneRNG(startRNG);
			startRNG += 5;
			for (int j = 0; j < RNG_LOAD_1_1; j++)
				rng = nsmbStep(rng);
			for (int j = 0; j < RNG_WITHIN_1_1; j++)
				rng = nsmbStep(rng);
			// Record all results from here to +4 that would give blue shell in 1-2
			for (int j = 0; j < 4; j++)
			{
				if (doesStateGiveBlueFor12_100(rng))
					bits[rng >> 3] = bits[rng >> 3] | valueToBits[rng & 7];
				rng++;
			}
			// Progress report
			if (startRNG > lastProgressReport * 0x400000)
			{
				lastProgressReport++;
				std::cout << lastProgressReport << "/1024\n";
			}
		}
	}
	// Write file
	std::ofstream ofs(path12Blue, std::ios::binary);
	ofs.write((const char*)bits, UNCOMPRESSED_SIZE);
	ofs.close();

	ofs.close();
	delete[] singles;
	delete[] bits;
	return 1;
}

int bitfieldToList(byte* bitfield, std::string pathList)
{
	std::ofstream ofs(pathList, std::ios::binary);
	for (uint i = 0; i < UNCOMPRESSED_SIZE; i++)
	{
		for (int b = 0; b < 8; b++)
		{
			bool bitIsSet = (bitfield[i] & valueToBits[b]) != 0;
			if (bitIsSet)
			{
				uint v = i * 8 + b;
				ofs.write((char*)&v, sizeof(uint));
			}
		}
	}

	bool ofsGood = ofs.good();
	ofs.close();
	return ofsGood ? 0 : 3;
}
int bitfieldToList(std::string pathBitfield, std::string pathList)
{
	if (fileExists(pathList))
		return 1;
	if (!fileExists(pathBitfield))
	{
		std::cout << "Bitfield file does not exist.";
		return 2;
	}
	std::cout << "Turning " << pathBitfield << " to list " << pathList << "\n";

	byte* bits = new byte[UNCOMPRESSED_SIZE];
	std::ifstream ifs(pathBitfield, std::ios::binary);
	ifs.read((char*)bits, UNCOMPRESSED_SIZE);
	ifs.close();

	int result = bitfieldToList(bits, pathList);
	delete[] bits;
	return result;
}

bool doesStateGiveBlue13(uint rng)
{
	// First, a red block must spawn
	if (standardRNG(rng, 3) != 0)
		return false;
	rng = nsmbStep(rng);
	// Next, the two red blocks must move
	if (standardRNG(rng, 2) != 0)
		return false;
	rng = nsmbStep(rng);
	if (standardRNG(rng, 3) != 1)
		return false;
	rng = nsmbStep(rng);
	// Then, load 1-3 and check powerup in red block.
	for (int i = 0; i < 532; i++)
		rng = nsmbStep(rng);

	return redBlockPowerup(rng, true, false).powerup == ENEMY_POWERUP_SHELL;
}
int from11EndTo12End(std::string path12End, std::string path11End)
{
	if (fileExists(path12End))
		return 1;
	if (!fileExists(path11End))
	{
		std::cout << "1-1 end file does not exist.";
		return 2;
	}
	std::cout << "Calculating possible RNG states at 1-2 end...\n";

	// From here, we could calculate expected RNG outcome for any specific way of doing 1-2.
	// However, there is significant potential for RNG control in 1-2, plus we have to play it twice.
	// There's only 1 required RNG result between those two plays. So essentially, we can have any
	// RNG state when going to 1-3 that is compatible with end-of-1-2 overworld RNG.

	// These are the amounts in my current 100% TAS.
	const int RNG_CALLS_LOAD_1_2 = 2550;
	const int RNG_CALLS_IN_1_2_NORMAL = 768;
	const int RNG_CALLS_IN_1_2_SECRET = 539;
	const int RNG_CALLS_OVERWORLD = 3;
	// We'll subtract 60 from the total to account for the possibility of reducing double jumps and bricks.
	const int RNG_CALLS_TOTAL = RNG_CALLS_LOAD_1_2 + RNG_CALLS_IN_1_2_NORMAL + RNG_CALLS_IN_1_2_SECRET + RNG_CALLS_OVERWORLD - 60;

	// Get bitfield for all possible starting values.
	byte* bits = new byte[UNCOMPRESSED_SIZE];
	memset(bits, 0, UNCOMPRESSED_SIZE);
	std::ifstream ifs(path11End, std::ios::binary);

	// This is going to be rather slow...
	uint v = 0;
	ifs.read((char*)&v, sizeof(uint));
	int count = 1;
	while (!ifs.eof() && ifs.good())
	{
		for (int i = 0; i < RNG_CALLS_TOTAL; i++)
			v = nsmbStep(v);
		bits[v >> 3] = bits[v >> 3] | valueToBits[v & 7];

		ifs.read((char*)&v, sizeof(uint));
		count++;
		if ((count & 0xfffff) == 0)
			std::cout << "phase 1: " << (count >> 20) << "\n";
	}
	ifs.close();

	// Add +100 steps for each value
	for (uint i = 0; i < UNCOMPRESSED_SIZE; i++)
	{
		for (int b = 0; b < 8; b++)
		{
			bool bitIsSet = (bits[i] & valueToBits[b]) != 0;
			if (bitIsSet)
			{
				uint v = i * 8 + b;
				v = nsmbStep(v);
				int count = 1;
				while (count < 100 && ((bits[v >> 3] & valueToBits[v & 7]) == 0))
				{
					bits[v >> 3] = bits[v >> 3] | valueToBits[v & 7];
					v = nsmbStep(v);
					count++;
				}
			}
		}
		if ((i & 0xffffff) == 0)
			std::cout << "phase 2: " << (i >> 24) << "\n";

	}

	// Check it works going to 1-3
	for (uint i = 0; i < UNCOMPRESSED_SIZE; i++)
	{
		for (int b = 0; b < 8; b++)
		{
			bool bitIsSet = (bits[i] & valueToBits[b]) != 0;
			if (bitIsSet)
			{
				uint v = i * 8 + b;
				if (!doesStateGiveBlue13(v))
					bits[i] = bits[i] ^ valueToBits[b];
			}
		}
		if ((i & 0xffffff) == 0)
			std::cout << "phase 3: " << (i >> 24) << "\n";
	}

	// Write list file
	bitfieldToList(bits, path12End);
	delete[] bits;
	return 0;
}

int from12EndTo13End(std::string path13End, std::string path12End)
{
	if (fileExists(path13End))
		return 1;
	if (!fileExists(path12End))
	{
		std::cout << "1-2 end file does not exist.";
		return 2;
	}
	std::cout << "Calculating possible RNG states at 1-3 end...\n";

	// I will need to simulate the inventory RNG.
	// I will need to get the time of collecting the inventory powerup, and the time to finish.
	// I see 3 potential places to double-jump, one with timing control.
	// I should be able to simulate the RNG for each possibility: nnn, nny, nln, nen, nly, ney, ynn, yny, yln, yen, yly, yey
	// That will leave me with all possible RNGs at 1-3 end.
	// Check red movement.
	const int timeToShellGrab = 0;
	const int timeToDJ1 = 0;
	const int timeToDJ2Min = 0;
	const int timeToDJ2Max = 0;
	const int timeToDJ3 = 0;
	const int timeToFinish = 0;

	std::ifstream ifs(path12End, std::ios::binary);
	std::ofstream ofs(path13End, std::ios::binary);
	uint v = 0;
	ifs.read((char*)&v, sizeof(uint));
	while (!ifs.eof() && ifs.good())
	{
		//SimpleBackgroundState state;
		//state.hasBackgroundRNG = false;
		//state.inventoryOccupied = false;
		//state.startLevel();
		//state.advanceMultiple(-state.getFrames());
		//state.advanceMultiple(timeToShellGrab);
		//state.beginPlaceInventory();
		//state.advanceMultiple(timeToDJ1 - timeToShellGrab);
		// I've realized there's moer RNG control to be had. Using inventory and getting it back!
		// Calculating everything could mean running over 200 times for each initial RNG value.
		// This isn't a good solution.

		ifs.read((char*)&v, sizeof(uint));
	}
	ifs.close();

	return 0;
}

int FindAllDeadEndStates(std::string pathAllSingleSteps, std::string outputPath)
{
	if (fileExists(outputPath))
		return 1;
	if (!fileExists(pathAllSingleSteps))
	{
		std::cout << "single step file does not exist.";
		return 2;
	}
	std::cout << "Calculating dead end states...\n";

	// Read single steps file
	std::ifstream ifs(pathAllSingleSteps, std::ios::binary);
	ifs.seekg(0, ifs.end);
	int singleSize = (int)ifs.tellg();
	ifs.seekg(0);
	byte* singles = new byte[singleSize];
	ifs.read((char*)singles, singleSize);
	ifs.close();
	
	// Bitfield
	byte* bits = new byte[UNCOMPRESSED_SIZE];
	memset(bits, 0, UNCOMPRESSED_SIZE);

	// All single step values, add to bitfield
	int index = 0;
	while (index < singleSize)
	{
		uint startRNG = *(uint*)(singles + index);
		index += 4;
		int countRead = *(uint*)(singles + index) + 1;
		index += 4;

		for (int i = 0; i < countRead; i++)
		{
			// Work
			bits[startRNG >> 3] = bits[startRNG >> 3] | valueToBits[startRNG & 7];
			// next
			startRNG += 5;
		}
	}

	// All single step values, remove next state for bitfield
	index = 0;
	while (index < singleSize)
	{
		uint startRNG = *(uint*)(singles + index);
		index += 4;
		int countRead = *(uint*)(singles + index) + 1;
		index += 4;

		for (int i = 0; i < countRead; i++)
		{
			// Work
			uint v = nsmbStep(startRNG);
			bits[v >> 3] = bits[v >> 3] & ~valueToBits[v & 7];
			// next
			startRNG += 5;
		}
	}

	bitfieldToList(bits, outputPath);
	delete[] bits;

	return 0;
}
int FindAllBranchStates(std::string pathDeadEnds, std::string outputPath)
{
	if (fileExists(outputPath))
		return 1;
	if (!fileExists(pathDeadEnds))
	{
		std::cout << "dead ends file does not exist.";
		return 2;
	}
	std::cout << "Calculating branch states...\n";

	// Bitfield
	byte* bits = new byte[UNCOMPRESSED_SIZE];
	memset(bits, 0, UNCOMPRESSED_SIZE);

	// files
	std::ifstream ifs(pathDeadEnds, std::ios::binary);
	std::ofstream ofs(outputPath, std::ios::binary);

	uint v = 0;
	ifs.read((char*)&v, sizeof(uint));
	while (!ifs.eof() && ifs.good())
	{
		v = nsmbStep(v);

		while ((bits[v >> 3] & valueToBits[v & 7]) == 0)
		{
			bits[v >> 3] = bits[v >> 3] | valueToBits[v & 7];
			v = nsmbStep(v);
		}

		ofs.write((char*)&v, sizeof(uint));
		ifs.read((char*)&v, sizeof(uint));
	}

	ifs.close();
	ofs.close();

	return 0;
}


StateList EnumerateFromCompressed(std::string path)
{
	StateList list;
	if (!fileExists(path))
	{
		std::cout << "Compressed file does not exist.\n";
		return list;
	}

	std::ifstream ifs(path, std::ios::binary);
	ifs.seekg(0, ifs.end);
	int singleSize = (int)ifs.tellg();
	ifs.seekg(0);
	byte* singles = new byte[singleSize];
	ifs.read((char*)singles, singleSize);
	ifs.close();

	int index = 0;
	while (index < singleSize)
	{
		uint startRNG = *(uint*)(singles + index);
		index += 4;
		int countRead = *(uint*)(singles + index) + 1;
		index += 4;

		for (int i = 0; i < countRead; i++)
		{
			list.list.push_back(startRNG);
			startRNG += 5;
			//if (list.list.size() > 100) break;
		}

		//if (list.list.size() > 100) break;
	}

	return list;
}
void compressPlainListToFile(std::vector<uint>& list, std::string path)
{
	std::ofstream ofs(path, std::ios::binary);
	uint lastValue = list[0];
	ofs.write((char*)&lastValue, sizeof(uint));
	int count = 0;
	for (uint i = 1; i < list.size(); i++)
	{
		uint v = list[i];
		if (v == lastValue + 5)
			count++;
		else
		{
			// Write count
			ofs.write((char*)&count, sizeof(int));
			// Write next value
			ofs.write((char*)&v, sizeof(uint));
			// Reset count
			count = 0;
		}
		lastValue = v;
	}
	// Write the last count
	ofs.write((char*)&count, sizeof(int));

	//bool ofsGood = ofs.good();
	ofs.close();
}

void PrintState(SimpleBackgroundState& bg, VolcanoSimulator& vm)
{
	std::cout << std::dec << "Frame: " << vm.GetFrameCount() << '\n';
	std::cout << "RNG: " << std::hex << *bg.rng << '\n';
	std::cout << "Cam X: " << vm.externalFactors->CamX << '\n';
	RockData* rd = vm.GetRocks();
	if (rd == 0)
		std::cout << "No rocks.\n";
	else
	{
		for (int i = 0; i < 10; i++)
		{
			if (rd[i].Y != 0)
			{
				std::cout << std::dec << i << ": ";
				std::cout << std::hex << rd[i].X << ", " << -(int)rd[i].vSpeed << ", ";
				if (rd[i].isBig)
					std::cout << "big\n";
				else
					std::cout << "small\n";
			}
		}
	}
	std::cout << '\n';
}
void InteractiveVolcano(uint initial, std::string pathMarioCamData)
{
	uint* v = new uint;
	*v = initial;

	std::cout << "Interactive volcano with recorded data. Enter frame to seek forward to.\n";

	// get mario cam data
	std::ifstream ifsMarioCam(pathMarioCamData, std::ios::binary);
	VMExternals mcdata[0x1a98 / 8];
	ifsMarioCam.read((char*)mcdata, sizeof(mcdata));
	ifsMarioCam.close();

	// check if state gives mini mushroom
	if (postStandardRNG(nsmbStepP(v), 2) != 1) // hammer bro
		throw "bad bro";
	SimpleBackgroundState bg(v);
	bg.hasBackgroundRNG = false;
	bg.inventoryOccupied = true;
	bg.startLevel(); // has RNG call
	for (int i = 0; i < 921; i++) // load 8-8
		nsmbStepP(v);
	if (redBlockPowerup(*v, false, true).powerup != 1) // mini
		throw "no mini";
	nsmbStepP(v);

	// set up simulators
	bg.advanceMultiple(-bg.getFrames());
	VolcanoSimulator vm(v);
	vm.externalFactors = mcdata;
	vm.FrameAdvance(); // IGT frames is still 0
	PrintState(bg, vm);

	int frameToInspect;
	std::cin >> frameToInspect;
	while (frameToInspect != -1)
	{
		int actualFrame = vm.GetFrameCount();
		while (actualFrame < frameToInspect)
		{
			bg.advanceState();
			// wall jump, double jumps
			if (actualFrame == 128 || actualFrame == 311 || actualFrame == 583)
				nsmbStepP(v);
			vm.externalFactors++;
			vm.FrameAdvance();
			if (actualFrame == 126)
				bg.advanceMultiple(42); // collecting mini
			actualFrame++;
		}
		PrintState(bg, vm);
		std::cin >> frameToInspect;
	}
}

void GoBackwards()
{
	uint end;
	std::cout << "End state, hex: ";
	std::cin >> std::hex >> end;
	int count;
	std::cout << "Count, dec: ";
	std::cin >> std::dec >> count;

	std::vector<uint> results = getPrecedingStates(end, count);
	for (uint v : results)
	{
		std::cout << std::hex << v << ": " << std::dec;
		byte* b = (byte*)&v;
		std::cout << (int)b[0] << ", " << (int)b[1] << ", " << (int)b[2] << ", " << (int)b[3] << "\n";
	}
}
void Count()
{
	uint start;
	std::cout << "Start state, hex: ";
	std::cin >> std::hex >> start;
	uint end;
	std::cout << "End state, hex: ";
	std::cin >> std::hex >> end;

	constexpr int MAX_CHANGES = 5000000;
	int count = 0;
	uint v = start;
	while (v != end && count < MAX_CHANGES)
	{
		v = nsmbStep(v);
		count++;
	}

	if (count == MAX_CHANGES)
		std::cout << "Did " << MAX_CHANGES << " without finding end state.";
	else
		std::cout << count;
	std::cout << std::endl;
}

void DoInteractive()
{
	while (true)
	{
		std::cout << "1: Count states" << std::endl;
		std::cout << "2: Find predecessors" << std::endl;

		int option = 0;
		std::cin >> std::hex >> option;

		if (option == 1)
			Count();
		else if (option == 2)
			GoBackwards();
		else
			std::cout << "Invalid option" << std::endl;
	}
}

int main100()
{
	// TEST
	//while (true)
	//	GoBackwards();

	StateList list = EnumerateFromCompressed(basePath + "compressedSingleStep.bin");
	list.DoThreaded(Intro);
	compressPlainListToFile(list.list, "compressedAfterIntro.bin");
	//list.Do(Level_11_abc);

	//int end = list.list.size();
	//if (end > 10) end = 10;
	//std::cout << std::hex;
	//for (int i = 0; i < end; i++)
	//{
	//	std::cout << list.list[i] << "\n";
	//}

	return 0;

	// Find all RNG states that can exist after 1 step.
	// This is about 20% of all possible uint32 values.
	createUncompressedFileAll1Steps(basePath + "uncompressedSingleStep.bin");
	if (compressAll1Steps(basePath + "uncompressedSingleStep.bin", basePath + "compressedSingleStep.bin") == 2)
		return 1;

	// Find all RNG states that can exist at 1-1 clear that will give a blue shell in 1-2.
	if (createFile12Blue(basePath + "uncompressed12Blue.bin", basePath + "compressedSingleStep.bin") == 2)
		return 1;
	if (bitfieldToList(basePath + "uncompressed12Blue.bin", basePath + "shellAfter11.bin") == 2)
		return 1;
	
	// Find all RNG states that can exist at last 1-2 clear that will give a mega in 1-3.
	if (from11EndTo12End(basePath + "shellAfter12.bin", basePath + "shellAfter11.bin") == 2)
		return 1;

	// Find all RNG states that maybe can exist at 8-7 clear.
	if (from12EndTo87End(basePath + "allPotential87Clear.bin", basePath + "shellAfter12.bin") == 2)
		return 1;
	// Find some RNG states for 8-8 pipe.
	std::cout << std::hex;
	if (from87EndTo88Pipe(basePath + "pipe88_r2.bin", basePath + "allPotential87Clear.bin", basePath + "recording2.bin") == 2)
		return 1;
	if (from88PipeTo88End(basePath + "end88.bin", basePath + "pipe88_r2.bin",
		basePath + "recording2.bin", basePath + "recording_thirdhalf.bin") == 2)
		return 1;
	std::cout << std::dec;

	return 0;
}

RngChoice choices[1000]; // oversied for safety
void ResetChoices()
{
	for (RngChoice& c : choices)
		c = {};
}
int mainAny()
{
	ResetChoices();

	std::string pathSingleStep = basePath + "compressedSingleStep.bin";
	std::string pathTemp = basePath + "temp.bin";
	createUncompressedFileAll1Steps(basePath + "uncompressedSingleStep.bin");
	if (compressAll1Steps(basePath + "uncompressedSingleStep.bin", pathSingleStep) == 2)
		return 1;

	std::ifstream ifs(pathSingleStep, std::ios::binary);
	ifs.seekg(0, ifs.end);
	int singleSize = (int)ifs.tellg();
	ifs.seekg(0);
	byte* singles = new byte[singleSize];
	ifs.read((char*)singles, singleSize);
	ifs.close();

	// Since this may take quite some time, I'll include a little progress reporting.
	std::cout << "Finding RNG seeds...\n";
	ulong lastProgressReport = 0;

	int index = 0;
	int successCount = 0;
	while (index < singleSize)
	{
		uint startRng = *(uint*)(singles + index);
		index += 4;
		int countRead = *(uint*)(singles + index) + 1;
		index += 4;

		for (int i = 0; i < countRead; i++)
		{
			// stuff
			choices[0].action = RngAction::Unchosen;
			bool success = simulate_any_percent(startRng, &choices[0]);
			if (success)
			{
				std::cout << std::hex << startRng << std::endl;
				std::cout << std::dec;
				for (RngChoice& c : choices)
				{
					if (c.action == RngAction::Unchosen) break;
					std::cout << "(" << c.frame << ": " << c.action;
					if (c.count != 0)
						std::cout << " " << (int)c.count;
					std::cout << "), ";
					if (c.action == RngAction::EndOfLevel)
						std::cout << std::endl;
				}
				std::cout << std::endl;
				ResetChoices();

				successCount++;
				if (successCount >= 10)
				{
					std::cout << "Found 10 seeds, stopping." << std::endl;
					break;
				}
			}

			// Progress report
			if (startRng >= (lastProgressReport+1) * 0x40000)
			{
				lastProgressReport++;
				std::cout << lastProgressReport << "/1024*16\n";
			}
			startRng += 5;
		}
		if (successCount >= 10) break;
	}

	delete[] singles;

	return 0;
}

void buildShiftedMap()
{
	std::string path = basePath + "uncompressed_1.bin";

	std::ifstream ifs(path, std::ios::binary);
	ifs.seekg(0, ifs.end);
	int fileSize = (int)ifs.tellg();
	if (fileSize != UNCOMPRESSED_SIZE) throw;
	ifs.seekg(0);
	byte* bitsRegular = new byte[UNCOMPRESSED_SIZE];
	ifs.read((char*)bitsRegular, UNCOMPRESSED_SIZE);
	ifs.close();

	byte* bits = new byte[UNCOMPRESSED_SIZE];
	memset(bits, 0, UNCOMPRESSED_SIZE);

	byte* bitsShift = new byte[UNCOMPRESSED_SIZE];
	memset(bitsShift, 0, UNCOMPRESSED_SIZE);
	uint largestShift = 0;

	for (uint64_t i = 0; i < (uint64_t)UINT32_MAX + 1; i++)
	{
		uint r = (uint)i;
		bool exist = (bitsRegular[r >> 3] & valueToBits[r & 7]) != 0;
		if (!exist) continue;

		uint v = r >> 2;
		bool isSet = (bits[v >> 3] & valueToBits[v & 7]) != 0;
		if (isSet)
		{
			bitsShift[r >> 3] = bitsShift[r >> 3] | valueToBits[r & 7];
			if (r > largestShift)
				largestShift = r;
		}
		else
			bits[v >> 3] = bits[v >> 3] | valueToBits[v & 7];
	}

	std::cout << std::hex << largestShift << std::endl;
	int sizeBytes = (largestShift >> 3) + 1;
	std::cout << std::dec << sizeBytes << std::endl;

	path = basePath + "shiftset.bin";
	std::ofstream fs(path, std::ios::binary);
	fs.write((const char*)bitsShift, sizeBytes);
	fs.close();
}

//#define TIMEME
int main()
{
#ifdef TIMEME
	const auto start = std::chrono::steady_clock::now();
#endif
	// debug
	//int i = 0;
	//choices[i].count = 4;
	//choices[i].frame = 100; choices[i++].action = RngAction::Do;
	//choices[i].frame = 1315; choices[i++].action = RngAction::EndOfLevel;

	//choices[i].frame = 286; choices[i++].action = RngAction::Skip;
	//choices[i].frame = 333; choices[i++].action = RngAction::Do;
	//choices[i].frame = 380; choices[i++].action = RngAction::Skip;
	//choices[i].frame = 448; choices[i++].action = RngAction::Skip;
	//choices[i].frame = 1197; choices[i++].action = RngAction::Do;
	//choices[i].frame = 1618; choices[i++].action = RngAction::Skip;
	//choices[i].frame = 1618; choices[i++].action = RngAction::EndOfLevel;
	//// 1-T
	//choices[i].frame = 1406; choices[i++].action = RngAction::Do;
	//choices[i].frame = 1451; choices[i++].action = RngAction::EndOfLevel;

	//choices[i].frame = 89; choices[i++].action = RngAction::Skip;
	//choices[i].frame = 691; choices[i++].action = RngAction::EndOfLevel;

	//choices[i].frame = 1174; choices[i++].action = RngAction::Do;
	//choices[i].frame = 1175; choices[i++].action = RngAction::EndOfLevel;
	//// 5-2
	//choices[i].frame = 122; choices[i++].action = RngAction::Do;
	//choices[i].frame = 139; choices[i++].action = RngAction::Do;
	//choices[i].frame = 153; choices[i++].action = RngAction::Do;
	//choices[i].frame = 162; choices[i++].action = RngAction::Do;

	//choices[i].frame = 348; choices[i++].action = RngAction::Do;
	//choices[i].frame = 566; choices[i++].action = RngAction::Do;
	//choices[i].frame = 1476; choices[i++].action = RngAction::Skip;
	//choices[i].frame = 1478; choices[i++].action = RngAction::EndOfLevel;
	//// 5-3
	//choices[i].frame = 856; choices[i++].action = RngAction::Do;
	//choices[i].frame = 1191; choices[i++].action = RngAction::Skip;
	//choices[i].frame = 1191; choices[i++].action = RngAction::EndOfLevel;

	//choices[i].frame = 1700; choices[i++].action = RngAction::EndOfLevel;

	//choices[i].frame = 89; choices[i++].action = RngAction::Do;
	//choices[i].frame = 690; choices[i++].action = RngAction::EndOfLevel;
	//// 8-1
	//choices[i].frame = 90; choices[i++].action = RngAction::Do;
	//choices[i].frame = 298; choices[i++].action = RngAction::Skip;
	//choices[i].frame = 1131; choices[i++].action = RngAction::Do;
	//choices[i].frame = 1132; choices[i++].action = RngAction::EndOfLevel;

	//choices[i].frame = 1657; choices[i++].action = RngAction::Skip;
	//choices[i].frame = 1657; choices[i++].action = RngAction::EndOfLevel;
	//// 8-T
	//choices[i].frame = 1014; choices[i++].action = RngAction::Skip;
	//choices[i].frame = 1435; choices[i++].action = RngAction::Skip;
	//choices[i].frame = 1482; choices[i++].action = RngAction::EndOfLevel;

	//choices[i].frame = 1184; choices[i++].action = RngAction::Skip;
	////choices[i].frame = 1393; choices[i++].action = RngAction::Skip;
	//choices[i].frame = 4063; choices[i++].action = RngAction::Do;
	//choices[i].frame = 4063; choices[i++].action = RngAction::EndOfLevel;
	//// 8-4
	//choices[i].frame = 86; choices[i++].action = RngAction::Do;
	//choices[i].frame = 142; choices[i++].action = RngAction::Do;
	//choices[i].frame = 243; choices[i++].action = RngAction::Do;
	//choices[i].frame = 296; choices[i++].action = RngAction::Skip;
	////choices[i].frame = 371; choices[i++].action = RngAction::Do;
	////choices[i].frame = 439; choices[i++].action = RngAction::Do;
	////choices[i].frame = 563; choices[i++].action = RngAction::Do;
	////choices[i].frame = 583; choices[i++].action = RngAction::Do;
	////choices[i].frame = 635; choices[i++].action = RngAction::Do;
	////choices[i].frame = 720; choices[i++].action = RngAction::Skip;
	//choices[i].frame = 1316; choices[i++].action = RngAction::Do;
	//choices[i].frame = 1316; choices[i++].action = RngAction::EndOfLevel;
	//
	//choices[i].frame = 1078; choices[i++].action = RngAction::Skip;
	////choices[i].frame = 1130; choices[i++].action = RngAction::Skip;
	//choices[i].frame = 1182; choices[i++].action = RngAction::Skip;
	//choices[i].frame = 1929; choices[i++].action = RngAction::EndOfLevel;

	//bool success = simulate_any_percent(0x61c9, &choices[0]);
	//if (!success) return -1;
	//else return 0;

	//DoInteractive();
	int ret = mainAny();

#ifdef TIMEME
	const auto end = std::chrono::steady_clock::now();
	const std::chrono::duration<double, std::milli> elapsed = end - start;
	std::cout << "Time: " << elapsed.count() << " ms" << std::endl;
#endif
	std::string asdf;
	std::cin >> asdf;
	return ret;
}
