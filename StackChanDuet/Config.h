#pragma once
// First upload: leave both at 0. The two-robot greeting only needs radio.
#define DUET_ENABLE_MOTION 0
#define DUET_ENABLE_RADIO 0

// Change this number to 2 when preparing the second robot.
constexpr unsigned ROBOT_ID = 1;

// Use identical values on both robots. The tag is a public filter.
constexpr unsigned PAIR_TAG = 0xD721A490u;
constexpr int RADIO_CHANNEL = 6;

static_assert(DUET_ENABLE_MOTION == 0 || DUET_ENABLE_MOTION == 1, "Motion must be 0 or 1");
static_assert(DUET_ENABLE_RADIO == 0 || DUET_ENABLE_RADIO == 1, "Radio must be 0 or 1");
static_assert(ROBOT_ID == 1 || ROBOT_ID == 2, "Choose robot 1 or 2");
static_assert(RADIO_CHANNEL >= 1 && RADIO_CHANNEL <= 14, "Choose a supported 2.4 GHz channel");
