// my-loader: machine power and speed, in percent per machine type. See my_tuning.h.
#include "my_tuning.h"
#include "my_catalog.h"
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>

namespace fs = std::filesystem;

namespace mytune {
namespace {

LogFn Log = [](const char*, ...) {};
fs::path g_game;
std::string U8(const fs::path& p) { auto u = p.u8string(); return std::string(u.begin(), u.end()); }
fs::path PathU8(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }
SRWLOCK g_lock = SRWLOCK_INIT;
std::map<std::string, Pct> g_pct;                          // key -> percent (only the tuned ones)

// ---- the figures scaled: power-like (power, rimpull, engine torque) and speed-like (top speed, max speed), in the
// drive and engine sections ([drive], [[engine]], [[hydrostatic_drive]], [[wheel_drive]], [[road_drive]]...)
bool DriveSection(const std::string& s) {
    return s == "drive" || s == "engine" || (s.size() > 6 && s.compare(s.size() - 6, 6, "_drive") == 0);
}
int Which(const std::string& k) {                          // 1 power, 2 speed, 0 neither
    if (k == "power" || k == "rimpull" || k == "engine_torque") return 1;
    if (k == "top_speed" || k == "max_speed") return 2;
    return 0;
}
struct Fig { int which; double base; };                    // a figure as the file has it

// every scaled figure of a spec text: calls fn(which, value, start, end of the number) in order
template <class F> void Scan(const std::string& t, F fn) {
    std::string sec;
    size_t i = 0;
    while (i < t.size()) {
        size_t e = t.find('\n', i); if (e == std::string::npos) e = t.size();
        size_t a = i; while (a < e && (t[a] == ' ' || t[a] == '\t')) a++;
        if (a < e && t[a] == '[') {
            size_t b = a; while (b < e && t[b] == '[') b++;
            size_t c = t.find(']', b);
            if (c != std::string::npos && c < e) { sec = t.substr(b, c - b); while (!sec.empty() && sec.back() == ' ') sec.pop_back(); }
        } else if (a < e && DriveSection(sec)) {
            size_t k = a; while (k < e && (isalnum((unsigned char)t[k]) || t[k] == '_')) k++;
            std::string key = t.substr(a, k - a);
            size_t q = k; while (q < e && t[q] == ' ') q++;
            int w = Which(key);
            if (w && q < e && t[q] == '=') {
                q++; while (q < e && t[q] == ' ') q++;
                char* end = nullptr;
                double v = strtod(t.c_str() + q, &end);
                size_t n = end ? (size_t)(end - (t.c_str() + q)) : 0;
                if (n && std::isfinite(v)) fn(w, v, q, q + n, sec, key);
            }
        }
        i = e + 1;
    }
}
std::vector<Fig> Figures(const std::string& t) {
    std::vector<Fig> v;
    Scan(t, [&](int w, double x, size_t, size_t, const std::string&, const std::string&) { v.push_back({ w, x }); });
    return v;
}
std::string Num(double v, bool integer) {
    char b[48];
    if (integer && std::fabs(v) < 1e15) snprintf(b, sizeof b, "%lld", (long long)std::llround(v));
    else { snprintf(b, sizeof b, "%.6g", v); if (!strchr(b, '.') && !strchr(b, 'e')) strcat(b, ".0"); }
    return b;
}
// The game's own limits for a mod in its format (format 2), read from the 5c25 exe: [[engine]] power 0x1E6953 and
// rimpull 0x1DD6BC / 0x1F1D8A are 1000 to 2e6, top_speed 0.1 to 20 in [[hydrostatic_drive]] (0x1DD7EB) and 0.1 to 60
// in [[wheel_drive]] (0x1F1DC5). A figure past them makes the game refuse the whole mod, so a tuned one stops there.
// Game specs (machines/*.toml) have no such check (the D11 runs at 9e6 rimpull), so they are not held.
bool Limits(const std::string& sec, const std::string& key, double& lo, double& hi) {
    if (key == "power" || key == "rimpull") { lo = 1000; hi = 2e6; return true; }
    if (key == "top_speed") { lo = 0.1; hi = sec == "hydrostatic_drive" ? 20 : 60; return true; }
    return false;
}
std::string Scaled(const std::string& t, Pct p, const char* held_for = nullptr) {
    std::string out; size_t at = 0;
    Scan(t, [&](int w, double v, size_t s, size_t e, const std::string& sec, const std::string& key) {
        const bool integer = t.find_first_of(".eE", s) >= e;
        out.append(t, at, s - at);
        double x = v * (w == 1 ? p.power : p.speed) / 100.0, lo, hi;
        if (held_for && Limits(sec, key, lo, hi) && (x < lo || x > hi)) {
            const double y = x < lo ? lo : hi;
            Log("tune: %s: [[%s]] %s %g held at %g, the game refuses a mod past %g to %g", held_for, sec.c_str(),
                key.c_str(), x, y, lo, hi);
            x = y;
        }
        out += Num(x, integer);
        at = e;
    });
    out.append(t, at, std::string::npos);
    return out;
}
std::string Pcts(Pct p) { char b[64]; snprintf(b, sizeof b, "power %d%%, speed %d%%", p.power, p.speed); return b; }

// ---- mods\my_tuning.ini: "key = power speed"
fs::path Ini() { return g_game / "mods" / "my_tuning.ini"; }
void Save() {
    std::string s =
        "# My tuning: power and speed of each machine type, in percent (100 = as made).\r\n"
        "# Written by the tuning menu (my loader); you may edit it with the game closed.\r\n"
        "# <spec file> = <power %> <speed %>\r\n";
    for (auto& [k, p] : g_pct) s += k + " = " + std::to_string(p.power) + " " + std::to_string(p.speed) + "\r\n";
    if (FILE* f = _wfopen(Ini().c_str(), L"wb")) { fwrite(s.data(), 1, s.size(), f); fclose(f); }
}
void Load() {
    FILE* f = _wfopen(Ini().c_str(), L"rb");
    if (!f) return;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        char key[400]; int pw = 0, sp = 0;
        if (line[0] == '#' || sscanf(line, " %399[^= ] = %d %d", key, &pw, &sp) != 3) continue;
        if (pw < kMin || pw > kMax || sp < kMin || sp > kMax) { Log("tune: %s: %d %d is outside %d..%d: left at 100", key, pw, sp, kMin, kMax); continue; }
        if (pw != 100 || sp != 100) g_pct[key] = { pw, sp };
    }
    fclose(f);
    for (auto& [k, p] : g_pct) Log("tune: %s: %s", k.c_str(), Pcts(p).c_str());
}

// ---- what the game read (the figures, and the percent they were served at), and the loaded specs
struct Served { std::vector<Fig> figs; Pct at; };
std::map<std::string, Served> g_served;                     // key -> its last read
struct Hit { std::size_t off; bool dbl; int which; double base; };
struct Live { std::uintptr_t world; void* spec; std::string key; std::vector<Hit> hits; };
std::vector<Live> g_live;
constexpr std::size_t kSpecSize = 0x940;                   // the spec objects are 0x940 bytes (docs/MY_5C25_MAP.md)

bool Readable(const void* p, std::size_t n) {
    MEMORY_BASIC_INFORMATION mi;
    if (!VirtualQuery(p, &mi, sizeof mi) || mi.State != MEM_COMMIT || (mi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
    return (std::uintptr_t)p + n <= (std::uintptr_t)mi.BaseAddress + mi.RegionSize;
}
bool CopySpec(const void* spec, std::uint8_t* out) {
    if (!Readable(spec, kSpecSize)) return false;
    __try { memcpy(out, spec, kSpecSize); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool WriteAt(void* spec, std::size_t off, bool dbl, double v) {
    __try {
        if (dbl) *(double*)((std::uint8_t*)spec + off) = v; else *(float*)((std::uint8_t*)spec + off) = (float)v;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

struct GameCls { const char* cls; const char* display; };
const GameCls kGame[] = {
    { "dozer", "Dozer" }, { "excavator", "Excavator" }, { "hauler", "Articulated hauler" }, { "truck", "Truck" },
    { "hooklift", "Hook-lift truck" }, { "medium_loader", "Medium wheel loader" }, { "large_loader", "Large wheel loader" },
    { "compactor", "Roller" }, { "feeder", "Feeder" }, { "bandvagn", "Bandvagn" }, { "dirtbike", "Dirt bike" },
    { "snowmobile", "Snowmobile" },
};
struct Official { std::string key, display, match; };
std::vector<Official> g_official;

std::string ReadFile(const fs::path& p) {
    std::string d;
    if (FILE* f = _wfopen(p.c_str(), L"rb")) { char b[8192]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) d.append(b, n); fclose(f); }
    return d;
}
std::string TopString(const std::string& t, const char* key) {     // key = "value" before the first section
    size_t i = 0;
    while (i < t.size()) {
        size_t e = t.find('\n', i); if (e == std::string::npos) e = t.size();
        std::string l = t.substr(i, e - i);
        size_t a = l.find_first_not_of(" \t");
        if (a != std::string::npos && l[a] == '[') break;
        if (a != std::string::npos && l.compare(a, strlen(key), key) == 0) {
            size_t q1 = l.find('"', a), q2 = q1 == std::string::npos ? q1 : l.find('"', q1 + 1);
            size_t eq = l.find('=', a);
            if (eq != std::string::npos && q2 != std::string::npos && l.substr(a + strlen(key), eq - a - strlen(key)).find_first_not_of(" \t") == std::string::npos)
                return l.substr(q1 + 1, q2 - q1 - 1);
        }
        i = e + 1;
    }
    return "";
}
}  // namespace

void Init(const fs::path& game, LogFn log) {
    Log = log; g_game = game;
    AcquireSRWLockExclusive(&g_lock);
    Load();
    ReleaseSRWLockExclusive(&g_lock);
}

Pct Get(const std::string& key) {
    AcquireSRWLockShared(&g_lock);
    auto it = g_pct.find(key);
    Pct p = it == g_pct.end() ? Pct{} : it->second;
    ReleaseSRWLockShared(&g_lock);
    return p;
}

void Set(const std::string& key, Pct p, std::uintptr_t site) {
    if (p.power < kMin) p.power = kMin; if (p.power > kMax) p.power = kMax;
    if (p.speed < kMin) p.speed = kMin; if (p.speed > kMax) p.speed = kMax;
    AcquireSRWLockExclusive(&g_lock);
    if (p.power == 100 && p.speed == 100) g_pct.erase(key); else g_pct[key] = p;
    Save();
    int wrote = 0;
    for (auto it = g_live.begin(); it != g_live.end();) {
        if (it->world != site) { it = g_live.erase(it); continue; }    // a site that is gone
        if (it->key == key)
            for (auto& h : it->hits) wrote += WriteAt(it->spec, h.off, h.dbl, h.base * (h.which == 1 ? p.power : p.speed) / 100.0) ? 1 : 0;
        ++it;
    }
    ReleaseSRWLockExclusive(&g_lock);
    Log("tune: %s set to %s%s", key.c_str(), Pcts(p).c_str(), wrote ? " (live: the loaded spec changed)" : "");
}

bool Redirect(const std::string& rel, const std::string& text, std::string& outPath) {
    if (rel.rfind("machines/", 0) != 0 || rel.size() < 15 || rel.compare(rel.size() - 5, 5, ".toml")) return false;
    std::vector<Fig> figs = Figures(text);
    if (figs.empty()) return false;
    Pct p = Get(rel);
    AcquireSRWLockExclusive(&g_lock);
    g_served[rel] = { figs, p };
    ReleaseSRWLockExclusive(&g_lock);
    if (p.power == 100 && p.speed == 100) return false;
    fs::path out = g_game / "mods" / ".cache" / "tune" / PathU8(rel);
    std::error_code ec;
    fs::create_directories(out.parent_path(), ec);
    std::string s = Scaled(text, p);
    FILE* f = _wfopen(out.c_str(), L"wb");
    if (!f) { Log("tune: could not write %s", U8(out).c_str()); return false; }
    fwrite(s.data(), 1, s.size(), f); fclose(f);
    outPath = U8(out);
    Log("tune: %s read with %s", rel.c_str(), Pcts(p).c_str());
    return true;
}

void OnSpec(std::uintptr_t world, const char* cls, void* spec) {
    if (!spec || !cls) return;
    const std::string key = std::string("machines/") + cls + ".toml";
    AcquireSRWLockExclusive(&g_lock);
    for (auto it = g_live.begin(); it != g_live.end();) {
        if (it->world != world) { it = g_live.erase(it); continue; }   // a new site: the old one's specs are gone
        if (it->spec == spec) { ReleaseSRWLockExclusive(&g_lock); return; }   // known already (the cached spec again)
        ++it;
    }
    auto sv = g_served.find(key);
    if (sv == g_served.end()) { ReleaseSRWLockExclusive(&g_lock); return; }
    static std::uint8_t buf[kSpecSize];
    Live lv{ world, spec, key, {} };
    std::string found;
    if (CopySpec(spec, buf)) {
        for (auto& fg : sv->second.figs) {
            const double v = fg.base * (fg.which == 1 ? sv->second.at.power : sv->second.at.speed) / 100.0;
            std::vector<Hit> h;
            for (std::size_t o = 8; o + 4 <= kSpecSize; o += 4) {
                float f; memcpy(&f, buf + o, 4);
                if (f == (float)v && v != 0) h.push_back({ o, false, fg.which, fg.base });
                if (o % 8 == 0 && o + 8 <= kSpecSize) { double d; memcpy(&d, buf + o, 8); if (d == v && v != 0) h.push_back({ o, true, fg.which, fg.base }); }
            }
            char b[64];
            if (h.size() == 1) { lv.hits.push_back(h[0]); snprintf(b, sizeof b, "%g at +0x%zX%s", v, h[0].off, h[0].dbl ? " (double)" : ""); }
            else snprintf(b, sizeof b, "%g %s", v, h.empty() ? "not found" : "found more than once (left)");
            found += (found.empty() ? "" : ", ") + std::string(b);
        }
    }
    const bool any = !lv.hits.empty();
    g_live.push_back(std::move(lv));
    ReleaseSRWLockExclusive(&g_lock);
    static std::set<std::string> told;
    if (told.insert(key).second) Log("tune: live %s: %s", key.c_str(), found.empty() ? "spec not readable" : found.c_str());
    (void)any;
}

void Official(const fs::path& src, const fs::path& dst) {
    const std::string manifest = ReadFile(src / "mod.toml");
    const std::string folder = U8(src.filename());
    // [[item]] rows: id = "...", file = "..."
    size_t i = 0;
    while ((i = manifest.find("[[item]]", i)) != std::string::npos) {
        size_t next = manifest.find("[[", i + 8);
        std::string row = manifest.substr(i, next == std::string::npos ? std::string::npos : next - i);
        i += 8;
        auto val = [&](const char* k) -> std::string {
            size_t a = row.find(std::string("\n") + k);
            if (a == std::string::npos) return "";
            size_t q1 = row.find('"', a), q2 = q1 == std::string::npos ? q1 : row.find('"', q1 + 1);
            return q2 == std::string::npos ? "" : row.substr(q1 + 1, q2 - q1 - 1);
        };
        const std::string id = val("id"), file = val("file");
        if (id.empty() || file.empty() || file.find_first_of("/\\") != std::string::npos) continue;
        const std::string text = ReadFile(src / PathU8(file));
        if (text.empty() || Figures(text).empty()) continue;
        const std::string key = folder + "/" + file;
        std::string disp = TopString(text, "name");
        AcquireSRWLockExclusive(&g_lock);
        bool have = false;
        for (auto& o : g_official) have |= o.key == key;
        if (!have) g_official.push_back({ key, disp.empty() ? id : disp, id });
        ReleaseSRWLockExclusive(&g_lock);
        const Pct p = Get(key);
        const std::string want = (p.power == 100 && p.speed == 100) ? text : Scaled(text, p, key.c_str());
        const fs::path out = dst / PathU8(file);
        if (ReadFile(out) == want) continue;
        if (FILE* f = _wfopen(out.c_str(), L"wb")) { fwrite(want.data(), 1, want.size(), f); fclose(f); }
        Log("tune: %s written with %s (the game reads it at start)", key.c_str(), Pcts(p).c_str());
    }
}

std::vector<Type> Types(std::uintptr_t site) {
    std::vector<Type> v;
    for (auto& g : kGame) v.push_back({ std::string("machines/") + g.cls + ".toml", g.display, g.cls, 0, false });
    for (auto& r : mycat::Machines()) v.push_back({ "machines/" + r.name + ".toml", r.display.empty() ? r.name : r.display, r.name, 1, false });
    AcquireSRWLockShared(&g_lock);
    for (auto& o : g_official) v.push_back({ o.key, o.display, o.match, 2, false });
    for (auto& t : v)
        for (auto& l : g_live) if (l.world == site && l.key == t.key && !l.hits.empty()) t.live = true;
    ReleaseSRWLockShared(&g_lock);
    return v;
}

bool TypeOfMachine(const char* machine, std::uintptr_t site, Type& out) {
    if (!machine || !*machine) return false;
    std::string n = machine;
    if (n.rfind("delivered_", 0) == 0) n = n.substr(10);
    size_t best = 0;
    for (auto& t : Types(site)) {
        if (t.match.size() <= best || n.compare(0, t.match.size(), t.match)) continue;
        std::string rest = n.substr(t.match.size());
        if (!rest.empty() && (rest[0] != '_' || rest.size() < 2 || rest.find_first_not_of("0123456789", 1) != std::string::npos)) continue;
        out = t; best = t.match.size();
    }
    return best > 0;
}
}  // namespace mytune
