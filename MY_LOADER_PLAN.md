# My Dirt Town loader: plan

Goal: my own `version.dll` for Dirt Town 0.2.0 (build `5c25db8fe242`, exe SHA256
`669f09a3627b38e7ca06119b6f39a6220142ea0dd7d417cf2765d531291c73e1`). It should load every
machine from the cat pack (D11, D9L, D5K2, CAT 745C, CAT 395 + buckets/breakers) and any new
machine I make, from `mods/<folder>/mod.toml` `[[catalog]]` rows, with no code change per machine.

Base: veilednet/DirtTownModLoader (MIT, this repo). Branch `my-loader`.
- v3.0.0 (main) runs on 5c25: file overrides, F10 spawner, code mods, kit hooks.
- v2.4.0 had catalog machines, but only for game 9b728dc85f75 (`git show v2.4.0:src/kit.cpp`,
  `kit_models.cpp`, `kit_stable.cpp`, `kit_excavator.cpp`, `kit_board.cpp`). Its addresses
  are 9b728 ones and must all be found again in the 5c25 exe.

## What has to work on 5c25 (by job)

These come from the jobs the old 2.4.0 code did, checked against the functions the cat pack's
private loader hooks on this build. Its log lists the 5c25 addresses it hooked:
`compat-loader.log`, "hook N at <rva>".

| Job | Old 2.4.0 code | Notes |
|---|---|---|
| Catalog rows: extra machine rows next to the stock ones | kit.cpp catalog, kit_stable.cpp | row lookups, owned list, "is this row on the site" |
| Resolve: `dozer_rmc_d11` -> class `dozer` | kit.cpp | name to class for spec/factory |
| Spec files: `machines/<row>.toml/.mesh/_rig.toml/.walk.toml` from the mod folder | mod_dirs.cpp (still in 3.0.0) | 3.0.0 already overrides files |
| Spawn / bring near me (F10) | kit_spawner.cpp, kit_bring.cpp (3.0.0 has 5c25 slots) | spawn by row name |
| Ownership: find mine, available, room on site, send back | kit.cpp kRowCalls | |
| Save restore: saved `dozer_rmc_d11_<id>` machines come back as themselves | kit_stable.cpp | otherwise they become stock or are dropped |
| Multiplayer: clients build the same machine | net | every player needs the same files |
| Excavator tools: buckets, breakers, R tool menu (CAT 395) | kit_excavator.cpp, kit_models.cpp | last; the hardest |
| Shop picture + display name | ui/machines/<row>.jpg | |

## Phases

1. **Build pipeline.** Visual Studio 2022 Build Tools (C++ workload), `build.bat` makes
   `build\version.dll`. Python `capstone` + `pefile` to read the game exe.
2. **Address map.** For every job above: find the 5c25 function (strings it uses, call
   pattern, the old 9b728 byte checks in v2.4.0) and record it in `src/build_5c25.h` with a
   byte check, so a game update turns the feature off instead of crashing.
3. **Dozers first.** D11 (red), D9L, D5K2: catalog + resolve + files + spawn + ownership +
   save restore. Test on a copied save in a fresh test site.
4. **Hauler.** CAT 745C.
5. **Excavator.** CAT 395 + its 4 buckets and 2 breakers + R tool menu.
6. **Multiplayer check** with a second PC.
7. **How-to** for adding my own machines (copy D11_Red style folder, `[[catalog]]` row).

## Safety rules while testing
- Keep the cat-pack `version.dll` backed up; swapping loaders is just swapping that file.
- Back up `%APPDATA%\Dirt Town\850019675\saves` before the first run of my loader: saves
  hold machines named after catalog rows (`dozer_rmc_d11_44660812`, ...).
- Test in a separate test site first.
