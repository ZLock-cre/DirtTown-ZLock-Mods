ZLOCK DIRT TOWN MOD LOADER 3.1.0
================================

A mod loader for Dirt Town, with:
  - the F10 spawner: every machine, attachment and trailer, the mods' ones first
  - My tuning on the Insert key: power and speed of each machine type (25 to 400 %),
    and sand or gravel piles delivered in front of you
  - everything the open-source Dirt Town Mod Loader does: mod.toml mods, mods as zips
    or folders, mods in the game's own format put where the game reads them,
    a settings file for keys


GAME VERSION
------------
Made and tested on Dirt Town 0.2.0, public branch (the game's main menu shows
5c25db8fe242). On another game version the loader still loads mods and the F10
spawner still opens, but live tuning and catalog machines turn themselves off.
Nothing is changed in the game when they are off.


INSTALL  (copy and paste, nothing else)
-------
1. Close Dirt Town.
2. In Steam, right-click Dirt Town > Manage > Browse local files.
   A folder opens with dirttown.exe in it. That is the Dirt Town folder.
3. In this zip, open the folder "Copy into Dirt Town folder".
4. Select everything in it (version.dll and the mods folder), copy it, and paste it
   into the Dirt Town folder. If Windows asks, choose Replace and merge the folders.
5. Start Dirt Town. A note at the top says  Mod Loader 3.1.0 loaded.
   In a site press F10 for the spawner, Insert for My tuning.

It should look like this:

   Dirt Town\
     dirttown.exe
     version.dll                    <- the loader
     mods\
       ZLock_Loader\                <- this readme and a spare copy of the loader
       (your mods go here too)
       modloader.log                <- written every start
     mod_configs\
       mod_loader.ini               <- made on the first start: keys and settings

Only one mod loader can run at a time (they are all version.dll). This one does
everything the open-source Dirt Town Mod Loader 3.0.0 does, so it replaces it.
If another mod puts an older loader's version.dll back, this loader puts itself
back from the spare copy in mods\ZLock_Loader on the next start.


KEYS
----
F10      spawner                    Insert   My tuning
To change them, open mod_configs\mod_loader.ini in Notepad, change the key after
the = sign and save. The game picks it up within a second.


MY TUNING
---------
Each machine type has a POWER and a SPEED bar. Drag or click the bar, use the
mouse wheel on it, or hold - / +. Shift = 25 % steps, right-click = back to 100 %.
The 50 / 100 / 150 / 200 / 400 buttons set both. The tag on each row says when a
change works: LIVE (at once), ON SITE RELOAD, or AT GAME START.
Your figures are kept in mods\my_tuning.ini.
Mods in the game's own format have limits the game checks (power and pulling
force at most 2,000,000, top speed 20 m/s on tracks, 60 m/s on wheels): tuning stops
there, because past them the game refuses the whole mod.
Deliveries: small, medium or large piles of sand or gravel, in front of you,
on foot or seated.


ADDING MACHINES
---------------
This download holds the loader only. Get machine mods from their makers (Nexus
Mods, Dirt Town section) and follow their own install steps. These were tested
with this loader on the public branch:
  - Liebherr R 9350 (Mezzgo)
  - Dee CAT Graders: 140M, 160M, 16M (dee)
  - 627F-style Scraper (hedge)
  - Real Soil (Jack): soil settings, no machine
Mods in the game's own format (their mod.toml has "format = 2") can go in the
game's own mods folder as their makers say, or in Dirt Town\mods\<any name>\official\
where this loader copies them to the game for you.
Note: a mod made for a newer game version (staging branch) may be refused by the
public game. The game's Mods page and mods\modloader.log say why.


UNINSTALL
---------
Delete version.dll in the Dirt Town folder, and the mods\ZLock_Loader folder.
The game then runs without mods. Your saves are never changed by the loader; a
machine from a mod you removed is left out of the site but kept in the save.


IF SOMETHING GOES WRONG
-----------------------
- Check version.dll is right next to dirttown.exe.
- Read mods\modloader.log (written every start) and the game's own log
  %APPDATA%\Dirt Town\dirttown.log.
- Some virus scanners flag any version.dll next to a game because of how it loads.
  The loader has no network code and changes no game files on disk.


CREDITS AND LICENSE
-------------------
ZLock changes: the catalog machines, My tuning, the ZLock look of the menus.
Based on the Dirt Town Mod Loader by veilednet (MIT).
Dear ImGui by Omar Cornut and contributors (MIT).
Not made or endorsed by the makers of Dirt Town. MIT License: see LICENSE.txt.
