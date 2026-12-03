#include "next-race.hpp"
#include "rules.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

int find_series_id(const char *yaml, size_t len)
{
	const std::string doc(yaml, strnlen(yaml, len));
	const std::string key = " SeriesID: ";
	const size_t pos = doc.find(key);
	return pos == std::string::npos ? 0 : atoi(doc.c_str() + pos + key.size());
}

double seconds_to_race(const char *yaml, size_t len, int session_num, double time_remain)
{
	if (time_remain < 0 || session_type_condition(find_session_type(yaml, len, session_num)) == COND_RACE)
		return -1.0;

	double total = time_remain;
	for (int n = session_num + 1;; n++) {
		const std::string type = find_session_type(yaml, len, n);
		if (type.empty())
			return -1.0;
		if (session_type_condition(type) == COND_RACE)
			return total;

		// "600.0000 sec" or "unlimited".
		const std::string length = find_session_field(yaml, len, n, "SessionTime");
		char *end = nullptr;
		const double s = strtod(length.c_str(), &end);
		if (end == length.c_str() || s < 0)
			return -1.0;
		total += s;
	}
}

std::string format_countdown(double seconds)
{
	const long t = seconds > 0 ? static_cast<long>(std::ceil(seconds)) : 0;
	char buf[32];
	if (t >= 3600)
		snprintf(buf, sizeof(buf), "%ld:%02ld:%02ld", t / 3600, t / 60 % 60, t % 60);
	else
		snprintf(buf, sizeof(buf), "%ld:%02ld", t / 60, t % 60);
	return buf;
}

std::string next_race_text(const NextRace &race, const std::string &series_name)
{
	if (race.seconds < 0)
		return {};
	const std::string when = "starts in " + format_countdown(race.seconds);
	return series_name.empty() ? when : series_name + " - " + when;
}
