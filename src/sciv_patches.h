#ifndef SCIV_PATCHES_H
#define SCIV_PATCHES_H
/* The Co-op and Uncensored hacks and MSU-1 packs, chosen in the launcher and
 * applied in memory: see sciv_patches.c. */
#include <stddef.h>
#include <stdint.h>

/* SnesDesktopHostGame.replace_rom: the verified ROM with the Co-op or
 * Uncensored hack and the MSU-1 pack chosen in the launcher applied, or NULL
 * when none is on. */
uint8_t *ScivReplaceRom(const uint8_t *rom, size_t size, size_t *out_size);
/* Players the game has: 2 when Co-op is on (or this run started with it),
 * else 1. */
int ScivPatchesPlayerCount(void);
/* RtlGameInfo.snapshot_guard_identity: "sciv-coop-1.0.1" when this run
 * started with the Co-op hack, NULL otherwise (states as before). */
const char *ScivPatchesStateIdentity(void);
/* SnesDesktopHostGame.on_reset: after a save state or rewind frame is
 * loaded, select the MSU-1 track the game now expects. */
void ScivPatchesOnReset(void);

#ifdef RECOMP_LAUNCHER
struct RecompLauncherCGameInfo;
/* The launcher's EXTRAS card: Co-op, Uncensored and MSU-1 rows. */
void ScivPatchesConfigureLauncher(struct RecompLauncherCGameInfo *info);
#endif

#endif
