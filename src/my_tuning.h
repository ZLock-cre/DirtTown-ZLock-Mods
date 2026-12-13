// my-loader: the tuning menu's data side. Each machine type (a game class, a catalog row, a game-format mod item)
// can have its power and speed raised or lowered, in percent. The settings live in mods\my_tuning.ini.
//
// - Game machines and catalog machines: their spec file (machines/<x>.toml) is served scaled when the game reads
//   it (a site's first use of that type), and the loaded spec is also changed in memory where its figures can be
//   found (live, as an experiment: the log says what it found).
// - Game-format mods (the official\ copies): their item file is written scaled into the game's mods folder at
//   game start; the game reads those only at start.
#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace mytune {
using LogFn = void (*)(const char* fmt, ...);

void Init(const std::filesystem::path& game, LogFn log);  // reads mods\my_tuning.ini

struct Pct { int power = 100, speed = 100; };
Pct Get(const std::string& key);
// saves it, and changes the specs loaded on `site` where their figures were found (live)
void Set(const std::string& key, Pct p, std::uintptr_t site);
constexpr int kMin = 25, kMax = 400, kStep = 5;

// the game reads `rel` (a data path) whose text is `sourceText`: true and the path of a scaled copy to read
// instead when it is a tuned spec
bool Redirect(const std::string& rel, const std::string& sourceText, std::string& outPath);

// a spec the game just loaded (my_catalog's spec hooks): the world, class or catalog row name, the Spec object
void OnSpec(std::uintptr_t world, const char* cls, void* spec);

// a game-format folder the loader copied: write its item files, scaled, from src into dst
void Official(const std::filesystem::path& src, const std::filesystem::path& dst);

// the types the menu lists
struct Type {
    std::string key;        // machines/dozer.toml, machines/dozer_rmc_d11.toml, liebherr_r9350/liebherr_r9350.toml
    std::string display;    // Dozer, CAT D11 (red), Liebherr R 9350
    std::string match;      // what a machine's name starts with: dozer, dozer_rmc_d11, liebherr_r9350
    int kind = 0;           // 0 the game's, 1 a catalog mod's, 2 a game-format mod's
    bool live = false;      // on `site`, a loaded spec's figures were found: changes count at once
};
std::vector<Type> Types(std::uintptr_t site);             // game classes, catalog rows, official items
bool TypeOfMachine(const char* machineName, std::uintptr_t site, Type& out);   // "dozer_rmc_d11_2" -> its type
}
