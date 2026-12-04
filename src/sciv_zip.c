/*
 * Super Castlevania IV -- patch files read from a hack's .zip.
 *
 * The central directory is read from the end of the file; each wanted entry
 * is then found through its local header and either copied (method 0) or
 * inflated (method 8) with ScivInflate (sciv_inflate.c).
 * Sizes and CRC-32 are checked; anything unexpected is skipped.
 */
#include "sciv_zip.h"

#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>

#include "sciv_inflate.h"

enum { kEocdSig = 0x06054b50u, kCentralSig = 0x02014b50u, kLocalSig = 0x04034b50u };

static uint32_t Le16(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8); }
static uint32_t Le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint32_t Crc32(const uint8_t *data, size_t size)
{
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (int k = 0; k < 8; ++k)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

static bool EndsWithI(const char *s, size_t n, const char *ext)
{
    const size_t e = strlen(ext);
    return n >= e && SDL_strncasecmp(s + n - e, ext, e) == 0;
}

bool ScivZipIsZip(const char *path)
{
    const size_t n = path ? strlen(path) : 0;
    return n && EndsWithI(path, n, ".zip");
}

/* One entry's bytes from the archive image, or NULL. */
static uint8_t *Extract(const uint8_t *zip, size_t zip_size, const uint8_t *cd, size_t *out_size)
{
    const uint32_t method = Le16(cd + 10);
    const uint32_t crc = Le32(cd + 16);
    const uint32_t csize = Le32(cd + 20);
    const uint32_t usize = Le32(cd + 24);
    const uint32_t local = Le32(cd + 42);
    if (Le16(cd + 8) & 1u) return NULL;                       /* encrypted */
    if ((size_t)local + 30 > zip_size || Le32(zip + local) != kLocalSig) return NULL;
    const size_t start = (size_t)local + 30 + Le16(zip + local + 26) + Le16(zip + local + 28);
    if (start > zip_size || csize > zip_size - start) return NULL;
    uint8_t *out = (uint8_t *)malloc(usize ? usize : 1);
    if (!out) return NULL;
    if (method == 0 && csize == usize) {
        memcpy(out, zip + start, usize);
    } else if (method == 8) {
        if (!ScivInflate(zip + start, csize, out, usize)) { free(out); return NULL; }
    } else {
        free(out);
        return NULL;
    }
    if (Crc32(out, usize) != crc) { free(out); return NULL; }
    *out_size = usize;
    return out;
}

/* Walks the central directory; for each entry calls fn(name, name_len, cd). */
typedef bool (*EntryFn)(void *ud, const uint8_t *zip, size_t zip_size,
                        const char *name, size_t name_len, const uint8_t *cd);

static bool Walk(const char *zip_path, EntryFn fn, void *ud)
{
    size_t size = 0;
    uint8_t *zip = (uint8_t *)SDL_LoadFile(zip_path, &size);
    if (!zip) return false;
    bool ok = false;
    if (size >= 22) {
        size_t eocd = SIZE_MAX;
        const size_t lowest = size > 22 + 0xFFFF ? size - 22 - 0xFFFF : 0;
        for (size_t p = size - 22 + 1; p-- > lowest;)
            if (Le32(zip + p) == kEocdSig) { eocd = p; break; }
        if (eocd != SIZE_MAX) {
            const uint32_t count = Le16(zip + eocd + 10);
            size_t at = Le32(zip + eocd + 16);
            ok = true;
            for (uint32_t i = 0; i < count; ++i) {
                if (at + 46 > size || Le32(zip + at) != kCentralSig) { ok = false; break; }
                const size_t nl = Le16(zip + at + 28);
                const size_t next = at + 46 + nl + Le16(zip + at + 30) + Le16(zip + at + 32);
                if (next > size) { ok = false; break; }
                if (!fn(ud, zip, size, (const char *)(zip + at + 46), nl, zip + at)) break;
                at = next;
            }
        }
    }
    SDL_free(zip);
    return ok;
}

typedef struct ForEachCtx {
    const char *const *exts;
    int ext_count;
    size_t max_size;
    ScivZipVisit visit;
    void *ud;
} ForEachCtx;

static bool ForEachEntry(void *ud, const uint8_t *zip, size_t zip_size,
                         const char *name, size_t nl, const uint8_t *cd)
{
    ForEachCtx *c = (ForEachCtx *)ud;
    bool wanted = false;
    for (int i = 0; i < c->ext_count && !wanted; ++i) wanted = EndsWithI(name, nl, c->exts[i]);
    if (!wanted || nl >= 1024 || Le32(cd + 24) > c->max_size) return true;
    char entry[1024];
    memcpy(entry, name, nl);
    entry[nl] = '\0';
    size_t n = 0;
    uint8_t *data = Extract(zip, zip_size, cd, &n);
    if (data) {
        c->visit(c->ud, entry, data, n);
        free(data);
    }
    return true;
}

bool ScivZipForEach(const char *zip_path, const char *const *exts, int ext_count,
                    size_t max_size, ScivZipVisit visit, void *ud)
{
    ForEachCtx c = { exts, ext_count, max_size, visit, ud };
    return Walk(zip_path, ForEachEntry, &c);
}

typedef struct LoadCtx {
    const char *entry;
    uint8_t *data;
    size_t size;
} LoadCtx;

static bool LoadEntry(void *ud, const uint8_t *zip, size_t zip_size,
                      const char *name, size_t nl, const uint8_t *cd)
{
    LoadCtx *c = (LoadCtx *)ud;
    if (nl != strlen(c->entry) || memcmp(name, c->entry, nl) != 0) return true;
    c->data = Extract(zip, zip_size, cd, &c->size);
    return false;   /* found: stop */
}

uint8_t *ScivZipLoad(const char *zip_path, const char *entry, size_t *size)
{
    LoadCtx c = { entry, NULL, 0 };
    Walk(zip_path, LoadEntry, &c);
    if (c.data) *size = c.size;
    return c.data;
}
