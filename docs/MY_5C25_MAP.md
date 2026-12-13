# Dirt Town 0.2.0 (5c25db8fe242) function map: my-loader

Exe SHA256 `669f09a3627b38e7ca06119b6f39a6220142ea0dd7d417cf2765d531291c73e1`, image base
0x140000000, 31,192 functions in .pdata. RVAs below are function starts.

Sources: the hook RVAs the cat pack's private loader logs on this exe (`compat-loader.log`,
"hook N at ..."), labelled by the game's own log strings in each function
(`python -I tools/my_xref.py <exe> fn <rva>`). The job names are mine, from those strings. They
still need disassembly to confirm arguments before any hook is written.

| # | RVA | Game strings in the function | Job (my reading) |
|---|---|---|---|
| 1 | 0xE87980 | `no machine class called '%s'` | class lookup by name: **resolve** row -> class |
| 2-c | 0x19EDC20, 0x19EE620, 0x19EEFE0, 0x19EFBB0, 0x19F0500, 0x19F0D60, 0x19F17E0, 0x19F1FB0, 0x19F2D20, 0x19F3410, 0x19F3BE0 | `%s names its own file '%s': every %s shares the first table's spec`, `machines/`, `.toml`, `names its own drive ... rimpull, power and top_speed` | the 11 per-class **spec loaders** (one per machine class): where a row's own spec file must be read |
| d | 0xFDAC40 | `this machine cannot be spawned`, `this site has no numbers left for another machine`, `this site has no room for another bed` | **spawn** check / entry |
| e | 0xC74CF0 | (none) | ? |
| f | 0x4C2D50 | `station: lists mod item '%s' as a vehicle` | forward-station vehicle list: **catalog** / shop rows |
| 10 | 0x1028E10 | `save: %s left out, its item '%s' is mod '%s''s ...`, `save: no machine for %s` | **save** writer (40 KB function) |
| 11 | 0x44D550 | (none) | ? |
| 12 | 0x35B6D0 | (none, 113 bytes, no calls) | small getter (?) |
| 13 | 0x2D2260 | `hooklift: the lock %s, the arm home` | hooklift update (not needed for my machines) |
| 14 | 0xEB1010 | `machines/medium_loader.toml` | loader tool spec |
| 15 | 0xEB1E60 | `mod: %s left out, no loaded mod has the item '%s'`, `attachment = "%s" is a mod's item that does not hang on its bracket` | **load**: machines from a save / site file |
| 16 | 0xE9EE90 | `loader_planing_bucket`, `machines/large_loader.toml` | loader attachment specs |
| 17 | 0xFEB980 | `spawn: %s at (%.2f, %.2f) yaw %.0f, machine %zu%s%s`, `tiltrotator`, `its bucket pinned` | **build/spawn** a machine (13 KB) |
| 18 | 0xED6B40 | `rock_bucket`, `excavator_bucket`, `breaker`, `rock_claw` | excavator **implement factory** |
| 19 | 0xEA8DA0 | `machines/breaker.toml`, `machines/excavator.toml`, `machines/rock_claw.toml` | excavator **implement specs** |
| 1a | 0xFEAF10 | `putting a machine in number %zu of %zu` | **put** machine in roster slot |
| 1b | 0xC0A3C0 | `vector::_M_range_insert` | ? (list build) |
| 1c | 0xC812A0 | `no machine has number %zu of %zu` | roster lookup |
| 1d | 0xFF9960 | `brought: %s %s as machine %zu not built here: a mod's item this game has not loaded` | **network build** (multiplayer: host's machine built on a client) |
| 1e | 0x12C6DD0 | (none) | ? (UI; near 0x12C0CC0) |
| 1f | 0xC92120 | `this site has its 20 spawned machines`, `yours is on the site already` | **available** (can this row be delivered) |
| 20 | 0xC99690 | `put down: %s at (%.1f, %.1f)` | put down / bring |
| 21 | 0xC8F0B0 | `no machine has number` | roster lookup |
| 22 | 0xC83C10 | (none) | ? |
| 23 | 0xC831E0 | `large_loader`, `jib`, `medium_loader`, `forks` | tool kinds by machine |
| 24 | 0x3DA670 | (none, 126 bytes) | small (draw?) |
| 25 | 0xC435D0 | (none) | ? |
| 26 | 0xC9E5A0 | `no machine has number` | roster |
| 27 | 0xCE9B70 | `sit in a machine that takes attachments`, `none of yours fits this machine` | **R menu**: tool list / compatible |
| 28 | 0xCE7B20 | `switch: %s picked for player %d`, `switch: %s brought beside %s` | **R menu**: tool swap |
| 29 | 0xC90C30 | `no machine has number` | roster |
| 2a | 0xC8A0B0 | `no machine has number` | roster |
| 0 | 0x12C0CC0 | `basic_string::_M_replace` | ? (UI text) |

## Confirmed by disassembly (2026-12-12)

**Class lookup 0xE87980** `const ClassDesc* (const std::string* name)` (libstdc++ string: ptr +0,
length +8). It compares the exact name against 12 classes and stops the game with
`no machine class called '%s'` (fatal 0x19798A0) otherwise. Called from spawn 0xFEB980 (at
0xFED928) and the site editor 0xEF3F20 (at 0xEFD29C). **Resolve hook:** a catalog row name
returns its class's descriptor.

**Class descriptors** in .rdata, 0x28 bytes: `{ const char* name; fn create; 0; fn build; 0 }`

| class | desc | create | build | spec loader |
|---|---|---|---|---|
| dozer | 0x1CB6A60 | 0xEB4E40 | 0xEBAC90 | 0x19F3410 |
| medium_loader | 0x1CB6A88 | 0xEB6760 | 0xEC48A0 | 0x19EEFE0 (via 0xEB5A70/0xEC3650) |
| bandvagn | 0x1CB6AB0 | 0xED9080 | 0xEBDC00 | 0x19EFBB0 |
| truck | 0x1CB6AD8 | 0xEB67C0 | 0xEBE120 | 0x19F3BE0 |
| hauler | 0x1CB6B00 | 0xED7FC0 | 0xEBF4F0 | 0x19EE620 |
| dirtbike | 0x1CB6B28 | 0xEB6FB0 | 0xEBF6B0 | 0x19F0500 |
| excavator | 0x1CB6B50 | 0xF12680 | 0xEC0B40 | 0x19F1FB0 |
| snowmobile | 0x1CB6B78 | 0xEB9A00 | 0xEC1660 | 0x19F2D20 |
| hooklift | 0x1CB6BA0 | 0xEBA170 | 0xEC24C0 | 0x19F0D60 |
| large_loader | 0x1CB6BC8 | 0xEB6790 | 0xEC4980 | 0x19EEFE0 |
| feeder | 0x1CB6BF0 | 0xEB8180 | 0xEC14A0 | 0x19EDC20 |
| compactor | 0x1CB6C18 | 0xEB7890 | 0xEC12E0 | 0x19F17E0 |

**Spec loader** (dozer 0x19F3410; the other 10 have the same shape):
`Spec* load(shared_ptr<Spec>* out, World* w, shared_ptr<Spec>* cache, const char* class,
Row* row /*stack +0x28*/, ParseFn parse /*stack +0x30*/)`
- Looks the class up in the world's machine rows (`w+0x7D98`, via 0x5D2100); the first row is the
  "first table".
- One spec per class per world: once `*cache` is set it is returned for every row. A later row
  whose file (`row+0x50/+0x58`, std::string) or drive figures (`row+0x38..+0x48` floats) differ
  is fatal: `%s names its own file '%s': every %s shares the first table's spec` (at 0x19F35F4).
- Cold load: path `"machines/" + class + ".toml"`, read by 0xE6F1D0 with the first row, then
  `parse`, then a 0x940-byte spec object (vtable 0x1DD06B0) goes into `*cache` (dozer cache is at
  `w+0x15890`, from build 0xEBACCF).

**Machine roster:** records at `w+0x7DA8` (begin) / `w+0x7DB0`, 0x248 bytes each; free numbers
at `w+0x157F0/+0x157F8` (taken by 0xFEB6F0 in spawn). Names are `<row>_<n>`
(`dozer_rmc_d11_44660812`, `hooklift_2`).

**Site machine rows** are parsed by 0x5E28A0 (`[name] kind = "..."`, `attachment`, `fill`).

## Hook strategy (dozers first)
1. **Resolve** at 0xE87980: catalog row names, and `<row>_<n>`, return the row's class descriptor.
2. **Spec**: wrap the class's spec loader. For a catalog row use a per-row cache and read
   `machines/<row>.toml` (3.0.0's file overrides already send that to `mods/<mod>/machines/`).
   Needs: how 0x5D2100 finds rows by name, and the Row layout, before writing it.
3. **List it**: the station list 0x4C2D50 and the F10 spawner (3.0.0 kit_spawner.cpp already runs
   on 5c25) show the catalog rows.
4. Then: spawn check 0xFDAC40, available 0xC92120, save 0x1028E10 / load 0xEB1E60, network
   0xFF9960, as testing shows what refuses a catalog row.

Notes
- The game has its own mod items ("station: lists mod item ... as a vehicle", "a mod's item this
  game has not loaded"). Catalog rows can probably reuse that path: list a catalog row as a mod
  item of its class.
- Next: disassemble 1, 2-c, d, f, 17, 1a, 1d, 1f to get argument layouts (rcx/rdx/r8/r9) and the
  roster/row structs, then write `src/build_5c25.h` with byte checks for each.
