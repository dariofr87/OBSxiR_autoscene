#pragma once

#include <cstdint>
#include <string>
#include <vector>

// iRacing states. A rule fires when ALL of its states are active at once.
enum Condition : uint32_t {
	COND_IN_CAR = 1u << 0,
	COND_IN_GARAGE = 1u << 1,
	COND_IN_REPLAY = 1u << 2,
	COND_PRACTICE = 1u << 3,
	COND_QUALIFYING = 1u << 4,
	COND_RACE = 1u << 5,
	COND_IN_UI = 1u << 6,
	COND_IN_IRACING = 1u << 7, // any iRacing window (sim or UI) focused
};

constexpr int CONDITION_COUNT = 8;
extern const char *const CONDITION_NAMES[CONDITION_COUNT];

// Which iRacing window is in the foreground.
enum class Focus { None, Sim, UI };

// Active conditions for the focused window. The sim window gets the telemetry
// state. The iRacing UI window gets "In UI" plus the session type, since the
// car/garage/replay view is not on screen then. Both also get "In iRacing".
// No iRacing window: nothing.
uint32_t focused_state(uint32_t telemetry, Focus focus);

struct Rule {
	uint32_t mask = 0;
	std::string scene;
};

// Session type string from iRacing session info -> condition bit (0 if unknown).
uint32_t session_type_condition(const std::string &session_type);

// Finds "SessionType" for the given SessionNum in the session info YAML.
std::string find_session_type(const char *yaml, size_t len, int session_num);

// Returns the matching rule with the most conditions (first one wins on a tie),
// or nullptr if none matches. "In iRacing" does not count, as every other
// condition already implies it; a rule with only "In iRacing" is the fallback.
const Rule *best_rule(const std::vector<Rule> &rules, uint32_t state);

std::string state_to_string(uint32_t state);
