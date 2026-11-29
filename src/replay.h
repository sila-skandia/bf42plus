#pragma once
#include <cstdint>
#include <string>

class GameEvent;

// Round replay recorder.
//
// When g_settings.recordReplays is on, every GameEvent received from the server
// and a periodic sample of every networked object's transform is appended as
// newline-delimited JSON to replays/replay_<timestamp>_<map>.ndjson in the game
// directory. Nothing is decoded from the network bitstream: the sampler reads
// the world after the client has applied the server's updates.

// Called from GameEventManager::getNextRcvdEvent_hook for every received event,
// before the event is handled (so events the DLL swallows are still logged).
// Also called with recording off: the join's own events (the server, the
// level, the rules) are kept, and the players, every object made since that
// still stands, the projectile pools and each player's kit, so a file begun
// mid-round still names them.
void replay_onEvent(GameEvent* event);

// Called once per rendered frame while in-game. Throttles itself to the sample rate.
void replay_onFrame();

// Called for every line the chat box displays, including the recording
// player's own, which never arrive as events.
void replay_onChat(const wchar_t* text, size_t length, int playerId, int team);

// Called when a player fires a weapon.
void replay_onFire(int playerId, bool isPrimary, bool isSecondary);

// Close the current file, if any.
void replay_stop();

// Open a replay file now, if the setting is on and none is open. Returns
// whether a file is open afterwards. The console calls it when the user types
// plus.recordReplays 1, so recording starts then, not on the next event/frame.
bool replay_start();

// Delete the oldest recordings in replays/ until they take up no more than
// plus.recordReplaysLimit (0 keeps everything). The file being written is
// never deleted. Runs when a file opens and when the limit is changed; `tell`
// writes what it deleted to the console. Returns how many it deleted.
int replay_prune(bool tell);

// A size as plus.recordReplaysLimit takes it: a number of bytes, or with K, M,
// G or T (1024 each, an optional "B" or "iB" after), such as "1G" or "500M".
bool parseReplaySize(const std::string& text, uint64_t& bytes);

// Install the recorder's own code hooks (every round fired, FireArms::Fire).
void replay_hook_init();
