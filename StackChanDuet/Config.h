#pragma once
// Start with both features OFF. Read README before changing them.
#define DUET_ENABLE_MOTION 0
#define DUET_ENABLE_RADIO 0
// Use different IDs (1 and 2) for the two robots.
constexpr unsigned ROBOT_ID = 1;
// Change to the same four random bytes on both robots. Not a security key.
constexpr unsigned PAIR_TAG = 0xD721A490u;
constexpr int RADIO_CHANNEL = 6;
static_assert(ROBOT_ID == 1 || ROBOT_ID == 2, "Choose robot 1 or 2");
