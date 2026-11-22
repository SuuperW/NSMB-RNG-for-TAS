#pragma once

#include "types.h"

class LavaBubble
{
public:
	LavaBubble(int initialY, int leapHeight);

	uint frameAdvance(uint rng);

private:
	int y;
	int leapHeight;

	int ySpeed = 0;
	int leapTimer = 0;
	int tailTimer = 4;
};
