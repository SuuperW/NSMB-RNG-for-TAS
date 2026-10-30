#include "ToadsState.h"

class Toad
{
public:
	uint phase = 0;
	uint id;
	uint phaseLength = 0;
	uint phaseTimer = 0;
	uint animationTimer = 0;
	uint animationId = 1;

	Toad()
	{
		id = 0;
	}
};

int rng_calls_before_toads = 980;
//int phase_times[] = {1, 192, 206, 361, 80, 203, 60};
uint phase_times[] = { 1, 193, 399, 760, 840, 1043, 1103 };

uint toad_animation_lengths[] = {30, 60, 25, 25};
uint toad_time_phase_1[] = {39, 38, 37, 39, 41};

inline uint toadPhaseTimeRNG(uint postRng)
{
	return (postRng >> 0x10) & 0xff;
}
inline uint toadBinaryRNG(uint postRng)
{
	return (postRng >> 0x10) & 1;
}

class ToadsState
{
private:
	uint cutsceneTimer;
	Toad toads[5];

public:
	uint rng;
	uint cutscenePhase;

	ToadsState(uint rng = 0)
	{
		this->rng = rng;
		cutscenePhase = 4; // Just before the toads appear
		cutsceneTimer = 0;
		for (int i = 0; i < 5; i++)
			toads[i].id = i;
	}

	void frameAdvance()
	{
		cutsceneTimer += 1;
		if (cutsceneTimer == phase_times[cutscenePhase - 4])
		{
			cutscenePhase += 1;
		}

		for (int i = 0; i < 5; i++)
		{
			Toad& toad = toads[i];
			switch (toad.phase)
			{
			case 1:
				// falling out of the castle
				toad.animationTimer++;
				if (toad.animationTimer > toad_time_phase_1[toad.id])
				{
					toad.animationTimer = 0;
					toad.phase = 2;
					rng = nsmbStep(rng);
					toad.phaseLength = toadPhaseTimeRNG(rng);
					toad.phaseTimer = 0;
					toad.animationId = 0;
				}
				break;
			case 0:
				toad.phaseTimer++;
				if (toad.phaseTimer > 8 + toad.id * 15)
					toad.phase = 1;
				break;
			case 2:
				// paniced running
				toad.animationTimer++;
				if (toad.animationTimer > toad_animation_lengths[toad.animationId])
				{
					toad.animationTimer = 0;
					if (toad.animationId < 2)
					{
						rng = nsmbStep(rng);
						toad.animationId = 2 + (1 - toadBinaryRNG(rng));
						// circleScale (which we don't track because its value is irrelevant)
						rng = nsmbStep(rng);
					}
					else
					{
						rng = nsmbStep(rng);
						toad.animationId = 1 - toadBinaryRNG(rng);
					}
				}
				if (cutscenePhase > 8)
				{
					if (toad.phaseTimer > toad.phaseLength && toad.animationTimer == 0)
					{
						toad.phase = 3;
						rng = nsmbStep(rng);
						//toad.phaseLength = toadPhaseTimeRNG(rng) + 0x3C;
						//toad.phaseTimer = 0;
						//toad.animationId = 4;
					}
					toad.phaseTimer++;
				}
				break;
			case 3: // There's no RNG here, so we don't care about this.
				break;
			default: // there are no other possible values
				throw;
			}
		}
	}
};

uint predictOpeningCutsceneRNG(uint startRNG)
{
	// We start at 1 because we'll be passing in values after a single RNG step.
	// But the cutscene actually starts before any RNG calls.
	for (int i = 1; i < rng_calls_before_toads; i++)
		startRNG = nsmbStep(startRNG);

	ToadsState state = ToadsState(startRNG);
	while (state.cutscenePhase < 11)
		state.frameAdvance();

	return state.rng;
}
