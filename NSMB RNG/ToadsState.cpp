#include "ToadsState.h"

class Toad
{
public:
	int phase = 0;
	int id;
	int phaseLength = 0;
	int phaseTimer = 0;
	int animationTimer = 0;
	int animationId = 1;

	Toad()
	{
		id = 0;
	}
};

int rng_calls_before_toads = 980;
int* phase_times = new int[] {1, 192, 206, 361, 80, 203, 60};

int* toad_animation_lengths = new int[] {31, 61, 26, 26};
int* toad_time_phase_1 = new int[] {39, 38, 37, 39, 41};

int toadPhaseTimeRNG(uint rng)
{
	rng = nsmbStep(rng);
	rng = rng >> 0x10;
	return rng & 0xff;
}
int toadBinaryRNG(uint rng)
{
	rng = nsmbStep(rng);
	rng = rng >> 0x10;
	return rng & 1;
}

class ToadsState
{
private:
	int cutsceneTimer;
	Toad toads[5];

public:
	uint rng;
	int cutscenePhase;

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
			cutsceneTimer = 0;
		}
		for (int i = 0; i < 5; i++)
		{
			Toad& toad = toads[i];
			if (toad.phase == 0)
			{
				toad.phaseTimer++;
				if (toad.phaseTimer > 8 + toad.id * 15)
					toad.phase = 1;
			}
			else if (toad.phase == 1)
			{
				toad.animationTimer++;
				if (toad.animationTimer > toad_time_phase_1[toad.id])
				{
					toad.animationTimer = 1;
					toad.phase = 2;
					toad.phaseLength = toadPhaseTimeRNG(rng);
					rng = nsmbStep(rng);
					toad.phaseTimer = 0;
					toad.animationId = 0;
				}
			}
			else if (toad.phase == 2)
			{
				toad.animationTimer++;
				if (toad.animationTimer > toad_animation_lengths[toad.animationId])
				{
					toad.animationTimer = 1;
					if (toad.animationId < 2)
					{
						toad.animationId = 2 + (1 - toadBinaryRNG(rng));
						rng = nsmbStep(rng);
						// circleScale (which we don't track because its value is irrelevant)
						rng = nsmbStep(rng);
					}
					else
					{
						toad.animationId = 1 - toadBinaryRNG(rng);
						rng = nsmbStep(rng);
					}
				}
				if (cutscenePhase > 8)
				{
					if (toad.animationTimer == 1 && toad.phaseTimer > toad.phaseLength)
					{
						toad.phase = 3;
						toad.phaseLength = toadPhaseTimeRNG(rng) + 0x3C;
						rng = nsmbStep(rng);
						toad.phaseTimer = 0;
						toad.animationId = 4;
					}
					toad.phaseTimer++;
				}
			}
			else if (toad.phase == 3)
			{ } // There's no RNG here, so we don't care about this.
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
