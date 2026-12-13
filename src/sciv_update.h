/*
 * Super Castlevania IV — optional update check on start (Windows).
 *
 * When enabled (the "Check for updates on start" box beside "Skip launcher on
 * boot", saved in update.ini beside the executable), a release build asks
 * GitHub for the
 * latest release of this project and, if it is newer, offers to install it.
 * Accepting hands off to a PowerShell updater that downloads the setup pack,
 * copies it over the install without deleting anything (the pack carries no
 * build/, saves, states or settings, so those stay as they are) and reopens
 * the setup program to rebuild the game.
 */
#ifndef SCIV_UPDATE_H
#define SCIV_UPDATE_H

/* The exit code when the player accepted an update from a game the SNES-style
 * menu started: the menu closes too, so the updater can replace it. */
enum { SCIV_EXIT_UPDATING = 43 };

/* Checks, prompts and, if the player accepts, exits the process after
 * starting the updater. Returns normally otherwise. Does nothing when
 * SNESRECOMP_UPDATE_CHECKED=1: the program that opened the menu asked. */
void ScivUpdateCheckOnStart(const char *current_version);

/* The launcher checkbox. Persisted immediately. */
int ScivUpdateGetEnabled(void);
void ScivUpdateSetEnabled(int enabled);

#endif
