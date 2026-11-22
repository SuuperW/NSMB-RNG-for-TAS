#include "LavaBubble.hpp"
#include "RNGMethods.h"

LavaBubble::LavaBubble(int initialY, int leapHeight) :
	y{initialY},
	leapHeight{leapHeight}
{ }

uint LavaBubble::frameAdvance(uint rng)
{
	if (leapTimer > 0)
	{
		leapTimer--;
		if (leapTimer == 0)
		{
			ySpeed -= 0x200;
			y += ySpeed;
			tailTimer--;
		}
	}
	else
	{
		ySpeed -= 0x200;
		if (ySpeed < -0x4000) ySpeed = -0x4000;
		y += ySpeed;
		if (y <= 0)
		{
			ySpeed = leapHeight;
			rng = nsmbStep(rng);
			leapTimer = ((rng >> 0x10) & 0x3f) + 64;
			if (tailTimer == 0) rng = nsmbStep(rng);
			tailTimer = 8;
		}
		else
		{
			tailTimer--;
			if (tailTimer < 0)
			{
				tailTimer = 4;
				rng = nsmbStep(rng);
			}
		}
	}

	return rng;
}
