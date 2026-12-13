# Adding your own machines and tools (my loader)

This is how to add a machine or an excavator tool of your own to Dirt Town with **my loader** (the
`version.dll` built from this repo, branch `my-loader`). It is the same way the five cat-pack mods are added:
D11, CAT_D9L, CAT D5K2, cat_745c and CAT_395.

What you get for each one: it is listed in **F10** under "From mods", it spawns, drives and works like the game's
machine of its type, it is saved and loaded with the site, and (for tools) it is on the **R** wheel of its machine.

**Game version:** only Dirt Town 0.2.0 build `5c25db8fe242`. On any other build the loader leaves the game alone
and says so in its log (see [Checking it worked](#checking-it-worked)).

**Two kinds of machine mod.** Sections 1 to 7 are about **catalog mods** (`[[catalog]]` rows that borrow one of the
game's machine types). The other kind is a mod in **the game's own format**, with an `official\` folder, like the
Liebherr R 9350 from Nexus Mods: see [section 8](#8-mods-in-the-games-own-format-like-the-liebherr-r-9350). Both
kinds work side by side. Mods that change the game's settings instead of adding a machine, like Real Soil, are in
[section 9](#9-settings-mods-site-edits-like-real-soil).
The loader's own **My tuning** menu (Insert: power and speed of each machine, sand and gravel piles) is in
[section 10](#10-my-tuning-menu-power-speed-and-piles).

---

## 1. How it works, in one paragraph

Every machine you add is **one of the game's own machine types** (its *class*: a dozer, an excavator, a hauler...)
with **its own settings file** (its *spec*: the `.toml` with its power, size, model, paint and so on). The game
already knows how to drive a dozer; your mod tells it "this is a dozer, and here are its numbers and its model".
So you can make any new dozer, excavator, truck... but not a new *kind* of machine the game has no code for.

---

## 2. The folder

A mod is one folder in `Dirt Town\mods\`:

```
Dirt Town\
  dirttown.exe
  version.dll                     <- my loader
  mods\
    My_Dozer\                     <- your mod (any folder name)
      mod.toml                    <- what the mod adds (section 3)
      machines\
        dozer_my_dozer.toml       <- the spec (section 4)
        my_dozer.mesh             <- the 3D model
        my_dozer_rig.toml         <- how the model's parts move
        my_dozer.walk.toml        <- (optional) the surface you stand on
      ui\
        machines\
          dozer_my_dozer.jpg      <- (optional) picture, named after the row
      README.txt                  <- (optional) for you, like a docs\ folder: not given to the game
```

**Every file under the mod folder stands in for a game file at the same path.** `mods\My_Dozer\machines\my_dozer.mesh`
is what the game gets when it asks for `machines/my_dozer.mesh`. Two rules follow from that:

- **Use names nobody else uses.** All mods share one set of paths. If two mods both have `machines/body.mesh`, only
  one wins, and the log says `CONFLICT`. Start every file name with your machine's name.
- **Never give a file a game file's name** (`machines/dozer.toml`, `machines/excavator.mesh`...) unless you mean to
  change the game's own machine for everyone.

Names are not case sensitive (`CAT_D9L.mesh` and `cat_d9l.mesh` are the same file).

---

## 3. mod.toml

```toml
name = "My_Dozer"
version = "0.1.0"
author = "you"
description = "A dozer of my own."
needs = ["machines/dozer_my_dozer.toml", "machines/my_dozer.mesh", "machines/my_dozer_rig.toml"]

[[catalog]]
name = "dozer_my_dozer"
display = "My Dozer"
class = "dozer"
kind = "my_dozer"
type = "machine"
```

Top part:

| key | what it does |
|---|---|
| `name` | the mod's name in the log. Defaults to the folder name. |
| `version`, `author`, `description` | for you; shown in the log. |
| `needs` | files that must be in the folder. If one is missing the whole mod is skipped, with `kit mod <name>: skipped, missing ...` in the log. Optional but it saves confusion. |
| `enabled = false` | turns the mod off without deleting it. |
| `loader`, `game` | written by the cat-pack mods; my loader does not need them. |

One `[[catalog]]` block per machine or tool:

| key | what it does |
|---|---|
| `name` | the row's id. The game saves it, the F10 menu orders it, the R wheel lists it. **a-z, 0-9 and `_` only, starting with a letter, 48 characters at most**, not a game class name (`dozer`, `breaker`...), and not used by another mod. **Don't change it later**: saved sites know the machine by this name. |
| `display` | the name shown in F10 and on the R wheel. Any text. Defaults to `name`. |
| `class` | which of the game's types it is: see the tables below. |
| `kind` | the second half of the spec file's name (section 4). Defaults to `name`. |
| `type` | `"machine"` (the default) or `"attachment"`. |
| `price`, `tagline`, `voice` | written by the cat-pack mods; my loader does not use them yet. |

**Machine classes** (`type = "machine"`):

| class | the game's machine it works like |
|---|---|
| `dozer` | crawler dozer (D11, D9L, D5K2) |
| `excavator` | tracked excavator with a quick coupler (CAT 395) |
| `hauler` | articulated dump truck (745C) |
| `truck` | road truck |
| `hooklift` | hook-lift truck |
| `medium_loader` | wheel loader (medium) |
| `large_loader` | wheel loader (large) |
| `compactor` | roller |
| `feeder` | feeder |
| `bandvagn` | tracked carrier |
| `dirtbike` | dirt bike |
| `snowmobile` | snowmobile |

**Tool classes** (`type = "attachment"`). Only excavator tools so far:

| class | the game's tool it works like |
|---|---|
| `planing_bucket` | wide grading bucket (the CAT 395's buckets use this) |
| `rock_bucket` | rock bucket |
| `breaker` | hydraulic hammer (the CAT 395's H180 and H215) |
| `rock_claw` | rock claw |

---

## 4. The spec file

The loader looks for the spec in this order:

1. `machines/<name>.toml`, the row's own name, or
2. `machines/<class>_<kind>.toml`.

For the example above both are the same file, `machines/dozer_my_dozer.toml`. The cat-pack mods use the second
form: the 745C's row is `cat_745c` and its spec is `machines/hauler_cat_745c.toml`. If neither file is there, the
row is left out (`has no spec file` in the log).

**Start from the game's own spec** for that class and change it. Copy it out of the game with
[`tools/dt_files.py`](../tools/dt_files.py) (see [GAME_FILES.md](GAME_FILES.md)):

```
python tools\dt_files.py get machines/dozer.toml
```

or start from one of the cat-pack mods (the D11's `dozer_rmc_d11.toml` is a good dozer to copy).

The parts of a spec you will touch most (a dozer's names; other classes are similar):

```toml
[paint]                         # colours, 0..1 red, green, blue, per paint area of the model
hood = [0.88, 0.62, 0.1]        # (the D9L's; the names are the model's paint areas)

[drive]
power = 960000                  # the red D11's
...

[mesh]
file = "my_dozer.mesh"          # the model, a path from the game's machines/ folder
rig = "my_dozer_rig.toml"       # how its parts move
offset = [0.0, -1.15, 0.0]
```

A `[paint]` name the model has no paint area for colours nothing; the game's log says so
(`has no paint area ..., so its [paint] key colours nothing`).

`file` and `rig` are paths from the game's `machines/` folder, so a plain name finds the file in your mod's
`machines\`. The cat-pack mods also write `"../../mods/<mod>/machines/<file>"`; both work.

**A tool's spec** is the game's tool spec for that class with your model:

```toml
[mesh]
file = "my_bucket.mesh"

[bucket]
name = "my_bucket"
width = 3.0
mass = 1700.0
...
```

Copy `machines/planing_bucket.toml` (or `breaker.toml`, `rock_bucket.toml`, `rock_claw.toml`) from the game, or
one of the CAT_395's `planing_bucket_cat395_*.toml` / `breaker_cat395_*.toml`.

### Model files

- `.mesh` is the game's DIGM model format; `_rig.toml` names its moving parts. The easy way to a new machine is
  to **reuse a model you already have** under a new file name and change the spec (paint, power, arm angles), the
  way the red D11 was made.
- `.walk.toml` (the surface you stand on and dirt rests on) starts with `mesh_hash = "..."`, the FNV-1a 64 hash
  of the whole `.mesh` file. Change the mesh and the hash must be redone, or the game ignores it. **Note:** my
  loader does not load walk surfaces for catalog machines yet (the cat-pack loader didn't either), so you cannot
  stand on them for now.
- Write the `.toml` files with Windows line endings (CRLF), the way the game's own are.

---

## 5. Tools and the R wheel

- A tool row appears under **F10 → Attachments**. Spawn it near your excavator and pick it up with the quick
  coupler, or use the R wheel.
- **Which machines a tool fits:** a tool is checked as its class (a `planing_bucket` fits excavators). If the
  tool's mod also has machines, **its tools fit only that mod's machines**: the CAT_395's buckets fit the CAT_395,
  not the game's excavator. The game's own tools still fit your excavator.
- **The R wheel lists only tools you own** (that's the game's rule). When you press **R** sitting in a catalog
  machine you own, the loader makes all of **that mod's** tools yours on that site, so they are all on the wheel.
  Picking one brings it out of the depot and fits it.

---

## 6. Install and test

1. Put the folder in `Dirt Town\mods\`. Close the game first.
2. Start the game and open a **test site**, not your main save. (`tools\my_install.ps1` backs up your saves to
   `Downloads\cat pack\backups` each time it installs the loader; copy your saves yourself before testing a
   new mod.)
3. **F10** → Machines (or Attachments) → "From mods" → your row → Bring to me.
4. Drive it, save, go back to the main menu, load the site again, and check it is still there.
5. After changing a spec, **restart the game**: the game keeps a spec once it has read it.

### Checking it worked

Open `Dirt Town\mods\modloader.log`. Search for `mycat`. A working machine looks like this:

```
mycat: My_Dozer: catalog machine dozer_my_dozer (class dozer, "My Dozer")    <- the row was read
kit: My_Dozer: dozer_my_dozer made spawnable on every map (ship.toml)
mycat: catalog on, resolve on, 11 of 11 spec loaders, saves on, tools on: 12 catalog row(s) added
mycat: catalog row 40: dozer_my_dozer "My Dozer" (dozer, mod My_Dozer)       <- it is in F10
mycat: resolve dozer_my_dozer -> dozer                                       <- spawned as a dozer
mycat: spec dozer_my_dozer (class dozer, cache ...)                          <- with its own spec
override machines/dozer_my_dozer.toml -> ...\mods\My_Dozer\machines\dozer_my_dozer.toml (ok)
```

A tool adds `catalog attachment`, `attachment <name> reads <its spec>`, `tool spec ...`, `tool ... built as
<class>` and `<tool> on <machine>: fits`.

The game's own log, `%APPDATA%\Dirt Town\dirttown.log`, has `spawn:`, `save:`, `switch:` and `equip:` lines.

### When it doesn't work

| in `modloader.log` | what to do |
|---|---|
| no `mycat` line for your mod at all | `mod.toml` was not read: look for `kit mod <folder>: mod.toml not read` and the line it names. |
| `skipped, missing ...` | a file in `needs` is not in the folder (check the path and spelling). |
| `catalog row name "..." must be a-z 0-9 _` | rename the row: small letters, digits and `_`, starting with a letter. |
| `has class "...", which is no machine class of the game` | use a class from the machine table. |
| `an excavator tool (planing_bucket, rock_bucket, breaker, rock_claw) is needed` | a tool's class must be one of those four. |
| `type "...": only machines and attachments are supported` | `type` must be `"machine"` or `"attachment"`. |
| `has a stock class's name` | the row's `name` can't be `dozer`, `breaker`...: give it a name of its own. |
| `is <other mod>'s already` | two mods use the same row `name`. |
| `has no spec file (... or ... in the mod)` | the spec is not at either path in section 4. |
| `CONFLICT, <file> also comes from <mod>` | two mods have a file with the same path: rename yours. |
| `override ... (FAILED, the game's copy is used)` | the file is there but could not be read. |
| `game ... is not 5c25db8fe242` | the game updated: the loader needs its addresses redone for the new build. |
| `the game's code is not what was expected (...)` | same: a different game build. Nothing was changed. |
| in game: "Left out, its mod is not loaded" | the save has a machine whose mod is gone or whose row `name` changed. Put the mod back (the save keeps the record for the next save). |

---

## 7. Limits right now

- Only game build `5c25db8fe242`.
- Tools: excavator tools only (no wheel-loader buckets, forks or trailers yet).
- No walk surface on catalog machines.
- `price`, `tagline` and `voice` are not used.
- Multiplayer has not been tested.

---

## 8. Mods in the game's own format (like the Liebherr R 9350)

Dirt Town 0.2.0 loads machine mods itself, in its own format (**format 2**). Many mods on Nexus Mods are made this
way now. You can tell one by its **`official\` folder**. My loader needs no changes for them: it copies them to
where the game reads them. Installed this way on 2026-12-12, and each one loaded, was ordered, worked, saved and
loaded back with the site:

- the **Liebherr R 9350** (tracked mining excavator, by Mezzgo), which comes with an `official\` folder;
- the **Dee CAT Graders**: 140M, 160M and 16M style motor graders (wheels, articulated frame, moving blade, grade
  screen, walk surface), which come as bare folders. See
  [A mod without an official folder](#a-mod-without-an-official-folder-like-the-dee-cat-graders).
- the **627F Scraper** (twin-engine open-bowl scraper, by hedge, item id `scraper_627f`, added 2026-12-13), also a
  bare folder: installed the same way as `mods\Scraper627F\official\scraper_627f\`. Its own keys: K / I bowl,
  L / J apron, O / U ejector, N / M push-pull bail, `/` grade hold, 1 to 4 speed range (see its `README.txt`).
- the **Grave Digger 38 Rear Steer** (monster truck, by Cooper Mods, item id `gd_rearsteer`, added 2026-12-13), a bare
  folder made for a newer game build: its `[[road_drive]]` table does not exist in public 0.2.0 (the game would refuse
  it), so the copy in `mods\GraveDigger\official\gd_rearsteer\` is ported: `[[road_drive]]` became a `[[wheel_drive]]`
  (rimpull 48000 = 1100 N m x 3.6 x 10 / 0.82 m, top_speed 36), the engine got `power = 650000`, and the front axle
  got its own steering body (`front_frame`, joint `front_pivot`, `[[steer]] front_steering` on `steer.value`, axis
  pointing down so A still turns left), like its rear axle. The rig's `axle_f` follows that body (frame 2). Its
  `[wheels]` keys `longitudinal_friction`, `lateral_friction` and `slide_shear` are commented out: the public game
  refused the mod for them (dt_check does not know the `[wheels]` keys, the game's log does). Without the side
  friction of 0.5 the tyres gripped fully sideways and it tipped over, so `friction` is 0.6, the suspension a little
  firmer (1.5 Hz, damping 0.75) and the front steers at 40 deg/s. The
  download itself is untouched. Keys: W / S drive, A / D steer, L / K rear steer, Space brake.

### Which kind to use

| | catalog mod (sections 1-7) | game's own format (this section) |
|---|---|---|
| what a machine is | one of the game's 12 machine types with its own numbers | built from parts: `[[body]]` boxes, `[[joint]]` hinges, `[[ram]]`s, `[[track_pair]]`, `[[engine]]`, `[[control]]`... |
| tools / R wheel | yes (excavator tools) | no: one fixed tool, no attachments |
| where you get it | F10 → "From mods" | the forward station's **Vehicles** tab (and F10, which lists the station's machines) |
| behaviour | the game's code for that type | Luau scripts (`step`, `render`, `cab`) |
| sounds | the game's, for that type | the mod's own `.wav` files |
| walk surface | not yet | yes, if the mod has a `.walk.toml` |
| needs my loader | yes | no (the loader only copies it into place) |

So: a **new paint, more power or longer arms** on a machine the game already has → a catalog mod. A **machine
that is built differently** (a bigger excavator, other tracks, moving cab levers) → the game's format.

### The folder

```
Dirt Town\mods\
  liebherr_r9350\                         <- the mod (folder or .zip, any name)
    mod.toml                              <- outer file: a name = "..." line is enough
    official\
      liebherr_r9350\                     <- the game's own mod: files only, no subfolders
        mod.toml                          <- format = 2, id, name, author, version, [[item]] id / file
        liebherr_r9350.toml               <- the item file: bodies, joints, rams, tracks, engine, controls...
        liebherr_r9350.mesh               <- the model (16 MB at most)
        excavator_r9350_rig.toml          <- the rig
        liebherr_r9350.jpg                <- the station's picture, named after the item id
        *.luau                            <- scripts
        *.wav                             <- sounds
```

The inner `mod.toml`:

```toml
format = 2
id = "liebherr_r9350"
name = "Liebherr R 9350"
author = "Mezzgo"
version = 3                 # a whole number

[[item]]
id = "liebherr_r9350"
file = "liebherr_r9350.toml"
```

### Installing one

1. Close the game.
2. Put the mod in `Dirt Town\mods\`: the zip as it is, or the unzipped folder (the one holding `mod.toml` and
   `official\`). Don't put the `official\...` folder itself there.
3. Optional check: `python tools\dt_check.py "<that mod>\official\<id>"` prints `ok` or what is wrong.
4. Start the game. Game-format mods are read **only when the game starts**.
5. Load a site → forward station → **Vehicles** → the machine. It is free (the game gives mod machines no price).

What the loader does at start:

- copies each `official\<id>\` that has a `mod.toml` of the format the game reads into
  `%APPDATA%\Dirt Town\<your account number>\mods\<id>\`, with a `.modloader` note in it (the game ignores it);
- updates that copy when the mod changes, and takes it away when you remove or turn off the mod;
- never touches a folder of the same name that it didn't make (one you copied by hand);
- loads **nothing else** from that mod folder (no catalog rows, no file overrides). Put those in a second mod.

### A mod without an official folder (like the Dee CAT Graders)

Some mods are made only for the game, with no loader in mind. Their zip holds the game's mod folders as they are,
one per machine, each with its own `mod.toml` that says `format = 2`:

```
DeeCatGraders download\
  grader140m\   mod.toml  motorgrader_140m.toml  .mesh  .walk.toml  _rig.toml  .jpg  .luau  .wav
  grader160m\   ...
  grader16m\    ...
  Installation Instructions.txt
```

Their instructions say to paste the folders into `%APPDATA%\Dirt Town\<your account number>\mods\`. That works,
but the loader then doesn't know about them. To keep all your mods in `Dirt Town\mods\`, managed by the loader,
**wrap them**: make one mod folder with a short outer `mod.toml`, and put the folders under `official\`. One mod can
carry several machines:

```
Dirt Town\mods\
  DeeCatGraders\
    mod.toml                  <- the wrapper: see below
    README.txt                <- the mod's own instructions, for you (the loader ignores it)
    official\
      grader140m\             <- each folder exactly as it came, untouched
      grader160m\
      grader16m\
```

```toml
name = "Dee CAT Graders"
version = "4"
author = "dee"
description = "140M, 160M and 16M style motor graders (game format 2, from Nexus Mods)."
```

How to tell which kind you have: if a folder's own `mod.toml` starts with `format = 2` and has `[[item]]` rows, it
is a game mod and goes under `official\`. If the zip already has `mods\<name>\mod.toml` plus `official\` (like the
Liebherr), put that `<name>` folder in `Dirt Town\mods\` as it is.

- Check each one first: `python tools\dt_check.py "...\official\grader16m"` (and the others).
- Some mods ship two versions, for example "Public" and "Staging2". Use the one for the game's **public** branch
  (build 5c25db8fe242). A machine with `[[road_drive]]`, `[winch]`, `[deck]` or `[[passenger_seat]]` rows needs the
  staging2 build.
- Don't paste the same folders into `%APPDATA%` as well: the loader never overwrites a folder it didn't make, so a
  hand-pasted copy would win and stop getting updates. Delete it first.
- To update: replace the folders under `official\`. To remove: delete `DeeCatGraders\`, and the loader takes the
  copies out of `%APPDATA%` at the next start.

In the logs, a wrapped mod gives one `mod DeeCatGraders: its machines in the game's own format -> ...` line for
each folder, and the game gives `mod: loaded 'grader16m' 456 ...`, `station: lists mod item 'motorgrader_16m' as a
vehicle` and, on delivery, `walk surface: mod grader16m's motorgrader_16m.walk.toml, 11 hulls on 8 bodies`. The
station and the saves use the **item** id (`motorgrader_16m`), not the folder name (`grader16m`).

### Checking it worked

In `Dirt Town\mods\modloader.log`:

```
game: it has its own mods, format 2 (1 mods folder): mods with an official folder of that format go there
mod liebherr_r9350: its machines in the game's own format -> C:/Users/.../Dirt Town/850019675/mods/liebherr_r9350
mod liebherr_r9350: the game loads its machines itself; the loader's version of it is not loaded
```

In the game's log, `%APPDATA%\Dirt Town\dirttown.log`:

```
mod: loaded 'liebherr_r9350' 3 from ...\mods\liebherr_r9350     <- the game took it
station: lists mod item 'liebherr_r9350' as a vehicle             <- it is in the Vehicles tab
spawn: delivered_liebherr_r9350 at (...)                          <- ordered and put down
save: loaded at tick ..., 35 of 35 record(s) ...                  <- it came back with the save
```

When you order it with F10 "Bring to me", `modloader.log` also says `kit: <id> could not be made yours (the game
does not ship it)`. That is harmless: the machine is still delivered.

| what you see | what to do |
|---|---|
| `official\<id> is written for the game's mod format 1, this game reads 2: not copied` | the mod is for an older game version: get the mod's newer version |
| `the game's mods folder is not there yet ...` | start the game once more (the game makes that folder on its first start) |
| `(some files FAILED to copy)` | the game was running, or a file is open somewhere: close it and start again |
| a `mod:` line in `dirttown.log` saying a file or row is refused | the mod itself has a mistake; the line names it (`dt_check.py` finds most of them before you start) |
| not in the Vehicles tab, and no `mod:` line | the mod has no `official\` folder, or no outer `mod.toml` |
| a save won't load the machine after you took the mod out | put the mod back. Take the machine off the site before removing a mod |
| `grains: N collider boxes for 1024 solver slots, the last M are not colliders: ...` in `dirttown.log` | the game's own limit, not a mod fault: the site's machines have more collision boxes than the game checks against loose dirt grains, and the machines named after "not colliders" don't touch loose grains. Every machine adds boxes (`valley.3` had 1405 before the graders, 1465 after). If a machine stops pushing loose dirt, take unused machines off the site, or use a site with fewer |
| `lift clear: <machine> 3.2 m, a box ... under the ground` on load | the game lifting a machine out of the ground before setting it down (seen with the Liebherr after digging around itself). Harmless unless it jumps or falls each time |

### Limits of the game's format

- No attachments: one fixed bucket or blade, no R wheel.
- One seat, one engine, one pump, one drive, one track pair (a machine needs a seat to be at the station).
- At most 33 bodies and 32 joints, every joint with limits (the Liebherr's turret turns 175° each way, not round).
- A body can weigh at most 100 t, and tracks are at most 2 m wide (from the Liebherr's notes).
- Model 16 MB at most. A big model costs frames: the Liebherr costs about 1-2.5 ms a tick, but the game held 60 fps.
- No prices and no textures; mods are read only at game start.
- Multiplayer: every player needs the same mods (the game compares them file by file).

To **make** one yourself, the full reference is [OFFICIAL_MODS.md](OFFICIAL_MODS.md) and
[MAKING_MODS.md, step 5](MAKING_MODS.md#5-machines). The Liebherr is a good one to read: a tracked excavator with
scripts for smooth levers, moving cab levers and the bucket linkage.

---

## 9. Settings mods: site edits (like Real Soil)

Some mods add no machine at all: they change numbers in the game's own settings files. **Real Soil** 2.1.0 (by
Jack, from Nexus Mods) is one: it changes how soil heaps, clumps and slides. Installed 2026-12-12: all its edits
applied, and the site loaded, saved and exited cleanly.

A mod like this is only a `mod.toml` (and maybe a readme). Each change is a `[[site_edit]]` row: find this exact
text in a game file, put this text in its place. The loader makes the edited copy in memory at start and writes it
to `Dirt Town\mods\.cache\`; **the game's own files are never changed**. Take the mod out and the game is as before.

```toml
name = "Real Soil"
version = "2.1.0"

# dirt: angle of repose and slide 50.0/28.0 -> 34.0/22.0 deg
[[site_edit]]
file = "materials/materials.toml"
find = "name = \"dirt\"\nrepose_deg = 50.0\nslide_deg = 28.0\n"
replace = "name = \"dirt\"\nrepose_deg = 34.0\nslide_deg = 22.0\n"
```

| key | what it does |
|---|---|
| `file` | the game file to change, a path inside the game's data (`materials/materials.toml`, `grains.toml`, `ship.toml`...) |
| `find` | the exact text to look for, `\n` for each line end. It must be in the file **exactly once**, or the edit is skipped |
| `replace` | what goes in its place (leave it out to delete the found text) |
| `append` | instead of find/replace: text added at the end of the file |

### Installing one

1. Close the game.
2. Put the mod folder (the one with `mod.toml`) or its zip in `Dirt Town\mods\`. Real Soil is
   `Dirt Town\mods\RealSoil\mod.toml`.
3. Start the game. Edits are made **only at start**: restart after adding, changing or removing one.

Before you install, you can check the edits match your game: copy the file out with
`python tools\dt_files.py --game "<the Dirt Town folder>" get materials/materials.toml` and look for each `find`
text in it. (`--game` is needed when you run it from outside the game folder.)

### How edits from several mods work together

- Mods are applied in **folder-name order** (`A` before `Z`, not case sensitive), and every edit works on the text
  the edits before it left. So a later mod can change a line an earlier mod already changed, if its `find` is
  written for that text.
- That is why Real Soil carries three extra edits for **Realistic Excavator Physics & Soil**: they find that mod's
  text. Without that mod they find nothing, and the log shows **three `edit skipped` lines. That is normal.**
- Two mods that change **the same lines** of the same file clash: the second one's `find` no longer matches, and its
  edit is skipped. Different lines of the same file are fine.
- An edit applies to a mod's replacement file too: if a mod puts its own `materials/materials.toml` in place, the
  edits are made on that one.
- Your other mods don't clash with Real Soil: the CAT_395's only site edit is on `ship.toml`, and the catalog rows
  only add lines to `ship.toml`.

### Checking it worked

In `Dirt Town\mods\modloader.log`:

```
kit mod Real Soil 2.1.0: 0 file(s), 13 site edit(s)                                  <- the mod was read
kit: Real Soil, edit on materials/materials.toml: the text to find occurs 0 times (needs exactly 1), edit skipped
kit: Real Soil, edit on materials/materials.toml: the text to find occurs 0 times (needs exactly 1), edit skipped
kit: Real Soil, edit on grains.toml: the text to find occurs 0 times (needs exactly 1), edit skipped
kit: materials/materials.toml edited -> ...\Dirt Town\mods\.cache\materials\materials.toml   <- the edited copy
kit: grains.toml edited -> ...\Dirt Town\mods\.cache\grains.toml
override materials/materials.toml -> ...\mods\.cache\materials\materials.toml (ok)   <- the game read it
override grains.toml -> ...\mods\.cache\grains.toml (ok)
```

To see the values the game got, open the files in `Dirt Town\mods\.cache\`. For Real Soil on build 5c25db8fe242:

| soil | heap angle (game → Real Soil) | other changes |
|---|---|---|
| dirt | 50° → 34° | softer clumps (grain cohesion 4 → 2.5), a little cohesion for loose dirt |
| clay | 50° → 38° | firm clumps (grain cohesion 40 → 20) |
| topsoil | 45° → 32° | runs loose (grain cohesion 30 → 3) |
| duff (forest topsoil) | 45° → 32° | the same as topsoil |
| `grains.toml` | | over-steep soil slumps twice as fast and twice as far; the grain solver runs 6 passes, not 4 |

The extra solver passes cost a little CPU while dirt moves: `valley.3` ran at about 56 fps with Real Soil against
59 the run before (one run each, so not a firm figure).

| in `modloader.log` | what to do |
|---|---|
| `edit skipped` lines you did not expect | the `find` text isn't in the file once: the game updated, or another mod changed those lines first. Check the mod's readme (some skips are on purpose), then look for the text in the file from `dt_files.py` |
| `occurs 2 times (needs exactly 1)` | the `find` text is too short: it must include enough lines to be unique |
| `... edits X, which is not in the game: skipped` | the `file` path is wrong, or the game no longer has that file |
| `data.pack could not be read: site edits and catalog entries are not applied` | the loader couldn't open the game's data: check the game install (Steam → Verify) |
| `could not write ...\.cache\...` | the `mods\.cache` folder can't be written: close anything that has it open |
| no `kit mod <name>` line at all | `mod.toml` was not read: look for `mod.toml not read` and the line it names |

---

## 10. My tuning menu: power, speed and piles

My loader has a menu of its own, **My tuning**, with the ZLock logo at the top. **Insert** opens and closes it (change
the key with `tuning menu = ...` in `Dirt Town\mod_configs\mod_loader.ini`, with the game closed). It has two tabs.
Tested 2026-12-12 on `valley.3`: live power changes on the D11 felt at once, piles landed in front on foot and in the
D11 and the Liebherr, and the site saved and exited cleanly.

### Machines: power and speed

Every machine type is listed: the machine you are sitting in first, then the game's machines, your catalog mods and
the game-format mods. Each has a **POWER** and a **SPEED** bar, from 25% to 400% (100% is the machine as it was made).

| to... | do this |
|---|---|
| set a value | drag along the bar, or click where you want it (5% steps) |
| nudge it | roll the mouse wheel over the bar, or hold **-** or **+** (it keeps going) |
| move faster | hold **Shift** with any of the above: 25% steps |
| put one back | right-click the bar: 100% |
| set both at once | the **50% 100% 150% 200% 400%** buttons on the machine's name line (100% is the reset) |

- **Power** scales the engine power, the pushing force (rimpull) and a truck's engine torque. **Speed** scales the top
  speed. The changes are made in the machine's spec file as the game reads it; the game's files are never changed.
- One setting is for every machine of that type: all the game's dozers change together, while your D11 has its own.
- The tag by each name says when a change counts:

| tag | when it counts |
|---|---|
| **LIVE** | at once, on the site you are in (the loader writes the new figures into the loaded spec) |
| **ON SITE RELOAD** | the next time a site loads that machine: go to the main menu and load the site again |
| **AT GAME START** | game-format mods (the Liebherr, the graders): the game reads their files only at start, so restart it |

The settings are kept in `Dirt Town\mods\my_tuning.ini`, one line per type (`<spec file> = <power %> <speed %>`).
You may edit it with the game closed; delete a line (or the file) to put that type back to 100%.

### Deliveries: sand and gravel piles

Pick **Sand** or **Gravel** and a size (**Small** about 8 m³, **Medium** 25 m³, **Large** 60 m³), then **Deliver**.
The pile is made in front of you (on foot, about 3 m ahead; seated, about 7 m in front of the machine) as real ground
of that material: dig it, load it and push it like any heap. It is free. Press Deliver again in the same spot and the
pile grows. In a game with others only the host can have piles delivered.

### Checking it worked

| in `modloader.log` | what it means |
|---|---|
| `tune: live machines/dozer.toml: 390000 at +0xD8, ...` | the loader found that type's figures in the loaded spec: its changes count at once |
| `tune: live ...: 2000 found more than once (left)` | that one figure can't be changed live (the hook-lift's torque); the rest can |
| `tune: machines/... set to power 150%, speed 100% (live: the loaded spec changed)` | a change from the menu, made live |
| `tune: machines/... read with power 150%, speed 100%` | a tuned type served to the game as it loaded |
| `tune: pile of sand (id 0): 25.0 m3 asked, 25.0 m3 made at (x, z), ...` | a delivery; `seated in <machine>` on the line before says which way it was put |
| `tune: logo 768x255 handed to the game's renderer` | the logo is shown; if it isn't, the menu says MY TUNING in text and the log says why |

The menu's code is `src/my_tuning.cpp` (settings, scaling, live changes), `src/kit_spawner.cpp` (`TuneSheet`, the
look) and `luau::Pile` in `src/luau_bridge.cpp` (the piles). The logo is `res/zlock_logo.rgba`, built into the DLL
(`src/version.rc`, resource 201): to change it, make a new one from a picture with a white background, the same way.
