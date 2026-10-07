#include <vector>
#include <future>

#include "Route.h"
#include "RNGMethods.h"
#include "ToadsState.h"
#include "types.h"

byte valueToBits[] = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80};

void StateList::Do(void (*funcPtr)(uint, std::vector<uint>&))
{
	uint nextProgressReport = 0x1000000;
	std::cout << std::hex;

	std::vector<uint> resultList;
	resultList.reserve(0x1000);
	for (uint i = 0; i < list.size(); i++)
	{
		funcPtr(list[i], resultList);

		// Progress report
		if (i > nextProgressReport)
		{
			std::cout << (nextProgressReport >> 24) << "\n";
			nextProgressReport += 0x1000000;
		}
	}

	std::swap(list, resultList);
}

void StateList::DoThreaded(void (*funcPtr)(uint, std::vector<uint>&)) {
	const size_t threadCount = 12;
	const size_t totalSize = list.size();
	const size_t blockSize = (totalSize + threadCount - 1) / threadCount; // handles non-divisible sizes

	std::vector<std::thread> threads;
	std::vector<std::vector<uint>> partialResults(threadCount);

	int nextProgressReport = 0x100000;
	std::cout << std::hex;

	for (size_t t = 0; t < threadCount; ++t) {
		threads.emplace_back([&, t]() {
			size_t start = t * blockSize;
			size_t end = std::min(start + blockSize, totalSize);

			std::vector<uint> localVec;
			localVec.reserve(0x100);

			for (size_t i = start; i < end; ++i) {
				funcPtr(list[i], localVec);

				// Progress report
				if (t == 0 && i > nextProgressReport)
				{
					std::cout << ((float)(i - start) / (end - start)) << "\n";
					nextProgressReport += 0x100000;
				}
			}

			partialResults[t] = std::move(localVec);
		});
	}

	// Join threads, get total count
	size_t total = 0;
	for (int i = 0; i < threadCount; i++) {
		std::thread& thread = threads[i];
		thread.join();
		total += partialResults[i].size();
	}

	// Merge all partial results
	std::vector<uint> resultList;
	resultList.reserve(total);
	for (const auto& vec : partialResults) {
		resultList.insert(resultList.end(), vec.begin(), vec.end());
	}

	std::swap(list, resultList);

	std::sort(list.begin(), list.end());
	// Remove duplicates
	size_t end = list.size();
	uint last = 0;
	size_t newEnd = 0;
	for (size_t i = 0; i < end; i++)
	{
		if (list[i] != last)
		{
			list[newEnd] = list[i];
			newEnd++;
			last = list[i];
		}
	}
	list.erase(std::next(list.begin(), newEnd), list.end());
}



void Intro(uint v, std::vector<uint>& l)
{
	l.push_back(predictOpeningCutsceneRNG(v));
}

void Level_11_abc(uint v, std::vector<uint>& l)
{
	uint required = v;
	// Load the level then die twice, each time the flying block must move left
	const int deathCount = (STEP_LOAD_11 + 2) * 2;
	for (int i = 0; i < deathCount; i++)
		required = nsmbStep(required);
	// Load the level again, this time with flying block
	for (int i = 0; i < STEP_LOAD_11 + 1; i++)
		required = nsmbStep(required);
	// We need the shell here.
	int powerup = postRedBlockPowerup(required, true, false);
	if (powerup != ENEMY_POWERUP_SHELL)
	{
		return;
	}
	// There is one required brick hit.
	for (int i = 0; i < STEPS_BRICK; i++)
		required = nsmbStep(required);
	// We will need the flying block to move to 1-4
	int endValue = nsmbStep(required);
	if (postStandardRNG(endValue, 3) == 1)
	{
		l.push_back(endValue);
	}
	// Options: 1 brick hit.
	for (int i = 0; i < STEPS_BRICK; i++)
		required = nsmbStep(required);
	endValue = nsmbStep(required);
	if (postStandardRNG(endValue, 3) == 1)
	{
		l.push_back(endValue);
	}
}
