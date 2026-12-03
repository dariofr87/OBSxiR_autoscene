#pragma once

#include <cstddef>
#include <string>

// The upcoming race of the current iRacing event, from the session info.
struct NextRace {
	int series_id = 0;     // WeekendInfo SeriesID; 0 for hosted sessions
	double seconds = -1.0; // until the race session starts; < 0 if none or unknown
};

// WeekendInfo SeriesID, or 0 if missing.
int find_series_id(const char *yaml, size_t len);

// Seconds until the next Race session after session_num starts: the time left in
// the current session plus the length of every session in between.
// Returns < 0 if the current session is a race, no race follows, or a length is unlimited.
double seconds_to_race(const char *yaml, size_t len, int session_num, double time_remain);

// 754 -> "12:34", 3725 -> "1:02:05". Rounds up.
std::string format_countdown(double seconds);

// "<series name> - starts in 12:34", or "" if there is no upcoming race.
std::string next_race_text(const NextRace &race, const std::string &series_name);
