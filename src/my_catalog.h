// My catalog machines for Dirt Town 0.2.0 (5c25db8fe242): mods/<mod>/mod.toml [[catalog]] rows of
// type = "machine" become machines of a stock class with their own spec file, listed in the station's
// catalog (so the F10 spawner and the forward station show them).
//
// What it changes in the game (all checked by their bytes first, see my_catalog.cpp and docs/MY_5C25_MAP.md):
//   - the station catalog (0x4C2D50): one row per catalog machine, after the game's own rows
//   - the class lookup (0xE87980): a catalog row's name is its class
//   - the class spec loaders: a catalog row reads machines/<row>.toml into a cache of its own
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace mycat {
using LogFn = void (*)(const char* fmt, ...);

// One [[catalog]] row from a mod. Returns false (and logs why) when it is not used.
bool Add(const std::string& mod, const std::string& name, const std::string& display, const std::string& cls,
         const std::string& kind, const std::string& type, LogFn log);

// The file aliases the rows need: "machines/<row>.toml" -> the file "machines/<class>_<kind>.toml" stands for,
// when the two names differ (the game builds a spec's path from the row's name). Call after the mods' files are
// in `over`.
void AddAliases(std::map<std::string, std::string>& over, LogFn log);

std::size_t Count();

// my-loader tuning menu: the catalog machines (row name, display, class), in the order they were added
struct MachineRow { std::string name, display, cls; };
std::vector<MachineRow> Machines();

// The file reader asks this for each read: a catalog attachment's spec is read from its own file while the game
// reads machines/<class>.toml for it. Changes `rel` and returns true then.
bool Redirect(std::string& rel);

// Engine side: only on game 5c25db8fe242 with the expected bytes; nothing is changed otherwise.
bool Install(std::uint8_t* ib, const std::string& gameId, LogFn log);
}
