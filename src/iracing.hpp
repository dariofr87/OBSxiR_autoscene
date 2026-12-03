#pragma once

#include <cstdint>

// Reads iRacing's telemetry shared memory and returns the active Condition bits.
class IRacing {
public:
	~IRacing();

	// Returns COND_IN_UI when the sim is not running.
	uint32_t poll();

	// Parses a telemetry memory block (the shared memory map's contents).
	// Returns false if the sim is not connected.
	static bool read_state(const char *base, uint32_t &state, int &tick);

private:
	void close();

	void *map_ = nullptr;
	const char *view_ = nullptr;
	int last_tick_ = -1;
	uint64_t last_tick_ms_ = 0;
};

// True when the foreground window belongs to an iRacing process
// (iRacingSim64DX11.exe, iRacingUI.exe, ...).
bool iracing_window_focused();
