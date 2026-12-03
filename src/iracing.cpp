#include "iracing.hpp"
#include "rules.hpp"

#include <cstring>
#include <string>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace {

// Layout of the iRacing SDK shared memory (irsdk_defines.h).
constexpr int STATUS_CONNECTED = 1;
constexpr int MAX_BUFS = 4;
constexpr int TYPE_BOOL = 1;
constexpr int TYPE_INT = 2;
constexpr int TYPE_DOUBLE = 5;
constexpr int STALE_MS = 5000;

struct VarBuf {
	int tickCount;
	int bufOffset;
	int pad[2];
};

struct Header {
	int ver;
	int status;
	int tickRate;
	int sessionInfoUpdate;
	int sessionInfoLen;
	int sessionInfoOffset;
	int numVars;
	int varHeaderOffset;
	int numBuf;
	int bufLen;
	int pad[2];
	VarBuf varBuf[MAX_BUFS];
};

struct VarHeader {
	int type;
	int offset;
	int count;
	bool countAsTime;
	char pad[3];
	char name[32];
	char desc[64];
	char unit[32];
};

static_assert(sizeof(Header) == 112, "irsdk header layout");
static_assert(sizeof(VarHeader) == 144, "irsdk var header layout");

const VarHeader *find_var(const char *base, const Header &h, const char *name, int type)
{
	const auto *vars = reinterpret_cast<const VarHeader *>(base + h.varHeaderOffset);
	for (int i = 0; i < h.numVars; i++) {
		if (vars[i].type == type && strncmp(vars[i].name, name, sizeof(vars[i].name)) == 0)
			return &vars[i];
	}
	return nullptr;
}

} // namespace

bool IRacing::read_state(const char *base, uint32_t &state, int &tick, NextRace *race)
{
	Header h;
	memcpy(&h, base, sizeof(h));
	if (!(h.status & STATUS_CONNECTED) || h.numBuf < 1 || h.numBuf > MAX_BUFS || h.bufLen <= 0)
		return false;

	const VarHeader *on_track = find_var(base, h, "IsOnTrack", TYPE_BOOL);
	const VarHeader *in_garage = find_var(base, h, "IsInGarage", TYPE_BOOL);
	const VarHeader *replay = find_var(base, h, "IsReplayPlaying", TYPE_BOOL);
	const VarHeader *session_num = find_var(base, h, "SessionNum", TYPE_INT);
	const VarHeader *time_remain = find_var(base, h, "SessionTimeRemain", TYPE_DOUBLE);

	// Copy the newest buffer; retry if the sim overwrote it mid-copy.
	std::vector<char> buf(h.bufLen);
	bool ok = false;
	for (int attempt = 0; attempt < 2 && !ok; attempt++) {
		memcpy(&h, base, sizeof(h));
		int latest = 0;
		for (int i = 1; i < h.numBuf; i++) {
			if (h.varBuf[i].tickCount > h.varBuf[latest].tickCount)
				latest = i;
		}
		tick = h.varBuf[latest].tickCount;
		memcpy(buf.data(), base + h.varBuf[latest].bufOffset, buf.size());
		const auto *now = reinterpret_cast<const Header *>(base);
		ok = now->varBuf[latest].tickCount == tick;
	}
	if (!ok)
		return false;

	auto get_bool = [&](const VarHeader *v) {
		return v && v->offset >= 0 && v->offset < h.bufLen && buf[v->offset] != 0;
	};

	state = 0;
	if (get_bool(on_track))
		state |= COND_IN_CAR;
	if (get_bool(in_garage))
		state |= COND_IN_GARAGE;
	if (get_bool(replay))
		state |= COND_IN_REPLAY;

	if (session_num && session_num->offset >= 0 && session_num->offset + 4 <= h.bufLen && h.sessionInfoLen > 0) {
		int num;
		memcpy(&num, buf.data() + session_num->offset, sizeof(num));
		const char *yaml = base + h.sessionInfoOffset;
		state |= session_type_condition(find_session_type(yaml, h.sessionInfoLen, num));

		if (race && time_remain && time_remain->offset >= 0 && time_remain->offset + 8 <= h.bufLen) {
			double remain;
			memcpy(&remain, buf.data() + time_remain->offset, sizeof(remain));
			race->series_id = find_series_id(yaml, h.sessionInfoLen);
			race->seconds = seconds_to_race(yaml, h.sessionInfoLen, num, remain);
		}
	}
	return true;
}

#ifdef _WIN32

IRacing::~IRacing()
{
	close();
}

void IRacing::close()
{
	if (view_)
		UnmapViewOfFile(view_);
	if (map_)
		CloseHandle(map_);
	view_ = nullptr;
	map_ = nullptr;
	last_tick_ = -1;
}

uint32_t IRacing::poll(NextRace &race)
{
	race = NextRace();
	if (!map_) {
		map_ = OpenFileMappingW(FILE_MAP_READ, FALSE, L"Local\\IRSDKMemMapFileName");
		if (!map_)
			return 0;
		view_ = static_cast<const char *>(MapViewOfFile(map_, FILE_MAP_READ, 0, 0, 0));
		if (!view_) {
			close();
			return 0;
		}
		last_tick_ms_ = GetTickCount64();
	}

	uint32_t state = 0;
	int tick = 0;
	if (!read_state(view_, state, tick, &race))
		return 0;

	// If the sim crashed, our open handle keeps the stale map alive. Drop it when
	// telemetry stops moving; if the sim is still running we simply reopen it.
	const uint64_t now = GetTickCount64();
	if (tick != last_tick_) {
		last_tick_ = tick;
		last_tick_ms_ = now;
	} else if (now - last_tick_ms_ > STALE_MS) {
		close();
	}
	return state;
}

Focus iracing_focus()
{
	HWND hwnd = GetForegroundWindow();
	DWORD pid = 0;
	if (!hwnd || !GetWindowThreadProcessId(hwnd, &pid) || !pid)
		return Focus::None;

	HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
	if (!proc)
		return Focus::None;
	wchar_t path[MAX_PATH];
	DWORD len = MAX_PATH;
	const bool ok = QueryFullProcessImageNameW(proc, 0, path, &len);
	CloseHandle(proc);
	if (!ok)
		return Focus::None;

	const wchar_t *exe = wcsrchr(path, L'\\');
	exe = exe ? exe + 1 : path;
	if (_wcsnicmp(exe, L"iRacingSim", 10) == 0)
		return Focus::Sim;
	if (_wcsnicmp(exe, L"iRacing", 7) == 0)
		return Focus::UI;
	return Focus::None;
}

#else // iRacing only runs on Windows.

IRacing::~IRacing() = default;
void IRacing::close()
{
	map_ = nullptr;
	view_ = nullptr;
	last_tick_ = -1;
	last_tick_ms_ = 0;
}
uint32_t IRacing::poll(NextRace &race)
{
	race = NextRace();
	return 0;
}
Focus iracing_focus()
{
	return Focus::None;
}

#endif
