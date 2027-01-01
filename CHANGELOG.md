# Changelog

## 0.2.8 — 2027-01-01

With AUTOSAVE on, the place where you are is now also kept once a minute while
you play. It was kept only when the game was closed normally. If the game is
cut off, the next start goes on from there.

Your settings, saves and save states are kept.

## 0.2.7 — 2026-12-31

The game could stop for about a tenth of a second the first time a Mode 7
picture (a rotating or scaling background) came up with HD Mode 7 on: the
programs for the graphics card were built at that moment. They, and the screen
filter in use, are now prepared before the first picture. The picture itself
does not change.

Your settings, saves and save states are kept.

## 0.2.6 — 2026-12-31

Reset (Ctrl+R) starts the game again. It used to leave a black screen, and the
only way out was to close the game: the console's memory was cleared, but the
game carried on from where it was instead of starting over. In-game saves and
save states are not touched by a reset.

The game and its menu have a new icon: four coloured buttons in the style of
the SNES controller, in place of the RecompLauncher "R".

Your settings, saves and save states are kept.

## 0.2.5 — 2026-12-31

Works with Recomp Achievements when RecompLauncher starts the game. Until now
the game never told the launcher what happened in it, so nobody could unlock
anything. The game now reports that it was opened and lets the launcher read
the console's memory, which is how it sees a finished level or the end of the
game. The achievements themselves are a list kept by RecompLauncher.

Loading a save state never unlocks anything by itself, and what comes after it
in that session counts as Casual. Started any other way, the game does none of
this.

Your settings, saves and save states are kept.

## 0.2.4 — 2026-12-23

Under Wine or Proton on Linux, the first start no longer stalls on
"Building...". The build output went through PowerShell, which Wine does not
really have; it now goes straight to `build\snesrecomp_rebuild.log`. If the
build fails, the window shows the error lines from that log.

When `curl.exe` or `tar.exe` is missing (a plain Wine setup has neither), the
setup downloads the build tools itself and unpacks them with its own zip
reader, so "Download latest portable toolchain" and "Browse zip..." work there
too. Windows 10 and 11 still use curl and tar first.

Reported and tested under Wine by MetalSJ13 (BTTSNESRecomp issue 3).

Your settings, saves and save states are kept.

## 0.2.3 — 2026-12-21

The credits show the whole picture. The top of the screen flashed black while
they played, often down to half of it, because the game opens the picture from
an interrupt on the first line and that interrupt was taken late. Reported by
shadowqueen2030-wq in issue 7.

Your settings, saves and save states are kept.

## 0.2.2 — 2026-12-19

The menu has a MODS page. ADD A MOD takes a `.snesmod` file made for this
port, each mod turns on or off with left/right, and A opens its options or
removes it. A change applies the next time the game starts. Mods used to be
only in the classic launcher.

Started from RecompLauncher, the game now opens this menu too, with the ROM
RecompLauncher keeps for it, so the options, extras and mods are all there.
UPDATES is hidden in that case, since RecompLauncher updates the game itself.
Ctrl+L during play comes back to the menu.

The classic launcher no longer shows. It is left for developers (start the
program with `--launcher` and `SNESRECOMP_CLASSIC=1`), and the setup still
falls back on it when the build tools cannot be downloaded.

Your settings, saves and save states are kept.

## 0.2.1 — 2026-12-15

The game runs lighter on many PCs. It has a fast and a slow way to draw the
picture, and when RecompLauncher or the new menu had made the settings file,
the slow one was used. It now uses the fast one, in less than half the time per
picture. On a weak laptop this can be what was missing to hold full speed.

The Select+R menu (save states) and the rewind screen name the buttons of your
own controller. They showed the Super Nintendo's names, so on an Xbox
controller "A LOAD" was really B, and pressing A closed the menu. Now they show
what is printed on an Xbox, PlayStation or Nintendo controller, also after you
change the mapping. What each button does has not changed.

The game builds again after its folder is moved or renamed. Before, the old
folder was still written in the build's files and every build failed.

Run-Ahead: going back after the hidden frames now restores everything the
renderer keeps, so the picture is the same with Run-Ahead on or off.

Your settings and save states are kept.

## 0.2.0 — 2026-12-13

A new menu, drawn like a Super Nintendo cartridge's own, opens when you start
the game. It replaces the setup window and the launcher: the first start asks
for your ROM and builds the game with its progress on screen, and from then on
START GAME plays and OPTIONS has controls, video, sound, hotkeys, system,
extras (Co-op, Uncensored, MSU-1) and updates. It works with a keyboard, a
controller or the mouse, and with a controller plugged in it asks who plays.
Ctrl+L (or Select+L3) pauses the game and goes back to the menu; START GAME
continues from the same moment. The classic launcher is still there: OPTIONS,
SYSTEM, CLASSIC LAUNCHER. Starting the game from RecompLauncher is unchanged.

Reports of the game running slow can now be answered: the log says which
graphics card, filter, Run-Ahead, VSync and display are in use, and once a
minute how long each part of a frame takes.

Updates install faster from this version on. The program has an icon.
Your settings, saves and save states are kept.

## 0.1.9 — 2026-12-04

The Co-op and Uncensored rows (Settings, EXTRAS card) now take the .zip you
download from romhacking.net as it is: press Browse and choose the zip, no
need to unzip it. The patch inside is found and checked the same way as
before; a zip of the wrong hack says so. Each row also has a link to the
hack's page on romhacking.net. Loose .bps/.ips files keep working.

The update prompt is narrower: its text is wrapped instead of being one very
long line, which made the window as wide as the screen. This applies from the
next update on; the prompt that offers this version still uses the old one.

Your saves and save states keep loading.

## 0.1.8 — 2026-12-04

Co-op for two players, chosen in the launcher's Settings (EXTRAS card, new
Co-op row). It applies the fan hack Super Castlevania IV Co-op 1.0.1 by
Materia Shrine (romhacking.net hack 10249; choose scivcoop.bps or
scivcoop.ips): a second player on controller 2, or a CPU partner, plays
alongside Simon. The hack runs on the SA-1 chip and already includes the
Uncensored graphics, so the Uncensored row is not used while Co-op is on;
MSU-1 music works with it.
With Co-op on, the Controller page shows Player 2 with its own keys or
gamepad; with it off, the game is exactly as before. Save states made with
Co-op on only load with Co-op on. Your saves and save states keep loading.

## 0.1.7 — 2026-12-03

Generate & rebuild works again. In the previous version it stopped right after
"Building..." with a Tee-Object error (AmbiguousParameterSet), so the game
could not be rebuilt from the launcher, also after an update. A build that
fails now stops with "Build failed" and its log, instead of starting the old
game as if it had worked. Your in-game saves and save states keep loading.

## 0.1.6 — 2026-12-02

The game now installs and builds in a folder whose path has square brackets,
such as "Recomps [SNES]". Before, the first-launch setup stopped with a CMake
error saying src/gen is empty, because the build read the brackets as a search
pattern and could not find the code it had just generated from your ROM. Your
in-game saves and save states keep loading.

The update prompt now shows what changed in the new version and offers three
choices: Update now, Skip this version (that version is not offered again; the
next one is) and Later. The updater also works in a folder whose path has
square brackets: before, it skipped the save backup there and stopped before
reopening the setup. This prompt appears from the next update on; the update
to this version still uses the previous one.

## 0.1.5 — 2026-11-27

Uncensored graphics and MSU-1 music, both chosen in the launcher's
Settings (new EXTRAS card). Uncensored applies the fan hack Super Castlevania
IV Uncensored 2.1, restoring the crosses, blood and other censored art, with
its optional US font, US chain-whip sound and US title screen; MSU-1 plays a
pack made for Conn's MSU-1 patch instead of the cartridge's music. You bring
the files; each is checked by its SHA-256 when chosen and the card says
whether it is recognized. The ROM file is never changed: both are applied to
the ROM in memory after it passed its check. With both off nothing changes.
Your saves and save states keep loading.

## 0.1.4 — 2026-11-24

A ROM that is not the dump this game needs is now refused with a clear message
instead of the game quitting silently after Play. The message names the needed
dump, shows the SHA-256 of your file and of the needed dump, and explains that
the ROM is checked by that hash (a copier header is ignored, so headered .smc
and headerless .sfc copies of the right dump both work, and renaming a file
does not change it). This covers a ROM chosen in RecompLauncher, which the
game used to accept with only a warning in the log. Your in-game saves and
save states keep loading.

## 0.1.3 — 2026-11-24

Rewind no longer gets stuck in a loop: after a filmstrip opened with the
keyboard key (F8) closed, it opened again at once, and the button that had
just committed or closed it closed it again, so the game never came back. Now
the key is released when the filmstrip opens, and only a new press inside it
counts. Generate & rebuild works again with the build tools the setup
downloads: their `env.bat` comes with Unix line endings, which the Windows
command prompt misreads, so the rebuild window closed before building; the
setup now runs a Windows-format copy of it. Your in-game saves and save states
keep loading.

## 0.1.2 — 2026-11-12

Current snesrecomp and recomp-ui, and RecompLauncher's recommendations. The
framework brings its access-exact sound timing (a per-clock S-DSP), sprite
priority, brightness-rounding, HDMA and mosaic fixes: over the same test run
2687 of 3000 frames now match snes9x exactly, where 0.1.1 matched 2660. A
setting that needs a restart (renderer, audio output) comes back to the same
moment instead of starting the game over; a game that reads the controller
by hand gets fresh buttons on every read; a save state loaded in another
scene is no longer drawn with the previous scene's registers. Save states
now keep the CPU's place, so one loaded during the logos, a menu or the map
resumes where it was made. Save states from 0.1.1 keep loading, with the
music playing on (the old sound state is converted). With
[RecompLauncher](https://recomplauncher.com) the game builds on the
launcher's setup screen, Play goes straight into the game, Big Picture opens
full screen, and the renderer and shader are on the game's page. Controllers
are no longer read while the window is in the background ([General]
BackgroundInput = 1 restores that); the log keeps the last runs. The update
check on start stays; when RecompLauncher starts the game it leaves updates
to the launcher.

## 0.1.1 — 2026-11-03

### Changed
- A fresh install starts with **no shader** (the plain picture), the lightest
  option. A full-screen CRT shader made the game drop frames on weaker laptops.
  Pick CRT Lottes or another preset under Settings → Shader; your choice is
  still saved and kept. An install that already has a shader keeps it.
- On laptops with two graphics cards (NVIDIA Optimus, AMD switchable
  graphics), the game now asks for the **dedicated graphics card** instead of
  the integrated one.

## 0.1.0 — 2026-11-02

First release: a setup pack that recompiles the game from your own ROM. Boots
through the Konami logo, intro and title screen into the first stage, which
plays. Fresh installs start with the CRT Lottes shader; scanline, CRT and
upscaler presets (ScaleFX, NNEDI3); settings during play (Ctrl+L or
Select+L3); audio interpolation (I key: Gaussian, Cubic, Sinc); update check
on start that backs up your save states before installing; console-free
Windows build.
