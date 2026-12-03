#pragma once

#include "next-race.hpp"
#include "rules.hpp"

#include <cstdint>

// Reads iRacing's telemetry shared memory and returns the active Condition bits.
class IRacing {
public:
	~IRacing();

	// Telemetry conditions; 0 when the sim is not running.
	// race gets the upcoming race of the current event (reset when there is none).
	uint32_t poll(NextRace &race);

	// Parses a telemetry memory block (the shared memory map's contents).
	// Returns false if the sim is not connected.
	static bool read_state(const char *base, uint32_t &state, int &tick, NextRace *race = nullptr);

private:
	void close();

	void *map_ = nullptr;
	const char *view_ = nullptr;
	int last_tick_ = -1;
	uint64_t last_tick_ms_ = 0;
};

// Sim: foreground window is iRacingSim*.exe. UI: any other iRacing*.exe
// (iRacingUI.exe). None: anything else.
Focus iracing_focus();
