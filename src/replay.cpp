// Round replay recorder: the file, its clock, and the entry points replay.h
// declares. What goes into the file is written by the files replay_internal.h
// lists.

#include "replay.h"
#include "replay_internal.h"

#include "bf/gameevent.h"
#include "bf/ui.h"
#include "debug.h"
#include "settings.h"
#include "util.h"
#include "version.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <format>
#include <string>
#include <string_view>
#include <vector>

// ---------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------

static const int SAMPLE_HZ = 10;
static const int FLUSH_INTERVAL_MS = 2000;
// The file format, written as "v" in the header. docs/replay-format.md
// describes every record. A reader skips record kinds and fields it does not
// know, so adding one does not need a new version; changing or removing one does.
static const int FORMAT_VERSION = 5;

static FILE* g_file = nullptr;
static LARGE_INTEGER g_qpcFreq = {};
static LARGE_INTEGER g_qpcStart = {};
static double g_lastSampleTime = -1.0;
static DWORD g_lastFlushTick = 0;
static bool g_fileHasContent = false;   // anything written after the header
// The file is named replays\replay_<timestamp>_<map>.ndjson. A file that opens
// with the join opens before the server has said the level, so it is opened
// as replays\replay_<timestamp>.ndjson and renamed when SetLevel arrives.
static std::string g_filePath;          // as it is now on disk
static std::string g_fileStem;          // replays\replay_<timestamp>
static bool g_fileHasMap = false;       // g_filePath names the map
static std::string g_mapName;           // the latest SetLevel's map, "" since a new join

// ---------------------------------------------------------------------------
// Shared with the recorder's other files
// ---------------------------------------------------------------------------

double replayNow()
{
    if (g_qpcFreq.QuadPart == 0) return 0.0;
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return (double)(t.QuadPart - g_qpcStart.QuadPart) / (double)g_qpcFreq.QuadPart;
}

// Escape an ISO-8859-1 byte string into a JSON string literal (without quotes).
std::string jsonEscape(const char* s, size_t len)
{
    std::string out;
    out.reserve(len + 8);
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)s[i];
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20 || c >= 0x7F) {
                    char buf[8];
                    _snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                }
                else out += (char)c;
        }
    }
    return out;
}

std::string jsonEscape(const std::string& s) { return jsonEscape(s.data(), s.size()); }

// Copy bytes out of a game-owned struct without trusting its size. Used to dump
// the payload of events whose layout we have not mapped yet.
size_t safeCopy(void* dst, const void* src, size_t len)
{
    __try {
        memcpy(dst, src, len);
        return len;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

bool replayFileOpen()
{
    return g_file != nullptr;
}

void writeLine(const std::string& line)
{
    if (!g_file) return;
    fwrite(line.data(), 1, line.size(), g_file);
    fputc('\n', g_file);
    g_fileHasContent = true;

    DWORD tick = GetTickCount();
    if (tick - g_lastFlushTick > FLUSH_INTERVAL_MS) {
        fflush(g_file);
        g_lastFlushTick = tick;
    }
}

// ---------------------------------------------------------------------------
// File names and retention
// ---------------------------------------------------------------------------

// The map out of a SetLevel's level path, "bf1942/levels/Wake/" -> "Wake",
// kept to what is safe in a file name.
static std::string mapNameFromLevelPath(const char* path, size_t len)
{
    std::string_view p(path, len);
    while (!p.empty() && (p.back() == '/' || p.back() == '\\')) p.remove_suffix(1);
    size_t slash = p.find_last_of("/\\");
    if (slash != std::string_view::npos) p.remove_prefix(slash + 1);
    std::string out;
    for (char c : p) {
        bool safe = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
        out += safe ? c : '_';
        if (out.size() >= 48) break;
    }
    return out;
}

// Give the open file the map's name once the map is known. The CRT does not
// open files for sharing with a rename, so the file is closed, renamed and
// opened again to append. If the rename fails the file keeps its name.
static void nameFileAfterMap()
{
    if (!g_file || g_fileHasMap || g_mapName.empty()) return;
    std::string named = g_fileStem + "_" + g_mapName + ".ndjson";
    fclose(g_file);
    if (MoveFileA(g_filePath.c_str(), named.c_str())) g_filePath = named;
    else debuglogt("replay: could not rename %s to %s (%lu)\n", g_filePath.c_str(), named.c_str(), GetLastError());
    g_fileHasMap = true;
    g_file = fopen(g_filePath.c_str(), "ab");
    if (!g_file) {
        debuglogt("replay: failed to reopen %s\n", g_filePath.c_str());
        return;
    }
    setvbuf(g_file, nullptr, _IOFBF, 1 << 16);
}

bool parseReplaySize(const std::string& text, uint64_t& bytes)
{
    const char* s = text.c_str();
    while (*s == ' ' || *s == '\t') s++;
    char* end = nullptr;
    double n = strtod(s, &end);
    if (end == s || !std::isfinite(n) || n < 0) return false;
    while (*end == ' ' || *end == '\t') end++;
    double unit = 1;
    switch (*end) {
        case 'k': case 'K': unit = 1024.0; end++; break;
        case 'm': case 'M': unit = 1024.0 * 1024; end++; break;
        case 'g': case 'G': unit = 1024.0 * 1024 * 1024; end++; break;
        case 't': case 'T': unit = 1024.0 * 1024 * 1024 * 1024; end++; break;
    }
    if (unit > 1 && (*end == 'i' || *end == 'I')) end++;  // "1GiB"
    if (*end == 'b' || *end == 'B') end++;                 // "1GB"
    while (*end == ' ' || *end == '\t') end++;
    if (*end) return false;
    n *= unit;
    if (n >= 1e18) return false;
    bytes = (uint64_t)n;
    return true;
}

int replay_prune(bool tell)
{
    uint64_t limit = 0;
    std::string setting = WideStringToISO88591(g_settings.recordReplaysLimit.value);
    if (!parseReplaySize(setting, limit)) {
        debuglogt("replay: recordReplaysLimit '%s' is not a size, keeping every recording\n", setting.c_str());
        return 0;
    }
    if (limit == 0) return 0;

    struct Recording {
        ULONGLONG written;
        uint64_t size;
        std::string path;
    };
    std::vector<Recording> recordings;
    uint64_t total = 0;
    WIN32_FIND_DATAA fd;
    HANDLE find = FindFirstFileA("replays\\replay_*.ndjson", &fd);
    if (find == INVALID_HANDLE_VALUE) return 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        uint64_t size = ((uint64_t)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
        ULONGLONG written = ((ULONGLONG)fd.ftLastWriteTime.dwHighDateTime << 32) | fd.ftLastWriteTime.dwLowDateTime;
        recordings.push_back({ written, size, std::string("replays\\") + fd.cFileName });
        total += size;
    } while (FindNextFileA(find, &fd));
    FindClose(find);
    if (total <= limit) return 0;

    // Oldest first. The file being written is never deleted.
    std::sort(recordings.begin(), recordings.end(), [](const Recording& a, const Recording& b) { return a.written < b.written; });
    int deleted = 0;
    uint64_t freed = 0;
    for (const Recording& r : recordings) {
        if (total <= limit) break;
        if (g_file && _stricmp(r.path.c_str(), g_filePath.c_str()) == 0) continue;
        if (DeleteFileA(r.path.c_str())) {
            total -= r.size;
            freed += r.size;
            deleted++;
            debuglogt("replay: pruned %s (%llu bytes)\n", r.path.c_str(), r.size);
        }
        else debuglogt("replay: could not delete %s (%lu)\n", r.path.c_str(), GetLastError());
    }
    if (deleted && tell) {
        BfMenu::getSingleton()->outputConsole(std::format("plus: deleted {} old replay{} ({:.1f} MB) to stay under recordReplaysLimit {}",
            deleted, deleted == 1 ? "" : "s", freed / (1024.0 * 1024.0), setting));
    }
    return deleted;
}

// ---------------------------------------------------------------------------
// File lifecycle
// ---------------------------------------------------------------------------

bool replay_start()
{
    if (g_file) return true;
    if (!g_settings.recordReplays) return false;

    CreateDirectoryA("replays", nullptr);
    // Before the new file opens, so every finished recording counts and none
    // being written is touched.
    replay_prune(true);

    time_t t = time(nullptr);
    struct tm lt;
    localtime_s(&lt, &t);
    char stem[128];
    strftime(stem, sizeof(stem), "replays\\replay_%Y%m%d-%H%M%S", &lt);
    g_fileStem = stem;
    // A file that begins after the join knows its map already.
    g_fileHasMap = !g_mapName.empty();
    g_filePath = g_fileStem + (g_fileHasMap ? "_" + g_mapName : "") + ".ndjson";
    const char* name = g_filePath.c_str();

    g_file = fopen(name, "wb");
    if (!g_file) {
        debuglogt("replay: failed to open %s\n", name);
        return false;
    }
    setvbuf(g_file, nullptr, _IOFBF, 1 << 16);

    QueryPerformanceFrequency(&g_qpcFreq);
    QueryPerformanceCounter(&g_qpcStart);
    g_lastSampleTime = -1.0;
    g_lastFlushTick = GetTickCount();
    resetObjectSampler();
    resetPartSampler();

    char iso[64];
    strftime(iso, sizeof(iso), "%Y-%m-%dT%H:%M:%S", &lt);
    // `plus` is the marketing version out of version.h, bumped by hand and
    // neither stamped by CI nor tied to a commit, so it cannot answer "which
    // recorder wrote this". `build` can -- the compiler stamps it per build, so
    // a file says whether it predates a given recorder change. `game` says which
    // game the file is of: bfstats keeps BF1942's and Battlefield Vietnam's
    // recordings apart, and reads a file with no `game` as BF1942.
    writeLine(std::format("{{\"k\":\"h\",\"v\":{},\"game\":\"bf1942\",\"plus\":\"{}\",\"build\":\"{}\",\"start\":\"{}\",\"hz\":{}}}",
        FORMAT_VERSION, jsonEscape(WideStringToISO88591(build_version)),
        jsonEscape(__DATE__ " " __TIME__), iso, SAMPLE_HZ));
    g_fileHasContent = false;

    debuglogt("replay: recording to %s\n", name);
    BfMenu::getSingleton()->outputConsole(std::string("plus: recording replay to ") + name);

    // A file that begins after the join opens with what the join said, the
    // players, the objects standing, their projectile pools and the players'
    // kits, and who is playing. One that begins with the join holds nothing
    // yet (its 0x1A let the last join's go) and records the join as it comes.
    writeHeldJoin();
    return true;
}

void replay_stop()
{
    if (!g_file) return;
    writeLine(std::format("{{\"k\":\"end\",\"t\":{:.3f}}}", replayNow()));
    fclose(g_file);
    g_file = nullptr;
    debuglogt("replay: stopped\n");
}

// ---------------------------------------------------------------------------
// Entry points
// ---------------------------------------------------------------------------

void replay_onEvent(GameEvent* event)
{
    int type = event->getType();
    // A new join: what the last one said, and what it made, no longer hold.
    // Let go first, so a file this event starts does not open with the last
    // server's level, players or objects.
    if (type == 0x1A) {
        forgetJoin();
        g_mapName.clear();
    }
    if (type == BF_SetLevelEvent) {
        auto ev = reinterpret_cast<SetLevelEvent*>(event);
        g_mapName = mapNameFromLevelPath(ev->levelPath, strnlen(ev->levelPath, sizeof(ev->levelPath)));
    }
    if (g_settings.recordReplays) {
        // A join sequence starts a new file; every join recorded so far opens with
        // event 0x1A. Map end is deliberately not the boundary: the server keeps
        // sending that map's teardown after GameStatus(ENDMAP), and the client
        // relaunches between maps anyway, closing the file on its way out.
        if (g_file && g_fileHasContent && type == 0x1A) replay_stop();
        if (g_file || replay_start()) {
            recordEvent(event);
            nameFileAfterMap();
        }
    }
    holdJoinEvent(event);
    holdObjectEvent(event);
}

void replay_onFrame()
{
    if (!g_settings.recordReplays) {
        if (g_file) replay_stop();
        return;
    }
    if (!g_file && !replay_start()) return;

    double t = replayNow();
    if (g_lastSampleTime >= 0.0 && t - g_lastSampleTime < 1.0 / SAMPLE_HZ) return;
    g_lastSampleTime = t;

    sampleObjects(t);
    sampleParts(t);
    sampleTickets(t);
    samplePlayers(t);
    sampleControlPoints(t);
}

// Chat as the client displays it. The server never sends players their own
// chat back, so ChatFragment events miss everything the recording player says;
// this catches every line on its way to the chat box instead.
void replay_onChat(const wchar_t* text, size_t length, int playerId, int team)
{
    if (!g_settings.recordReplays || !text) return;
    if (!g_file && !replay_start()) return;
    std::string iso = WideStringToISO88591(std::wstring(text, length));
    writeLine(std::format("{{\"k\":\"chat\",\"t\":{:.3f},\"pid\":{},\"team\":{},\"text\":\"{}\"}}",
        replayNow(), playerId, team, jsonEscape(iso)));
}
