#ifndef SCIV_ZIP_H
#define SCIV_ZIP_H
/* Reading patch files straight from a hack's .zip, so a player can choose
 * the zip romhacking.net gives them without unzipping it. Stored and
 * deflated entries only (what every hack zip uses); no ZIP64, no
 * encryption. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool ScivZipIsZip(const char *path);

/* Calls visit for every file entry whose name ends in one of the
 * extensions (e.g. ".ips", ".bps"; case ignored) and whose size is at most
 * max_size, with its bytes. The data is freed after the call returns.
 * Returns false when the file is not a readable zip. */
typedef void (*ScivZipVisit)(void *ud, const char *name, const uint8_t *data, size_t size);
bool ScivZipForEach(const char *zip_path, const char *const *exts, int ext_count,
                    size_t max_size, ScivZipVisit visit, void *ud);

/* The bytes of one entry (malloc'd; the caller frees), or NULL. */
uint8_t *ScivZipLoad(const char *zip_path, const char *entry, size_t *size);

#endif
