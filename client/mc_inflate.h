// Minimal standalone C99 RFC1951 raw DEFLATE decompressor (for reading local MC .jar ZIP entries).
#ifndef MC_INFLATE_H
#define MC_INFLATE_H

#include <stddef.h>
#include <stdint.h>

// Decompress raw DEFLATE stream src[0..src_len) into dst[0..dst_cap). Returns bytes written, or -1 on error.
int mc_inflate_raw(const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_cap);

#endif
