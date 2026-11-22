#pragma once

#include "types.h"
#include "BackgroundState.h"
#include "Simulator.hpp"

#include <vector>

// A more general simulation of 8-3 would take way more compute time.
// Since there are no RNG checks at the end of 8-3 and 8-4 has a lot of optional double jumps, it should be fine to have just a few 8-3 options.

struct Recorded83
{
	std::vector<int> rngEvents;
	RngChoice* (*choiceReport)(RngChoice* choice);
	bool (*checkChoice)(RngChoice* choice);
};

extern const Recorded83 standard83;
extern const Recorded83 moreBubbles4_83;

class WaterSimulator83
{
public:
	WaterSimulator83(const Recorded83& record, const BackgroundStateWithRng& bgAfterFirstPart);

	uint run();

private:
	const Recorded83& record;

	uint rng;
	int frame;

	int rngEventsIndex = 0;
	int inventoryTimer;
};

BackgroundStateWithRng get83BgFirstPart(uint rng);
