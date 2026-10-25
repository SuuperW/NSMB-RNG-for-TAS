#include "Broozer.hpp"

#include "RNGMethods.h"

Broozer::Broozer(int home, bool facingLeft) :
	blockLeft(0),
	blockRight(100 * 16 * 4096),
	speedMultiplier(4096),
	speed(0),
	x(home),
	multipurposeTimer(0),
	walkingTimer(0),
	state(BroozerState::Walking)
{
	setHome(home);
	if (facingLeft)
	{
		direction = 0;
		speed = -0x800;
	}
	else
	{
		direction = 1;
		speed = 0x800;
	}
}

uint Broozer::frameAdvance(uint rng)
{
	switch (state)
	{
	case BroozerState::Walking:
		x += (speed * speedMultiplier + 0x800) >> 12;
		// broozer can START inside a block
		if (x <= homeX - BROOZER_HOME_RANGE || x >= homeX + BROOZER_HOME_RANGE || (x <= blockLeft && direction == 0) || (x >= blockRight && direction == 1))
		{
			state = BroozerState::Turning;
			multipurposeTimer = 15;
			direction = 1 - direction;
			speed = direction == 1 ? 0x800 : -0x800;
		}
		else
		{
			if (walkingTimer == 0)
			{
				state = BroozerState::Searching;
				multipurposeTimer = 121;
				rng = nsmbStep(rng); // result is unused
			}
			else
				walkingTimer--;
		}
		break;
	case BroozerState::Turning:
		if (multipurposeTimer == 0)
		{
			rng = startWalking(rng);
		}
		else
			multipurposeTimer--;
		break;
	case BroozerState::Searching:
		if (multipurposeTimer == 0)
		{
			rng = startWalking(rng);
		}
		else
			multipurposeTimer--;
		break;
	case BroozerState::Jumping:
		if (multipurposeTimer == 0)
		{
			state = BroozerState::Attacking;
			speed = 0;
		}
		else
			multipurposeTimer--;
		break;
	case BroozerState::Attacking:
		if (direction == 1)
		{
			if (speed < 0x1800) speed += 128;
		}
		else
		{
			if (speed > -0x1800) speed -= 128;
		}
		x += (speed * speedMultiplier + 0x800) >> 12;
		break;
	case BroozerState::AfterWallBreak:
		if (multipurposeTimer == 0)
		{
			state = BroozerState::Attacking;
			speed = 0;
		}
		else
			multipurposeTimer--;
		break;
	}
	return rng;
}

uint Broozer::startWalking(uint rng)
{
	state = BroozerState::Walking;
	rng = nsmbStep(rng);
	walkingTimer = (rng & 0x3f) + 96;
	speed = direction == 1 ? 0x800 : -0x800;
	return rng;
}

void Broozer::beginAttack(int jumpTimeOffset)
{
	multipurposeTimer = 20 + jumpTimeOffset;
	state = BroozerState::Jumping;
}

uint Broozer::endAttack(uint rng)
{
	// this should be called after the move for this frame
	setHome(x);
	return startWalking(rng);
}

uint Broozer::breakWall(uint rng)
{
	rng = nsmbStep(rng, 13 * 2);
	speed = 0;
	state = BroozerState::AfterWallBreak;
	multipurposeTimer = 6;
	return rng;
}

void Broozer::setHome(int home)
{
	homeX = home;
}
