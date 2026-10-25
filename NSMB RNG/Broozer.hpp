#pragma once

#include "types.h"

constexpr int BROOZER_HOME_RANGE = 48 * 4096;

enum class BroozerState
{
	Walking,
	Attacking,
	Jumping,
	Searching,
	Turning,
	AfterWallBreak,
};

class Broozer
{
public:
	Broozer(int home, bool facingLeft);

	int homeX; // this gets set to current location when an attack stops
	int direction; // 0 = left, 1 = right
	
	int blockRight;
	int blockLeft;

	int speedMultiplier; // fx32, for stairs (3,662)

	uint frameAdvance(uint rng);

	void beginAttack(int jumpTimeOffset = 0);

	uint endAttack(uint rng);

	// Must be called at spawn time (if they are spawned at start, at level load time)
	uint startWalking(uint rng);

	uint breakWall(uint rng);
private:
	// Walking is always 0.5 pixels/frame
	// Attack has acceleration 128 subpixels/frame/frame, up to 1.5 ppf
	int speed;
	int x;

	// takes 16 frames to turn around: 8f to go from side to camera-facing, 8f to go back
	// thankfully the walk animation doesn't turn

	// Searching: 9f turning, 8f searchActionTimer, 32f searchRangeTimer, 16f searchActionTimer, 32f srt, 16f sat, 9f turning
	// 122f total
	// 9f instead of 8f might be a off-by-one? One frame of nothing after reaching target angle?

	// attack starts with a jump animation, 21f
	int multipurposeTimer;

	int walkingTimer;

	BroozerState state;

	void setHome(int home);
};
