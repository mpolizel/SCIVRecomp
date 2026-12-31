/*
 * Super Castlevania IV — desktop host shim.
 *
 * Identity and hooks, nothing else. The host itself is the framework's
 * (snesrecomp/runner/src/desktop/host_main.h): the pre-boot launcher, ROM
 * resolution and digest checks, config.ini and keybinds.ini, the window and
 * the SDL / OpenGL presenters, audio, gamepads, the in-game save-state
 * browser and rewind filmstrip, the OSD, the pacing clock, crash handlers and
 * the post-mortem report, mod packages, Generate & rebuild, and the netplay
 * barrier when the project is built with it. A fix there reaches this
 * project on a submodule pull; nothing in this file needs to change for it.
 *
 * This file used to BE the host -- a ~700-line copy made at scaffold time --
 * so every project scaffolded before a fix kept the bug. Two ports of the
 * same game, a week apart, had different hosts.
 *
 * Nothing here ever ships a ROM. The player supplies one; the host makes
 * that easy (launcher, then positional argument, then a copy beside the
 * executable, then the rom.cfg cache, then a file picker) and checks what it
 * is handed against the digests in rom_identity.txt.
 *
 * Grow this file only with what is specific to THIS title: a custom
 * presenter (prepare_frame / draw_frame), an SPC player, a pacing rule
 * (keep_pacing_debt), a Mods provider. See SnesDesktopHostGame for the
 * complete list of hooks and what each is for.
 */

#include "host_main.h"
#include "game_rtl.h"
#include "snesrecomp_rom_identity.h"  /* generated from rom_identity.txt */

#ifndef __ANDROID__
#define SDL_MAIN_HANDLED 1
#endif
#include "desktop/sdl_compat.h"
#ifdef __ANDROID__
/* SDLActivity loads libmain.so and dlsyms its SDL_main. */
#define main SDL_main
#endif

#ifndef SNES_GAME_VERSION
#define SNES_GAME_VERSION "dev"
#endif

#include "config.h"
#include "sciv_update.h"
#include "sciv_achievements.h"
#include "sciv_patches.h"
#include <string.h>

#ifdef RECOMP_LAUNCHER
#include "recomp_launcher.h"
/* The host switches to OpenGL whenever a shader is selected; say so where the
 * player picks the renderer. The update check gets its checkbox here too. */
static void ScivConfigureLauncher(RecompLauncherCGameInfo *info)
{
    info->renderer_note = "Shaders need OpenGL: choosing one switches the renderer to OpenGL.";
    ScivPatchesConfigureLauncher(info);
#ifdef _WIN32
    info->host_toggle_label = "Check for updates on start";
    info->host_toggle_help =
        "Look for a newer release on GitHub when the game starts and offer to "
        "install it. Save states and settings are kept.";
    info->host_toggle_get = ScivUpdateGetEnabled;
    info->host_toggle_set = ScivUpdateSetEnabled;
#endif
}
#endif

#ifdef _WIN32
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#undef HIBYTE  /* the framework's types.h has its own; this file does not use it */
#undef LOBYTE
#include <windows.h>
#include <wchar.h>
#endif

#if defined(_WIN32) && !defined(SCIV_CONSOLE)
/* The Windows build is a window app (no console, see CMakeLists.txt). Keep the
 * host's stdout/stderr diagnostics in <exe>.log beside the executable unless
 * the caller already redirected them. */
static void ScivRedirectLogsToFile(void)
{
    /* A caller that gave us a pipe (RecompLauncher reads stdout for the
     * setup's progress lines) keeps it; only a missing stream goes to the log. */
    const int have_err = GetStdHandle(STD_ERROR_HANDLE) != NULL;
    const int have_out = GetStdHandle(STD_OUTPUT_HANDLE) != NULL;
    if (have_err)
        return;
    wchar_t base[MAX_PATH];
    DWORD len = GetModuleFileNameW(NULL, base, MAX_PATH);
    if (len == 0 || len >= MAX_PATH - 8)
        return;
    wchar_t *dot = wcsrchr(base, L'.');
    if (dot) *dot = L'\0';
    /* Keep the last few runs: X.log is this run, X.1.log the one before. */
    wchar_t from[MAX_PATH], to[MAX_PATH];
    for (int i = 3; i >= 1; --i) {
        if (i == 1) swprintf(from, MAX_PATH, L"%ls.log", base);
        else swprintf(from, MAX_PATH, L"%ls.%d.log", base, i - 1);
        swprintf(to, MAX_PATH, L"%ls.%d.log", base, i);
        DeleteFileW(to);
        MoveFileW(from, to);
    }
    wchar_t path[MAX_PATH];
    swprintf(path, MAX_PATH, L"%ls.log", base);
    FILE *log;
    if (_wfreopen_s(&log, path, L"w", stderr) != 0)
        return;
    setvbuf(stderr, NULL, _IONBF, 0);
    if (!have_out && _dup2(_fileno(stderr), 1) == 0)
        setvbuf(stdout, NULL, _IONBF, 0);
}
#endif

#ifdef _WIN32
/* The SNES-style menu (menu/, shipped as snesmenu\SCIVMenu.exe in the install's
 * root) is what opens when the player starts the game by hand: this program
 * looks for an update, starts the menu and ends; the menu starts the game back
 * with --no-launcher. RecompLauncher's start (--launcher --rom <its ROM>) and a
 * bare --launcher open the menu too: it is the only launcher a player sees, and
 * it has the mods. Any other start -- a ROM or an option on the command line,
 * the menu itself, the old wizard the menu falls back on when the build tools
 * cannot be fetched -- runs as always, and so does everything when the menu is
 * not there. Returns nonzero when it took over. */
static int ScivOpenMenu(int argc, char **argv)
{
    const char *rl = getenv("RECOMPLAUNCHER"), *menu = getenv("SNESRECOMP_MENU");
    const char *classic = getenv("SNESRECOMP_CLASSIC");
    if ((menu && strcmp(menu, "1") == 0) || (classic && strcmp(classic, "1") == 0)) return 0;
    const int from_rl = rl && strcmp(rl, "1") == 0;
    const char *rom = NULL;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--launcher") == 0) continue;
        if (strcmp(argv[i], "--rom") == 0 && i + 1 < argc && from_rl) { rom = argv[++i]; continue; }
        return 0;
    }
    wchar_t dir[MAX_PATH], exe[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL, dir, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return 0;
    for (int up = 0;; ++up) {           /* the setup program's folder, or the one above build\ */
        wchar_t *slash = wcsrchr(dir, L'\\');
        if (!slash || up == 2) return 0;
        *slash = 0;
        if (swprintf(exe, MAX_PATH, L"%ls\\snesmenu\\SCIVMenu.exe", dir) < 0) return 0;
        if (GetFileAttributesW(exe) != INVALID_FILE_ATTRIBUTES) break;
    }
    /* RecompLauncher keeps the game up to date itself. */
    if (!from_rl) ScivUpdateCheckOnStart(SNES_GAME_VERSION);   /* does not return when an update starts */
    SetEnvironmentVariableW(L"SNESRECOMP_UPDATE_CHECKED", L"1");
    STARTUPINFOW si = {sizeof si};
    PROCESS_INFORMATION pi;
    wchar_t cmd[MAX_PATH + 1100], wrom[1024] = L"";
    if (rom) MultiByteToWideChar(CP_UTF8, 0, rom, -1, wrom, 1024);
    if (wrom[0]) swprintf(cmd, MAX_PATH + 1100, L"\"%ls\" --rom \"%ls\"", exe, wrom);
    else swprintf(cmd, MAX_PATH + 1100, L"\"%ls\"", exe);
    if (!CreateProcessW(exe, cmd, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi)) {
        fprintf(stderr, "[menu] could not start the menu (error %lu); opening the launcher\n", GetLastError());
        return 0;
    }
    AllowSetForegroundWindow(pi.dwProcessId);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 1;
}
#endif

/* GLSL presets (assets/shaders) render only on the OpenGL presenter, so make
 * it this title's default. A fresh install starts with no shader: the plain
 * picture costs the GPU almost nothing, while a full-screen CRT preset made
 * weaker laptops drop frames. Whatever the player picks in the launcher is
 * saved to config.ini and left alone. */
static void ScivAfterConfig(void)
{
    if (g_config.renderer[0] == '\0') {
        strcpy(g_config.renderer, "opengl");
        g_config.output_method = kOutputMethod_OpenGL;
    }
    ScivUpdateCheckOnStart(SNES_GAME_VERSION);
}

static void ScivRomLoaded(const uint8_t *rom, size_t size) { (void)rom; (void)size; ScivAchStart(); }
static void ScivAfterFrame(const SnesDesktopHostFrameStats *stats) { (void)stats; ScivAchFrame(); }

static const SnesDesktopHostGame kGameHost = {
    .display_name        = "Super Castlevania IV",
    .window_title        = "Super Castlevania IV",
    .region              = SNESRECOMP_ROM_REGION,
    .rom_file            = SNESRECOMP_ROM_FILE,
    .expected_sha256_hex = SNESRECOMP_ROM_EXPECTED_SHA256,
    .expected_crc32_hex  = SNESRECOMP_ROM_EXPECTED_CRC32,
    .game_id             = SNESRECOMP_ROM_GAME_ID,
    .build_version       = SNES_GAME_VERSION,
    .game_info           = &kGameInfo,
    .num_players         = 1,
    .shader_supported    = 1,
    .after_config        = ScivAfterConfig,
    .on_rom_loaded       = ScivRomLoaded,
    .after_run_frame     = ScivAfterFrame,
    .on_shutdown         = ScivAchStop,
    /* The Uncensored hack and MSU-1 packs chosen in the launcher, applied
     * in memory: see sciv_patches.c. */
    .replace_rom         = ScivReplaceRom,
    .on_reset            = ScivPatchesOnReset,
#ifdef RECOMP_LAUNCHER
    .configure_launcher  = ScivConfigureLauncher,
#endif
    /* Battery-backed SRAM shows the launcher's SAVES panel. Super Castlevania
     * IV has none: progress is kept by passwords. */
    .sram_path           = NULL,
    /* Ctrl+L (or Select+L3) reopens the launcher mid-game; shader, scale,
     * volume and bindings apply on RESUME without a restart. */
    .in_game_launcher    = 1,
};

#ifdef _WIN32
/* Laptops with switchable graphics (NVIDIA Optimus, AMD PowerXpress) run an
 * unknown program on the integrated GPU, which cannot keep a full-screen
 * shader at 60 fps. The drivers read these exports from the executable and
 * pick the discrete GPU instead. */
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
#endif

#ifndef __ANDROID__
#undef main   /* desktop: keep plain main() even if SDL_main.h remapped it */
#endif
int main(int argc, char **argv)
{
#if defined(_WIN32) && !defined(SCIV_CONSOLE)
    ScivRedirectLogsToFile();
#endif
#ifdef _WIN32
    if (ScivOpenMenu(argc, argv)) return 0;
#endif
    return snesrecomp_desktop_main(&kGameHost, argc, argv);
}
