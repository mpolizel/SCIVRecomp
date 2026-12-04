#ifndef SCIV_INFLATE_H
#define SCIV_INFLATE_H
/* Raw DEFLATE (RFC 1951) decoding into a buffer of known size, for the
 * entries of a hack's .zip. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Decodes the stream in[0..in_size) into out, which must come out exactly
 * out_size bytes long. False on any malformed or truncated input. */
bool ScivInflate(const uint8_t *in, size_t in_size, uint8_t *out, size_t out_size);

#endif
