//#define INCLUDE_TESTS
#ifdef INCLUDE_TESTS

#include "BackgroundState.h"
#include "SimpleBackgroundState.h"
#include "RNGMethods.h"

const int RNG_LOAD_1_1 = 744;
const int RNG_LOAD_1_2 = 2549;

void assert(bool condition, const char* error = "assert failed")
{
	if (!condition)
		throw error;
}

bool TestAgainstKnownValues()
{
	BackgroundState state;
	// 1: 1-1
	state.rng = 0x80A7C43E;
	state.inventoryOccupied = true;
	state.hasBackgroundRNG = false;
	state.startLevel();
	for (int i = 0; i < RNG_LOAD_1_1; i++)
		state.rng = nsmbStep(state.rng);
	state.advanceMultiple(-state.getFrames());
	state.advanceMultiple(4);
	assert(state.rng == 0xCFBA59B5, "Test 1-A");
	state.advanceState();
	assert(state.rng == 0xCB653B91, "Test 1-B");

	// 2: 1-1
	state.rng = 1;
	state.inventoryOccupied = true;
	state.hasBackgroundRNG = false;
	state.startLevel();
	for (int i = 0; i < RNG_LOAD_1_1; i++)
		state.rng = nsmbStep(state.rng);
	state.advanceMultiple(-state.getFrames());
	state.advanceMultiple(106);
	assert(state.rng == 0xC88E1D4D, "Test 2-A");
	state.advanceState();
	assert(state.rng == 0xE7EC041B, "Test 2-B");

	// 3: 1-2
	state.rng = 1234;
	state.inventoryOccupied = true;
	state.hasBackgroundRNG = true;
	state.startLevel();
	for (int i = 0; i < RNG_LOAD_1_2; i++)
		state.rng = nsmbStep(state.rng);
	state.advanceMultiple(-state.getFrames());
	state.advanceMultiple(426);
	assert(state.rng == 0x713EA229, "Test 3-A");
	state.advanceMultiple(4);
	assert(state.rng == 0x713EA229, "Test 3-B");
	state.advanceMultiple(1);
	assert(state.rng == 0xC745C1B6, "Test 3-C");
	state.advanceMultiple(12);
	assert(state.rng == 0xC745C1B6, "Test 3-D");
	state.advanceMultiple(1);
	assert(state.rng == 0x110212DD, "Test 3-E");

	return true;
}

bool SubTestAgainstSingleAdvances(BackgroundState s, BackgroundState m)
{
	uint startRNG = 0;
	for (int i = 0; i < 5000; i++)
	{
		s.rng = startRNG;
		m.rng = startRNG;
		startRNG = nsmbStep(startRNG);
		s.startLevel();
		m.startLevel();

		int frames = 0;
		for (int j = 0; j < 2000; j++)
		{
			s.advanceState();
			frames++;
			if (s.rng != m.rng)
			{
				uint r = m.rng;
				m.advanceMultiple(frames - 1);
				assert(m.rng == r, "advanceMultiple incorrectly changed RNG");
				m.advanceMultiple(1);
				assert(m.rng == s.rng, "advanceMultiple incorrectly did not change RNG");
				frames = 0;
			}
		}
	}

	return true;
}
bool TestAgainstSingleAdvances()
{
	BackgroundState stateSingle;
	BackgroundState stateMultiple;
	
	stateSingle.inventoryOccupied = true;
	stateSingle.hasBackgroundRNG = true;
	stateMultiple.inventoryOccupied = true;
	stateMultiple.hasBackgroundRNG = true;
	SubTestAgainstSingleAdvances(stateSingle, stateMultiple);

	stateSingle.inventoryOccupied = false;
	stateSingle.hasBackgroundRNG = true;
	stateMultiple.inventoryOccupied = false;
	stateMultiple.hasBackgroundRNG = true;
	SubTestAgainstSingleAdvances(stateSingle, stateMultiple);

	stateSingle.inventoryOccupied = true;
	stateSingle.hasBackgroundRNG = false;
	stateMultiple.inventoryOccupied = true;
	stateMultiple.hasBackgroundRNG = false;
	SubTestAgainstSingleAdvances(stateSingle, stateMultiple);

	return true;
}

bool TestSimpleAgainstNormal()
{
	SimpleBackgroundState s;
	BackgroundState n;
	s.hasBackgroundRNG = n.hasBackgroundRNG = true;
	s.inventoryOccupied = n.inventoryOccupied = true;

	uint startRNG = 0;
	for (int i = 0; i < 5000; i++)
	{
		s.rng = startRNG;
		n.rng = startRNG;
		startRNG = nsmbStep(startRNG);
		s.startLevel();
		n.startLevel();

		for (int j = 0; j < 2000; j++)
		{
			s.advanceState();
			n.advanceState();
			assert(s.rng == n.rng, "simple version failed");
		}
	}

	return true;
}
bool SubTestSimpleAgainstSingleAdvances(SimpleBackgroundState s, SimpleBackgroundState m)
{
	uint startRNG = 0;
	for (int i = 0; i < 5000; i++)
	{
		s.rng = startRNG;
		m.rng = startRNG;
		startRNG = nsmbStep(startRNG);
		s.startLevel();
		m.startLevel();

		int frames = 0;
		for (int j = 0; j < 2000; j++)
		{
			s.advanceState();
			frames++;
			if (s.rng != m.rng)
			{
				uint r = m.rng;
				m.advanceMultiple(frames - 1);
				assert(m.rng == r, "advanceMultiple incorrectly changed RNG");
				m.advanceMultiple(1);
				assert(m.rng == s.rng, "advanceMultiple incorrectly did not change RNG");
				frames = 0;
			}
		}
	}

	return true;
}
bool TestSimpleAgainstSingleAdvances()
{
	SimpleBackgroundState stateSingle;
	SimpleBackgroundState stateMultiple;

	stateSingle.inventoryOccupied = true;
	stateSingle.hasBackgroundRNG = true;
	stateMultiple.inventoryOccupied = true;
	stateMultiple.hasBackgroundRNG = true;
	SubTestSimpleAgainstSingleAdvances(stateSingle, stateMultiple);

	stateSingle.inventoryOccupied = false;
	stateSingle.hasBackgroundRNG = true;
	stateMultiple.inventoryOccupied = false;
	stateMultiple.hasBackgroundRNG = true;
	SubTestSimpleAgainstSingleAdvances(stateSingle, stateMultiple);

	stateSingle.inventoryOccupied = true;
	stateSingle.hasBackgroundRNG = false;
	stateMultiple.inventoryOccupied = true;
	stateMultiple.hasBackgroundRNG = false;
	SubTestSimpleAgainstSingleAdvances(stateSingle, stateMultiple);

	return true;
}

bool TestBackgroundState()
{
	if (!TestAgainstKnownValues()) return false;
	//if (!TestAgainstSingleAdvances()) return false;
	if (!TestSimpleAgainstNormal()) return false;
	if (!TestSimpleAgainstSingleAdvances()) return false;

	return true;
}

#endif