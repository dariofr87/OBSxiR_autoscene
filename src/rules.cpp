#include "rules.hpp"

#include <bitset>
#include <cctype>
#include <cstring>

const char *const CONDITION_NAMES[CONDITION_COUNT] = {
	"In car", "In garage", "In replay", "Practice", "Qualifying", "Race", "In UI",
};

uint32_t session_type_condition(const std::string &t)
{
	// Known values: Practice, Open Qualify, Lone Qualify, Offline Testing,
	// Warmup, Race, Heat Race, ...
	if (t.find("Qualify") != std::string::npos)
		return COND_QUALIFYING;
	if (t.find("Race") != std::string::npos)
		return COND_RACE;
	if (t.find("Practice") != std::string::npos || t.find("Testing") != std::string::npos ||
	    t.find("Warmup") != std::string::npos)
		return COND_PRACTICE;
	return 0;
}

std::string find_session_field(const char *yaml, size_t len, int session_num, const char *field)
{
	const std::string doc(yaml, strnlen(yaml, len));
	const std::string key = "SessionNum: " + std::to_string(session_num);
	const std::string name = std::string(field) + ": ";

	size_t pos = 0;
	while ((pos = doc.find(key, pos)) != std::string::npos) {
		pos += key.size();
		if (pos < doc.size() && std::isdigit(static_cast<unsigned char>(doc[pos])))
			continue; // e.g. SessionNum: 1 vs SessionNum: 10

		// The field belongs to this entry only if it comes before the next one.
		const size_t next = doc.find("SessionNum:", pos);
		const size_t found = doc.find(name, pos);
		if (found == std::string::npos || (next != std::string::npos && found > next))
			return {};

		const size_t start = found + name.size();
		const size_t end = doc.find_first_of("\r\n", start);
		return doc.substr(start, end == std::string::npos ? std::string::npos : end - start);
	}
	return {};
}

std::string find_session_type(const char *yaml, size_t len, int session_num)
{
	return find_session_field(yaml, len, session_num, "SessionType");
}

uint32_t focused_state(uint32_t telemetry, Focus focus)
{
	switch (focus) {
	case Focus::Sim:
		return telemetry;
	case Focus::UI:
		return COND_IN_UI | (telemetry & (COND_PRACTICE | COND_QUALIFYING | COND_RACE));
	default:
		return 0;
	}
}

const Rule *best_rule(const std::vector<Rule> &rules, uint32_t state)
{
	const Rule *best = nullptr;
	size_t best_count = 0;
	for (const Rule &r : rules) {
		if (!r.mask || r.scene.empty() || (state & r.mask) != r.mask)
			continue;
		const size_t count = std::bitset<32>(r.mask).count();
		if (count > best_count) {
			best = &r;
			best_count = count;
		}
	}
	return best;
}

std::string state_to_string(uint32_t state)
{
	std::string out;
	for (int i = 0; i < CONDITION_COUNT; i++) {
		if (state & (1u << i)) {
			if (!out.empty())
				out += " + ";
			out += CONDITION_NAMES[i];
		}
	}
	return out.empty() ? "(none)" : out;
}
