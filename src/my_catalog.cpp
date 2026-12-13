// My catalog machines for Dirt Town 0.2.0 (5c25db8fe242). See my_catalog.h and docs/MY_5C25_MAP.md.
//
// Every address below is an RVA in dirttown.exe 5c25db8fe242 (SHA256 669f09a3...). Install() checks the bytes of
// every place it changes before it changes any of them, so another build of the game is left alone.
#include "my_catalog.h"
#include "my_tuning.h"
#include "ml_api.h"
#include "kit_bring.h"
#include <intrin.h>
#include <windows.h>
#include <cstring>
#include <deque>
#include <map>
#include <set>
#include <string>

namespace mycat {
namespace {

LogFn Log = nullptr;
std::uint8_t* g_ib = nullptr;

struct Row {
    std::string mod, name, display, lower, cls, kind;
    std::string spec;                                     // an attachment's own file, "machines/<class>_<kind>.toml"
    bool att = false;                                     // an attachment (type 0x101), else a machine (0x100)
    bool ok = true;
};
std::deque<Row> g_rows;                                   // deque: the catalog keeps pointers to these strings

// ---- the game's classes: the class lookup's answers (.rdata, 0x28 bytes: name, create, 0, build, 0)
struct Cls { const char* name; std::uint32_t desc; };
const Cls kClasses[] = {
    { "dozer", 0x1CB6A60 }, { "medium_loader", 0x1CB6A88 }, { "bandvagn", 0x1CB6AB0 }, { "truck", 0x1CB6AD8 },
    { "hauler", 0x1CB6B00 }, { "dirtbike", 0x1CB6B28 }, { "excavator", 0x1CB6B50 }, { "snowmobile", 0x1CB6B78 },
    { "hooklift", 0x1CB6BA0 }, { "large_loader", 0x1CB6BC8 }, { "feeder", 0x1CB6BF0 }, { "compactor", 0x1CB6C18 },
};
const Cls* FindClass(const std::string& c) {
    for (auto& k : kClasses) if (c == k.name) return &k;
    return nullptr;
}
// the excavator's tools: the attachment spec loader 0xEA8DA0 keeps each one's spec in the world (a shared_ptr at
// this offset) and reads it from machines/<tool>.toml
struct Tool { const char* name; std::uint32_t slot; };
const Tool kTools[] = { { "planing_bucket", 0x11EB8 }, { "rock_bucket", 0x11EC8 }, { "breaker", 0x11ED8 }, { "rock_claw", 0x11EE8 } };
const Tool* FindTool(const std::string& c) {
    for (auto& k : kTools) if (c == k.name) return &k;
    return nullptr;
}

// ---- the places changed: function starts, the bytes moved to the trampoline (no jumps, calls or rip-relative
// addressing in them: tools/my_xref.py checked), and the bytes they must be
struct Target { const char* what; std::uint32_t rva; int stolen; const char* hex; };
const Target kCatalog = { "catalog", 0x4C2D50, 16,
    "4157415641554154555756534883ec580fb6055918a4014889cb84c07432488b156b18a401488b056c18a4014829d048891348c1f805488943084889d84883c4" };
const Target kResolve = { "resolve", 0xE87980, 14,
    "4883ec28488b51084889c84885d274504883fa05745a4883fa0d0f84a80000004883fa08747a4883fa060f8400010000" };
constexpr int kSpecs = 11;
const Target kSpec[kSpecs] = {
    { "spec feeder", 0x19EDC20, 19, "4157415641554154555756534881ec780b0000" },
    { "spec hauler", 0x19EE620, 19, "4157415641554154555756534881ec180a0000" },
    { "spec loaders", 0x19EEFE0, 14, "4157b8f813000041564155415455" },
    { "spec bandvagn", 0x19EFBB0, 19, "4157415641554154555756534881ecb8090000" },
    { "spec dirtbike", 0x19F0500, 19, "4157415641554154555756534881ec88070000" },
    { "spec hooklift", 0x19F0D60, 19, "4157415641554154555756534881ec680a0000" },
    { "spec compactor", 0x19F17E0, 19, "4157415641554154555756534881ecd8080000" },
    { "spec excavator", 0x19F1FB0, 14, "4157b81816000041564155415455" },
    { "spec snowmobile", 0x19F2D20, 19, "4157415641554154555756534881ecc8050000" },
    { "spec dozer", 0x19F3410, 19, "4157415641554154555756534881ece8090000" },
    { "spec truck", 0x19F3BE0, 19, "4157415641554154555756534881ec68090000" },
};
constexpr std::uint32_t kCatVec = 0x1F045E0;            // the catalog: std::vector<CatRow> begin / end / capacity
constexpr std::uint32_t kNew = 0x1B95D40;               // operator new(size)
constexpr std::uint32_t kDelete = 0x1B95CE0;            // operator delete(p, size)
const char* const kNewHex = "534883ec20b8010000004885";
const char* const kDeleteHex = "e9dbffffff";

bool BytesAre(std::uint32_t rva, const char* hex) {
    for (std::size_t i = 0; hex[2 * i] && hex[2 * i + 1]; i++) {
        unsigned v = 0;
        sscanf_s(hex + 2 * i, "%2x", &v);
        if (g_ib[rva + i] != (std::uint8_t)v) return false;
    }
    return true;
}

// ---- detours: the function's first bytes go to a trampoline that jumps back after them; the function's start
// jumps to the hook. 14-byte absolute jumps, so the hook and trampoline can be anywhere.
std::uint8_t* g_page = nullptr;
std::size_t g_pageUsed = 0;
void AbsJmp(std::uint8_t* at, const void* to) {
    at[0] = 0xFF; at[1] = 0x25; std::memset(at + 2, 0, 4);
    std::uint64_t a = (std::uint64_t)to; std::memcpy(at + 6, &a, 8);
}
void* Detour(const Target& t, void* hook) {
    if (!g_page) {
        g_page = (std::uint8_t*)VirtualAlloc(nullptr, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        if (!g_page) return nullptr;
        std::memset(g_page, 0xCC, 0x1000);
    }
    if (g_pageUsed + 64 > 0x1000) return nullptr;
    std::uint8_t* fn = g_ib + t.rva;
    std::uint8_t* tr = g_page + g_pageUsed;
    g_pageUsed += 64;
    std::memcpy(tr, fn, t.stolen);
    AbsJmp(tr + t.stolen, fn + t.stolen);
    DWORD old = 0;
    if (!VirtualProtect(fn, t.stolen, PAGE_EXECUTE_READWRITE, &old)) return nullptr;
    AbsJmp(fn, hook);
    for (int i = 14; i < t.stolen; i++) fn[i] = 0x90;
    VirtualProtect(fn, t.stolen, old, &old);
    FlushInstructionCache(GetCurrentProcess(), fn, t.stolen);
    ml::LoaderWrote(fn, t.stolen);
    return tr;
}

// ---- the game's std::string (libstdc++): pointer, length
struct GStr { const char* p; std::uint64_t n; };

// the name a roster row or a class lookup carries, copied out safely ("" when it cannot be read)
bool ReadName(const GStr* s, char* out, std::size_t cap) {
    __try {
        if (!s || !s->p || s->n == 0 || s->n >= cap) return false;
        std::memcpy(out, s->p, (std::size_t)s->n);
        out[s->n] = 0;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
const Row* FindRow(const char* n) {
    for (auto& r : g_rows) if (r.ok && r.name == n) return &r;
    return nullptr;
}

std::set<std::string> g_said;                             // log lines said once
SRWLOCK g_lock = SRWLOCK_INIT;
void Once(const std::string& key, const char* fmt, const char* a, const char* b, const void* p = nullptr) {
    AcquireSRWLockExclusive(&g_lock);
    bool first = g_said.insert(key).second;
    ReleaseSRWLockExclusive(&g_lock);
    if (first) Log(fmt, a, b, p);
}

// ---- resolve: a catalog row's name (or <row>_<number>) is its class
using ResolveFn = const void* (*)(const GStr*);
ResolveFn g_resolve = nullptr;
const void* HkResolve(const GStr* s) {
    char n[96];
    if (ReadName(s, n, sizeof n)) {
        const Row* r = FindRow(n);
        if (!r) {                                         // <row>_<digits>
            char* u = std::strrchr(n, '_');
            if (u && u[1] && std::strspn(u + 1, "0123456789") == std::strlen(u + 1)) { *u = 0; r = FindRow(n); }
        }
        if (r && !r->att) {
            const Cls* c = FindClass(r->cls);
            Once("resolve " + r->name, "mycat: resolve %s -> %s", r->name.c_str(), r->cls.c_str());
            return g_ib + c->desc;
        }
    }
    return g_resolve(s);
}

// ---- spec: a catalog row's spec is machines/<row>.toml in a cache of its own (per world)
using SpecFn = void* (*)(void* out, std::uintptr_t world, void* cache, const char* cls, std::uintptr_t row, void* parse);
SpecFn g_spec[kSpecs] = {};
std::map<std::pair<std::uintptr_t, const Row*>, void*> g_cache;
void* CacheFor(std::uintptr_t world, const Row* r) {
    AcquireSRWLockExclusive(&g_lock);
    void*& c = g_cache[{ world, r }];
    if (!c) c = new std::uint8_t[16]();                  // a std::shared_ptr<Spec>, empty: the game fills it
    void* got = c;
    ReleaseSRWLockExclusive(&g_lock);
    return got;
}
template <int I>
void* HkSpec(void* out, std::uintptr_t world, void* cache, const char* cls, std::uintptr_t row, void* parse) {
    char n[96];
    if (row && cls && ReadName((const GStr*)row, n, sizeof n)) {
        const Row* r = FindRow(n);
        if (r && !r->att && r->cls == cls) {
            void* c = CacheFor(world, r);
            Once("spec " + r->name, "mycat: spec %s (class %s, cache %p)", r->name.c_str(), r->cls.c_str(), c);
            void* got = g_spec[I](out, world, c, r->name.c_str(), row, parse);
            if (out) mytune::OnSpec(world, r->name.c_str(), *(void**)out);   // shared_ptr<Spec>: the object first
            return got;
        }
    }
    void* got = g_spec[I](out, world, cache, cls, row, parse);
    if (out && cls) mytune::OnSpec(world, cls, *(void**)out);
    return got;
}
template <int... I> struct Hooks { static inline void* const fn[] = { (void*)&HkSpec<I>... }; };
using SpecHooks = Hooks<0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10>;

// ---- catalog: the game builds it once (its 35 rows, then its mods' items); the rows go on after those
struct Span { std::uint8_t* p; std::uint64_t n; };
struct Vec { std::uint8_t *b, *e, *c; };
struct CatRow { const char* name; const char* display; const char* lower; std::uint64_t type; };
using CatalogFn = Span* (*)(Span*);
CatalogFn g_catalog = nullptr;
volatile LONG g_catDone = 0;
void Extend() {
    auto* v = (Vec*)(g_ib + kCatVec);
    auto New = (void* (*)(std::size_t))(g_ib + kNew);
    auto Delete = (void (*)(void*, std::size_t))(g_ib + kDelete);
    const std::size_t n = (std::size_t)(v->e - v->b) / sizeof(CatRow);
    std::set<std::string> have;
    for (std::size_t i = 0; i < n; i++) if (auto nm = ((CatRow*)v->b)[i].name) have.insert(nm);
    std::size_t k = 0;
    for (auto& r : g_rows) if (r.ok && !have.count(r.name)) k++;
    if (!k) return;
    auto* nb = (std::uint8_t*)New((n + k) * sizeof(CatRow));
    if (!nb) { Log("mycat: no memory for the catalog rows"); return; }
    if (n) std::memcpy(nb, v->b, n * sizeof(CatRow));
    auto* row = (CatRow*)nb + n;
    for (auto& r : g_rows) {
        if (!r.ok) continue;
        if (have.count(r.name)) { Log("mycat: %s is in the catalog already (a mod item of that id?): not added again", r.name.c_str()); continue; }
        *row++ = { r.name.c_str(), r.display.c_str(), r.lower.c_str(), r.att ? 0x101ull : 0x100ull };   // a machine / an attachment
        Log("mycat: catalog row %zu: %s \"%s\" (%s, mod %s)", (std::size_t)(row - (CatRow*)nb) - 1, r.name.c_str(),
            r.display.c_str(), r.cls.c_str(), r.mod.c_str());
    }
    std::uint8_t* old = v->b; std::size_t oldCap = (std::size_t)(v->c - v->b);
    v->b = nb; v->e = nb + (n + k) * sizeof(CatRow); v->c = v->e;
    if (old) Delete(old, oldCap);
}
Span* HkCatalog(Span* out) {
    Span* r = g_catalog(out);
    if (InterlockedCompareExchange(&g_catDone, 1, 0) == 0) {
        __try { Extend(); } __except (EXCEPTION_EXECUTE_HANDLER) { Log("mycat: adding the catalog rows failed"); }
        auto* v = (Vec*)(g_ib + kCatVec);
        out->p = v->b; out->n = (std::uint64_t)(v->e - v->b) / sizeof(CatRow);
    }
    return r;
}

// ---- save load: a saved machine with a name of its own is kept only if a mod item of the game's has that name
// (0x1028E10 calls the item lookup 0x3DA670 at 0x1029CC2, and leaves the machine out when it finds none). Only that
// one call is changed: a catalog row's name finds an item of no mod, and the load goes on as for any machine (the
// item is only read for its mod's name, +0x20 pointer / +0x28 length).
constexpr std::uint32_t kSaveCall = 0x1029CC2;            // call 0x3DA670 in the save loader
const char* const kSaveCallHex = "e8a9093bff4989c6";      // call rel32; mov r14, rax
constexpr std::uint32_t kItemFind = 0x3DA670;
const char* const kItemFindHex = "555756534883ec28488b6920488b5918";
using ItemFindFn = const void* (*)(void* registry, const GStr* name);
alignas(16) std::uint8_t g_noModItem[0x70] = {};
const char g_empty[1] = "";
const void* HkSaveItem(void* registry, const GStr* name) {
    const void* it = ((ItemFindFn)(g_ib + kItemFind))(registry, name);
    if (it) return it;
    char n[96];
    if (ReadName(name, n, sizeof n)) {
        const Row* r = FindRow(n);
        if (!r) {
            char* u = std::strrchr(n, '_');
            if (u && u[1] && std::strspn(u + 1, "0123456789") == std::strlen(u + 1)) { *u = 0; r = FindRow(n); }
        }
        if (r) {
            Once("save " + r->name, "mycat: save: %s kept (%s from mod %s)", n, r->name.c_str(), r->mod.c_str());
            return g_noModItem;
        }
    }
    return nullptr;
}
// a 14-byte jump within 2 GB of the game, for a rel32 call to reach the hook
void* NearStub(void* to) {
    SYSTEM_INFO si; GetSystemInfo(&si);
    const std::uintptr_t gran = si.dwAllocationGranularity;
    const std::uintptr_t base = (std::uintptr_t)g_ib;
    for (std::uintptr_t a = (base - 0x10000000) & ~(gran - 1); a > base - 0x70000000; a -= gran) {
        auto* p = (std::uint8_t*)VirtualAlloc((void*)a, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        if (!p) continue;
        std::memset(p, 0xCC, 0x1000);
        AbsJmp(p, to);
        return p;
    }
    return nullptr;
}
bool HookSaveCall() {
    std::uint8_t* call = g_ib + kSaveCall;
    void* stub = NearStub((void*)&HkSaveItem);
    if (!stub) return false;
    const std::int64_t rel = (std::int64_t)((std::uint8_t*)stub - (call + 5));
    if (rel < INT32_MIN || rel > INT32_MAX) return false;
    const std::int32_t r32 = (std::int32_t)rel;
    DWORD old = 0;
    if (!VirtualProtect(call, 5, PAGE_EXECUTE_READWRITE, &old)) return false;
    std::memcpy(call + 1, &r32, 4);
    VirtualProtect(call, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), call, 5);
    ml::LoaderWrote(call, 5);
    return true;
}

// ---- attachments: a catalog attachment is one of the excavator's tools (its class) with a spec file of its own.
// The station catalog says it is an attachment (type 0x101), so the spawn builds it with the tool factory.
const Target kFits = { "fits", 0xC831E0, 14, "4883ec58488b014c8b02488b4908" };
const Target kFactory = { "tool factory", 0xED6B40, 19, "415741564155415455575653" "4881ec18020000" };
const Target kToolSpec = { "tool spec", 0xEA8DA0, 14, "4157b8e815000041564155415455" };
struct SV { std::uint64_t n; const char* p; };          // the game's string_view: length, then pointer
struct GS { const char* p; std::uint64_t n; char buf[16]; };   // a std::string the game only reads

bool ReadSV(const SV* s, char* out, std::size_t cap) {
    __try {
        if (!s || !s->p || s->n == 0 || s->n >= cap) return false;
        std::memcpy(out, s->p, (std::size_t)s->n);
        out[s->n] = 0;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
const Row* FindAny(char* n, bool att) {                   // a row of that sort by its name or <name>_<digits>
    const Row* r = FindRow(n);
    if (!r) {
        char* u = std::strrchr(n, '_');
        if (u && u[1] && std::strspn(u + 1, "0123456789") == std::strlen(u + 1)) { char c = *u; *u = 0; r = FindRow(n); *u = c; }
    }
    return r && r->att == att ? r : nullptr;
}
bool ModHasMachines(const std::string& mod) {
    for (auto& r : g_rows) if (r.ok && !r.att && r.mod == mod) return true;
    return false;
}

// fits(tool, machine): does that tool hang on that machine. A catalog row stands for its class; a mod's own tools
// fit only that mod's machines when it has any (the CAT_395's buckets are for the CAT_395).
using FitsFn = bool (*)(const SV*, const SV*);
FitsFn g_fits = nullptr;
bool HkFits(const SV* tool, const SV* machine) {
    char tn[96], mn[96];
    const Row* t = ReadSV(tool, tn, sizeof tn) ? FindAny(tn, true) : nullptr;
    const Row* m = ReadSV(machine, mn, sizeof mn) ? FindAny(mn, false) : nullptr;
    if (!t && !m) return g_fits(tool, machine);
    if (t && ModHasMachines(t->mod) && !(m && m->mod == t->mod)) return false;
    SV ts = t ? SV{ t->cls.size(), t->cls.c_str() } : *tool;
    SV ms = m ? SV{ m->cls.size(), m->cls.c_str() } : *machine;
    const bool r = g_fits(&ts, &ms);
    if (t) Once("fits " + t->name + "/" + mn, "mycat: %s on %s: %s", t->name.c_str(), mn, r ? "fits" : "does not fit");
    return r;
}

// the tool spec loader, (out, world, const std::string& tool, machine): a catalog attachment gets its own spec, in
// a cache of its own swapped into the world's slot for its class, read from its own file (Redirect)
thread_local const Row* t_tool = nullptr;                 // the catalog attachment the factory is building
thread_local const char* t_from = nullptr;                // a file read now that is read from another
thread_local const char* t_to = nullptr;
using ToolSpecFn = void* (*)(void* out, std::uintptr_t world, const GStr* tool, void* a4, void* a5, void* a6);
ToolSpecFn g_toolSpec = nullptr;
void* HkToolSpec(void* out, std::uintptr_t world, const GStr* tool, void* a4, void* a5, void* a6) {
    char n[96];
    const Row* r = nullptr;
    if (ReadName(tool, n, sizeof n)) {
        if (t_tool && t_tool->cls == n) r = t_tool;      // the factory, with the class's name
        else r = FindAny(n, true);                        // asked by the row's own name
    }
    if (!r) return g_toolSpec(out, world, tool, a4, a5, a6);
    const Tool* k = FindTool(r->cls);
    GS cls{}; cls.p = r->cls.c_str(); cls.n = r->cls.size();
    auto* slot = (std::uint64_t*)(world + k->slot);
    auto* mine = (std::uint64_t*)CacheFor(world, r);
    std::uint64_t keep[2] = { slot[0], slot[1] };
    slot[0] = mine[0]; slot[1] = mine[1];
    char from[64];
    snprintf(from, sizeof from, "machines/%s.toml", r->cls.c_str());
    t_from = from; t_to = r->spec.c_str();
    void* got = g_toolSpec(out, world, (const GStr*)&cls, a4, a5, a6);
    t_from = t_to = nullptr;
    mine[0] = slot[0]; mine[1] = slot[1];
    slot[0] = keep[0]; slot[1] = keep[1];
    Once("tool spec " + r->name, "mycat: tool spec %s (%s from %s)", r->name.c_str(), r->cls.c_str(), r->spec.c_str());
    return got;
}

// the tool factory, (world, const std::string& tool, name, ...): a catalog attachment is built as its class
using FactoryFn = void* (*)(std::uintptr_t world, const GStr* tool, void* a3, void* a4, void* a5, void* a6);
FactoryFn g_factory = nullptr;
void* HkFactory(std::uintptr_t world, const GStr* tool, void* a3, void* a4, void* a5, void* a6) {
    char n[96];
    const Row* r = ReadName(tool, n, sizeof n) ? FindAny(n, true) : nullptr;
    if (!r) return g_factory(world, tool, a3, a4, a5, a6);
    GS cls{}; cls.p = r->cls.c_str(); cls.n = r->cls.size();
    const Row* was = t_tool;
    t_tool = r;
    void* got = g_factory(world, (const GStr*)&cls, a3, a4, a5, a6);
    t_tool = was;
    Once("tool " + r->name, "mycat: tool %s built as %s (%p)", r->name.c_str(), r->cls.c_str(), got);
    return got;
}

// the seat's tool machine (0xC83C10, world): the number of the machine you sit in when it takes attachments (its
// name is excavator, medium_loader or large_loader), else -1. The R key, the switch and its list ask it. A catalog
// machine's name reads as its class while it looks.
const Target kTakes = { "takes tools", 0xC83C10, 14, "555756534883ec288bb15c5b0100" };
using TakesFn = int (*)(std::uintptr_t world);
TakesFn g_takes = nullptr;
GStr* SeatName(std::uintptr_t world) {
    __try {
        const int i = *(const int*)(world + 0x15B5C);
        const auto* mb = *(std::uint8_t* const*)(world + 0x15770);
        const auto* me = *(std::uint8_t* const*)(world + 0x15778);
        auto* names = *(GStr* const* const*)(world + 0x15788);
        if (i >= 0 && (std::size_t)i < (std::size_t)(me - mb) / 8 && names) return names[i];
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return nullptr;
}
int HkTakes(std::uintptr_t world) {
    GStr* nm = SeatName(world);
    const Row* r = nullptr;
    char n[96];
    if (nm && ReadName(nm, n, sizeof n)) r = FindAny(n, false);
    if (!r) return g_takes(world);
    // the R key (its call at 0x88D880): a mod's tools come with its machine, so the wheel offers all of them
    if ((std::uint8_t*)_ReturnAddress() == g_ib + 0x88D885 && kit::bring::Owned(world, r->name.c_str()))
        for (auto& t : g_rows)
            if (t.ok && t.att && t.mod == r->mod && !kit::bring::Owned(world, t.name.c_str())) {
                const bool own = kit::bring::Own(world, t.name.c_str());
                Log("mycat: %s comes with %s: %s", t.name.c_str(), r->name.c_str(), own ? "yours now" : "could not be made yours");
            }
    const GStr keep = *nm;
    nm->p = r->cls.c_str(); nm->n = r->cls.size();
    const int got = g_takes(world);
    *nm = keep;
    Once("takes " + r->name, "mycat: %s takes tools as %s: %s", r->name.c_str(), r->cls.c_str(), got >= 0 ? "yes" : "no");
    return got;
}

bool ValidName(const std::string& s) {
    if (s.empty() || s.size() > 48 || !(s[0] >= 'a' && s[0] <= 'z')) return false;
    for (char c : s) if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return false;
    return true;
}
std::string LowerStr(std::string s) { for (auto& c : s) c = (char)tolower((unsigned char)c); return s; }

}  // namespace

bool Add(const std::string& mod, const std::string& name, const std::string& display, const std::string& cls,
         const std::string& kind, const std::string& type, LogFn log) {
    Log = log;
    const bool att = type == "attachment";
    if (type != "machine" && !att) {
        log("mycat: %s: catalog row %s is type \"%s\": only machines and attachments are supported, not added", mod.c_str(), name.c_str(), type.c_str());
        return false;
    }
    if (att && !FindTool(cls)) { log("mycat: %s: attachment %s has class \"%s\": an excavator tool (planing_bucket, rock_bucket, breaker, rock_claw) is needed: not added", mod.c_str(), name.c_str(), cls.c_str()); return false; }
    if (!ValidName(name)) { log("mycat: %s: catalog row name \"%s\" must be a-z 0-9 _ starting with a letter: not added", mod.c_str(), name.c_str()); return false; }
    if (!att && !FindClass(cls)) { log("mycat: %s: catalog row %s has class \"%s\", which is no machine class of the game: not added", mod.c_str(), name.c_str(), cls.c_str()); return false; }
    if (FindClass(name) || FindTool(name)) { log("mycat: %s: catalog row %s has a stock class's name: not added", mod.c_str(), name.c_str()); return false; }
    for (auto& r : g_rows) if (r.name == name) { log("mycat: %s: catalog row %s is %s's already: not added", mod.c_str(), name.c_str(), r.mod.c_str()); return false; }
    Row r;
    r.mod = mod; r.name = name; r.cls = cls; r.kind = kind.empty() ? name : kind; r.att = att;
    r.display = display.empty() ? name : display;
    r.lower = LowerStr(r.display);
    g_rows.push_back(r);
    log("mycat: %s: catalog %s %s (class %s, \"%s\")", mod.c_str(), att ? "attachment" : "machine", name.c_str(), cls.c_str(), r.display.c_str());
    return true;
}

void AddAliases(std::map<std::string, std::string>& over, LogFn log) {
    Log = log;
    for (auto& r : g_rows) {
        const std::string mine = "machines/" + r.name + ".toml";
        const std::string spec = "machines/" + LowerStr(r.cls + "_" + r.kind) + ".toml";
        if (r.att) {                                      // read in place of machines/<class>.toml (Redirect)
            r.spec = over.count(mine) ? mine : spec;
            if (!over.count(r.spec)) {
                log("mycat: %s: attachment %s has no spec file (%s or %s in the mod): not added", r.mod.c_str(),
                    r.name.c_str(), mine.c_str(), spec.c_str());
                r.ok = false;
            } else log("mycat: attachment %s reads %s for machines/%s.toml", r.name.c_str(), r.spec.c_str(), r.cls.c_str());
            continue;
        }
        if (over.count(mine)) continue;                   // the mod has machines/<row>.toml itself
        auto it = over.find(spec);
        if (it == over.end()) {
            log("mycat: %s: catalog machine %s has no spec file (%s or %s in the mod): not added", r.mod.c_str(),
                r.name.c_str(), mine.c_str(), spec.c_str());
            r.ok = false;
            continue;
        }
        over[mine] = it->second;
        log("mycat: %s reads %s", mine.c_str(), spec.c_str());
    }
}

bool Redirect(std::string& rel) {
    if (!t_from || rel != t_from) return false;
    rel = t_to;
    return true;
}

std::size_t Count() {
    std::size_t n = 0;
    for (auto& r : g_rows) if (r.ok) n++;
    return n;
}
std::vector<MachineRow> Machines() {
    std::vector<MachineRow> v;
    for (auto& r : g_rows) if (r.ok && !r.att) v.push_back({ r.name, r.display, r.cls });
    return v;
}

bool Install(std::uint8_t* ib, const std::string& gameId, LogFn log) {
    Log = log; g_ib = ib;
    if (!Count()) return false;
    if (gameId != "5c25db8fe242") {
        log("mycat: game %s is not 5c25db8fe242: the %zu catalog machine(s) are not added", gameId.c_str(), Count());
        return false;
    }
    // every byte checked before anything is changed
    std::string bad;
    auto check = [&](const Target& t) { if (!BytesAre(t.rva, t.hex)) bad += std::string(bad.empty() ? "" : ", ") + t.what; };
    check(kCatalog); check(kResolve); check(kFits); check(kFactory); check(kToolSpec); check(kTakes);
    for (auto& t : kSpec) check(t);
    if (!BytesAre(kNew, kNewHex)) bad += ", new";
    if (!BytesAre(kDelete, kDeleteHex)) bad += ", delete";
    if (!BytesAre(kSaveCall, kSaveCallHex)) bad += ", save call";
    if (!BytesAre(kItemFind, kItemFindHex)) bad += ", item lookup";
    for (auto& c : kClasses) {
        const char* p = *(const char* const*)(ib + c.desc);
        if (!p || std::strcmp(p, c.name)) bad += std::string(", class ") + c.name;
    }
    if (!bad.empty()) { log("mycat: the game's code is not what was expected (%s): no catalog machines", bad.c_str()); return false; }

    g_catalog = (CatalogFn)Detour(kCatalog, (void*)&HkCatalog);
    g_resolve = (ResolveFn)Detour(kResolve, (void*)&HkResolve);
    int specs = 0;
    for (int i = 0; i < kSpecs; i++)
        if ((g_spec[i] = (SpecFn)Detour(kSpec[i], SpecHooks::fn[i]))) specs++;
    *(const char**)(g_noModItem + 0x20) = g_empty;        // the item's mod: none
    g_fits = (FitsFn)Detour(kFits, (void*)&HkFits);
    g_factory = (FactoryFn)Detour(kFactory, (void*)&HkFactory);
    g_toolSpec = (ToolSpecFn)Detour(kToolSpec, (void*)&HkToolSpec);
    g_takes = (TakesFn)Detour(kTakes, (void*)&HkTakes);
    const bool tools = g_fits && g_factory && g_toolSpec && g_takes;
    const bool saves = HookSaveCall();
    const bool ok = g_catalog && g_resolve && specs == kSpecs && saves && tools;
    log("mycat: catalog %s, resolve %s, %d of %d spec loaders, saves %s, tools %s: %zu catalog row(s) %s", g_catalog ? "on" : "OFF",
        g_resolve ? "on" : "OFF", specs, kSpecs, saves ? "on" : "OFF", tools ? "on" : "OFF", Count(), ok ? "added" : "NOT all hooked");
    return ok;
}

}  // namespace mycat
