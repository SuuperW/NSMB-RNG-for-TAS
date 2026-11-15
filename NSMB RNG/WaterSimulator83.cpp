#include "WaterSimulator83.hpp"

#include "RNGMethods.h"
#include "loads.hpp"

// All frame counts are based on 0 being the start of the water section. That's actor frame 108 in-game.
constexpr int END_FRAME = 3945 - 108;
constexpr int BG_END_FRAMES = 32;

constexpr int FIRST_PART_FRAMES = 1120 - 108;

RngChoice* standardChoiceReport(RngChoice* choice)
{
	choice->frame = 0;
	choice->action = RngAction::Skip;
	return choice + 1;
}
bool standardCheckChoice(RngChoice* choice)
{
	return choice->frame == 0 && choice->action == RngAction::Skip && choice[1].frame > END_FRAME;
}
const Recorded83 standard83 = {
	{ 1039, 1, 1040, 1, 1041, 1, 1079, 91, 1135, 1, 1136, 1, 1137, 1, 1186, 2, 1194, 1, 1202, 2, 1218, 3, 1219, 13, 1227, 13, 1234, 2, 1235, 13, 1244, 13, 1250, 2, 1253, 13, 1263, 13, 1266, 2, 1272, 13, 1282, 2, 1283, 13, 1298, 2, 1314, 2, 1315, 1, 1316, 1, 1317, 1, 1330, 2, 1331, 2, 1346, 2,
	  1347, 2, 1362, 2, 1363, 2, 1370, 13, 1378, 2, 1379, 15, 1390, 1, 1391, 1, 1392, 1, 1394, 2, 1395, 2, 1406, 2, 1410, 2, 1411, 2, 1418, 1, 1422, 2, 1426, 2, 1427, 2, 1438, 2, 1442, 2, 1443, 2, 1454, 2, 1458, 2, 1459, 28, 1467, 26, 1470, 2, 1474, 28, 1475, 2, 1486, 2, 1491, 2, 1502, 2,
	  1507, 2, 1518, 2, 1523, 2, 1527, 3, 1528, 1, 1529, 1, 1534, 2, 1539, 2, 1543, 2, 1550, 2, 1555, 2, 1559, 2, 1566, 2, 1571, 2, 1575, 2, 1582, 2, 1587, 2, 1591, 2, 1598, 2, 1607, 2, 1614, 2, 1623, 2, 1624, 13, 1630, 2, 1631, 13, 1633, 1, 1634, 1, 1635, 1, 1639, 2, 1640, 13, 1646, 2,
	  1647, 13, 1655, 15, 1662, 2, 1663, 13, 1671, 2, 1680, 2, 1687, 2, 1690, 1, 1696, 2, 1703, 2, 1712, 2, 1719, 2, 1728, 2, 1735, 2, 1744, 2, 1751, 2, 1752, 13, 1760, 2, 1762, 13, 1767, 2, 1774, 13, 1776, 2, 1783, 2, 1784, 13, 1791, 13, 1792, 2, 1808, 2, 1824, 2, 1840, 2, 1856, 2, 1872, 2,
	  1888, 3, 1904, 2, 1920, 2, 1936, 2, 1952, 2, 2097, 1, 2098, 1, 2099, 1, 2179, 2, 2195, 2, 2211, 2, 2227, 2, 2243, 2, 2246, 13, 2248, 1, 2249, 1, 2250, 1, 2259, 2, 2266, 13, 2275, 2, 2285, 13, 2291, 2, 2300, 13, 2307, 2, 2317, 13, 2323, 2, 2339, 2, 2355, 2, 2371, 2, 2387, 2, 2403, 2,
	  2408, 1, 2409, 1, 2410, 1, 2419, 2, 2435, 2, 2443, 2, 2451, 2, 2459, 2, 2465, 1, 2475, 2, 2491, 2, 2507, 2, 2517, 13, 2523, 2, 2527, 13, 2536, 13, 2539, 2, 2546, 13, 2554, 13, 2555, 2, 2563, 13, 2571, 2, 2572, 13, 2587, 2, 2603, 2, 2619, 2, 2635, 2, 2651, 2, 2667, 2, 2683, 2, 2699, 2,
	  2713, 13, 2715, 2, 2718, 1, 2719, 1, 2720, 1, 2725, 13, 2736, 13, 2745, 13, 2755, 13, 2764, 26, 2773, 26, 2782, 13, 2819, 2, 2835, 2, 2851, 2, 2867, 2, 2883, 2, 2899, 2, 2915, 2, 2931, 2, 2940, 13, 2942, 1, 2943, 1, 2944, 1, 2947, 2, 2948, 13, 2957, 13, 2963, 2, 2965, 13, 2973, 13,
	  2979, 2, 2981, 13, 2995, 2, 3011, 2, 3027, 2, 3043, 2, 3057, 1, 3058, 1, 3059, 3, 3075, 2, 3084, 13, 3091, 2, 3095, 1, 3152, 1, 3171, 1, 3172, 1, 3173, 1, 3186, 13, 3195, 13, 3207, 13, 3218, 13, 3227, 13, 3254, 2, 3270, 2, 3286, 2, 3302, 2, 3318, 2, 3334, 2, 3350, 2, 3366, 2, 3367, 2,
	  3382, 2, 3383, 2, 3398, 2, 3399, 2, 3414, 2, 3415, 2, 3430, 2, 3431, 2, 3436, 1, 3437, 1, 3438, 1, 3446, 2, 3447, 2, 3462, 2, 3463, 2, 3478, 2, 3479, 2, 3494, 2, 3495, 2, 3510, 2, 3511, 2, 3527, 2, 3528, 2, 3543, 2, 3544, 2, 3559, 2, 3560, 2, 3566, 13, 3575, 15, 3576, 2, 3585, 13,
	  3591, 2, 3592, 2, 3595, 13, 3605, 13, 3607, 2, 3608, 2, 3614, 13, 3623, 15, 3624, 2, 3640, 2, 3656, 2, 3672, 2, 3681, 1, 3688, 2, 3704, 2, 3718, 26, 3720, 2, 3727, 26, 3736, 2, 3752, 2, 3768, 2, 3784, 2, 3800, 2, 9999, 0 },
	standardChoiceReport,
	standardCheckChoice,
};

WaterSimulator83::WaterSimulator83(const Recorded83& recordedData, const BackgroundStateWithRng& bgAfterFirstPart) :
	record{recordedData},
	rng{bgAfterFirstPart.rng},
	frame{bgAfterFirstPart.getFrames()},
	inventoryTimer{bgAfterFirstPart.timeToNextRNG()}
{ }

uint WaterSimulator83::run()
{
	int nextEventFrame;
	while (nextEventFrame = record.rngEvents[rngEventsIndex], nextEventFrame != 9999)
	{
		while (nextEventFrame >= frame + inventoryTimer)
		{
			frame += inventoryTimer;
			rng = nsmbStep(rng);
			inventoryTimer = postStandardRNG(rng, 41) + 90 + 9 + 1;
		}
		inventoryTimer -= nextEventFrame - frame;
		frame = nextEventFrame;

		rng = nsmbStep(rng, record.rngEvents[rngEventsIndex + 1]);
		rngEventsIndex += 2;
	}

	// inventory timer after last bubble
	while (END_FRAME + BG_END_FRAMES >= frame + inventoryTimer)
	{
		frame += inventoryTimer;
		rng = nsmbStep(rng);
		inventoryTimer = postStandardRNG(rng, 41) + 90 + 9;
	}

	return rng;
}

BackgroundStateWithRng get83BgFirstPart(uint rng)
{
	BackgroundStateWithRng bg;
	bg.bg.inventoryOccupied = true;
	bg.rng = rng;
	bg.startLevel(AreaEntryMethod::PipeSide);

	bg.rng = nsmbStep(bg.rng, TILES_83_SUB);

	bg.rng = nsmbStep(bg.rng, 2); // two obstacle bubbles
	bg.advanceUntil(FIRST_PART_FRAMES); // a little before the first coin bubbles spawn

	return bg;
}
