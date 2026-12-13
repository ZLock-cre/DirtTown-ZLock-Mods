# Swap Dirt Town between the cat pack loader and my loader (build\version.dll).
#   .\tools\my_install.ps1            back up (first time only), then install my loader
#   .\tools\my_install.ps1 -Restore   put the cat pack loader back
# Close the game first. Backups go to %USERPROFILE%\Downloads\cat pack\backups.
param([switch]$Restore)
$ErrorActionPreference = 'Stop'
$game = 'C:\Program Files (x86)\Steam\steamapps\common\Dirt Town'
$repo = Split-Path $PSScriptRoot -Parent
$backups = Join-Path $env:USERPROFILE 'Downloads\cat pack\backups'
$catDll = Join-Path $backups 'catpack_version.dll'
$saves = Join-Path $env:APPDATA 'Dirt Town\850019675\saves'

if (Get-Process dirttown -ErrorAction SilentlyContinue) { throw 'Dirt Town is running: close it first.' }
New-Item -ItemType Directory -Force $backups | Out-Null

if ($Restore) {
    if (-not (Test-Path $catDll)) { throw "No cat pack loader backup at $catDll" }
    Copy-Item $catDll (Join-Path $game 'version.dll') -Force
    "Cat pack loader restored."
    return
}

if (-not (Test-Path $catDll)) {
    Copy-Item (Join-Path $game 'version.dll') $catDll
    "Backed up the cat pack loader to $catDll"
}
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$saveBackup = Join-Path $backups "saves-$stamp"
Copy-Item $saves $saveBackup -Recurse
"Backed up saves to $saveBackup"

$mine = Join-Path $repo 'build\version.dll'
if (-not (Test-Path $mine)) { throw "Build first: $mine is missing" }
Copy-Item $mine (Join-Path $game 'version.dll') -Force
"My loader installed. Start Dirt Town; its log is $game\mods\modloader.log"
