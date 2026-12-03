// Standalone test for rule matching and telemetry parsing:
//   g++ -std=c++17 -Isrc tests/test_logic.cpp src/rules.cpp src/iracing.cpp -o test_logic && ./test_logic
#include "iracing.hpp"
#include "rules.hpp"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

static const char YAML[] = "WeekendInfo:\n TrackName: spa\nSessionInfo:\n Sessions:\n"
			   " - SessionNum: 0\n   SessionLaps: unlimited\n   SessionType: Practice\n"
			   " - SessionNum: 1\n   SessionType: Lone Qualify\n"
			   " - SessionNum: 2\n   SessionType: Race\n"
			   " - SessionNum: 10\n   SessionType: Warmup\n";

// Builds a fake iRacing shared memory block.
static std::vector<char> make_memory(int status, bool on_track, bool garage, bool replay, int session)
{
	std::vector<char> mem(4096, 0);
	int *h = reinterpret_cast<int *>(mem.data());
	const char *names[] = {"IsOnTrack", "IsInGarage", "IsReplayPlaying", "SessionNum"};
	h[1] = status;
	h[4] = sizeof(YAML); // sessionInfoLen
	h[5] = 2048;         // sessionInfoOffset
	h[6] = 4;            // numVars
	h[7] = 112;          // varHeaderOffset
	h[8] = 2;            // numBuf
	h[9] = 16;           // bufLen
	h[12] = 5;           // varBuf[0].tickCount (older)
	h[13] = 1024;        // varBuf[0].bufOffset
	h[16] = 6;           // varBuf[1].tickCount (newest)
	h[17] = 1536;        // varBuf[1].bufOffset
	for (int i = 0; i < 4; i++) {
		char *v = mem.data() + 112 + i * 144;
		int type = i == 3 ? 2 : 1, offset = i * 4;
		memcpy(v, &type, 4);
		memcpy(v + 4, &offset, 4);
		strcpy(v + 16, names[i]);
	}
	char *buf = mem.data() + 1536;
	buf[0] = on_track;
	buf[4] = garage;
	buf[8] = replay;
	memcpy(buf + 12, &session, 4);
	mem[1024] = !on_track; // stale buffer must be ignored
	memcpy(mem.data() + 2048, YAML, sizeof(YAML));
	return mem;
}

int main()
{
	assert(find_session_type(YAML, sizeof(YAML), 0) == "Practice");
	assert(find_session_type(YAML, sizeof(YAML), 1) == "Lone Qualify");
	assert(find_session_type(YAML, sizeof(YAML), 2) == "Race");
	assert(find_session_type(YAML, sizeof(YAML), 10) == "Warmup");
	assert(find_session_type(YAML, sizeof(YAML), 3).empty());
	assert(session_type_condition("Open Qualify") == COND_QUALIFYING);
	assert(session_type_condition("Heat Race") == COND_RACE);
	assert(session_type_condition("Offline Testing") == COND_PRACTICE);

	uint32_t state = 0;
	int tick = 0;
	auto mem = make_memory(1, true, false, false, 2);
	assert(IRacing::read_state(mem.data(), state, tick));
	assert(state == (COND_IN_CAR | COND_RACE) && tick == 6);
	mem = make_memory(1, false, true, false, 1);
	assert(IRacing::read_state(mem.data(), state, tick) && state == (COND_IN_GARAGE | COND_QUALIFYING));
	mem = make_memory(1, false, false, true, 0);
	assert(IRacing::read_state(mem.data(), state, tick) && state == (COND_IN_REPLAY | COND_PRACTICE));
	mem = make_memory(0, true, false, false, 2);
	assert(!IRacing::read_state(mem.data(), state, tick));

	const uint32_t race_car = COND_IN_CAR | COND_RACE;
	assert(focused_state(race_car, Focus::Sim) == (COND_IN_IRACING | race_car));
	assert(focused_state(race_car, Focus::UI) == (COND_IN_IRACING | COND_IN_UI | COND_RACE));
	assert(focused_state(0, Focus::UI) == (COND_IN_IRACING | COND_IN_UI));
	assert(focused_state(0, Focus::Sim) == COND_IN_IRACING);
	assert(focused_state(race_car, Focus::None) == 0);

	const std::vector<Rule> rules = {
		{COND_IN_IRACING, "Any iRacing"},
		{COND_IN_CAR, "Car"},
		{COND_IN_CAR | COND_RACE, "Race car"},
		{COND_IN_GARAGE | COND_QUALIFYING, "Quali garage"},
		{COND_IN_UI, "Menu"},
	};
	assert(best_rule(rules, COND_IN_CAR | COND_PRACTICE)->scene == "Car");
	assert(best_rule(rules, COND_IN_CAR | COND_RACE)->scene == "Race car");
	assert(best_rule(rules, COND_IN_GARAGE | COND_QUALIFYING)->scene == "Quali garage");
	assert(best_rule(rules, COND_IN_GARAGE | COND_RACE) == nullptr);
	assert(best_rule(rules, focused_state(COND_IN_GARAGE | COND_RACE, Focus::Sim))->scene == "Any iRacing");
	assert(best_rule(rules, focused_state(race_car, Focus::Sim))->scene == "Race car");
	assert(best_rule(rules, focused_state(0, Focus::None)) == nullptr);
	assert(best_rule(rules, COND_IN_UI)->scene == "Menu");
	assert(best_rule(rules, focused_state(race_car, Focus::UI))->scene == "Menu");

	puts("all tests passed");
	return 0;
}
