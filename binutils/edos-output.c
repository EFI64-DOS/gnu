// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
// Included in ldmain.c. BFD has already resolved COFF symbols and built
// the PE base relocation directory. Only the EDOS image leaves the linker.
#include "edos.h"

static uint16_t ed16(const unsigned char *p) {
  return p[0] | ((unsigned)p[1] << 8);
}
static uint32_t ed32(const unsigned char *p) {
  return ed16(p) | ((uint32_t)ed16(p + 2) << 16);
}
static int ed_compare(const void *a, const void *b) {
  uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b;
  return (x > y) - (x < y);
}

static void edos_finish(const char *path) {
  FILE *f = fopen(path, "rb");
  unsigned char dos[64], pe[264], sec[40];
  EdosExecHeader h = {0};
  unsigned char *opt = pe + 24;
  if (!f || fread(dos, 1, sizeof dos, f) != sizeof dos ||
      memcmp(dos, "MZ", 2) || fseek(f, ed32(dos + 60), SEEK_SET) ||
      fread(pe, 1, sizeof pe, f) != sizeof pe || memcmp(pe, "PE\0\0", 4) ||
      ed16(pe + 4) != 0x8664 || ed16(pe + 20) != 240 ||
      (ed16(pe + 22) & 0x2000) || ed16(opt) != 523 || ed32(opt + 184) ||
      ed32(opt + 216))
    fatal(_("%P: expected a static x86-64 image without TLS\n"));

  if (ed16(pe + 22) & 1)
    fatal(_("%P: EDOS requires base relocations enabled\n"));
  h.magic = EDOS_MAGIC;
  h.version = EDOS_VERSION;
  h.flags = EDOS_FLAG_PIE | EDOS_FLAG_SPLIT | EDOS_FLAG_OS_API |
            EDOS_FLAG_NEEDS_FPU | EDOS_FLAG_CONSOLE;
  h.stack_size = 4 << 20;
  h.entry_offset = ed32(opt + 16);
  h.preferred_base = ed32(opt + 24) | ((uint64_t)ed32(opt + 28) << 32);
  h.mem_size = ed32(opt + 56);
  if (!h.mem_size || h.mem_size > EDOS_MAX_IMAGE)
    fatal(_("%P: invalid EDOS image size\n"));
  unsigned char *image = xcalloc(1, h.mem_size);
  uint32_t writable = h.mem_size, previous = 0;
  bool entry = false;
  for (unsigned i = 0; i < ed16(pe + 6); ++i) {
    if (fread(sec, 1, sizeof sec, f) != sizeof sec)
      fatal(_("%P: truncated section table\n"));
    uint32_t rva = ed32(sec + 12), size = ed32(sec + 8);
    uint32_t n = ed32(sec + 16), flags = ed32(sec + 36);
    if (!size || (flags & 0x02000000 && memcmp(sec, ".reloc", 6)))
      continue;
    if (rva < previous || rva > h.mem_size || size > h.mem_size - rva)
      fatal(_("%P: invalid EDOS section layout\n"));
    previous = rva + size;
    if (flags & 0x20000000) {
      h.reserved = (previous + 4095u) & ~4095u;
      if (h.entry_offset >= rva && h.entry_offset < previous)
        entry = true;
    }
    if ((flags & 0x80000000) && rva < writable)
      writable = rva;
    if (n > size)
      n = size;
    if (!n)
      continue;
    long next = ftell(f);
    if (next < 0 || fseek(f, ed32(sec + 20), SEEK_SET) ||
        fread(image + rva, 1, n, f) != n || fseek(f, next, SEEK_SET))
      fatal(_("%P: cannot read section contents\n"));
    if (memcmp(sec, ".reloc", 6) && memcmp(sec, ".idata", 6))
      h.file_size = rva + n;
  }
  fclose(f);
  if (!entry || h.reserved > writable)
    fatal(_("%P: invalid entry or writable code in EDOS image\n"));
  if (h.file_size < h.reserved)
    h.file_size = h.reserved;
  h.reloc_offset = sizeof h + h.file_size;

  // The default i386pep script emits a zero-filled import terminator.
  uint32_t p = ed32(opt + 120), len = ed32(opt + 124);
  if (p > h.mem_size || len > h.mem_size - p)
    fatal(_("%P: invalid import directory\n"));
  for (unsigned i = 0; i < len; ++i)
    if (image[p + i])
      fatal(_("%P: EDOS does not support Windows imports\n"));

  p = ed32(opt + 152);
  len = ed32(opt + 156);
  if (p > h.mem_size || len > h.mem_size - p)
    fatal(_("%P: invalid relocation directory\n"));
  uint64_t *sites = xmalloc((len / 2 + 1) * sizeof *sites);
  for (uint32_t end = p + len; p < end;) {
    if (end - p < 8)
      fatal(_("%P: truncated relocation block\n"));
    uint64_t page = ed32(image + p);
    uint32_t n = ed32(image + p + 4);
    if (n < 8 || (n & 1) || n > end - p)
      fatal(_("%P: invalid relocation block\n"));
    for (unsigned i = 8; i < n; i += 2) {
      unsigned a = ed16(image + p + i);
      if (!(a >> 12))
        continue;
      uint64_t site = page + (a & 4095);
      if ((a >> 12) != 10 || site + 8 > h.file_size)
        fatal(_("%P: EDOS requires initialized DIR64 relocation sites\n"));
      sites[h.reloc_count++] = site;
    }
    p += n;
  }
  qsort(sites, h.reloc_count, sizeof *sites, ed_compare);
  for (unsigned i = 1; i < h.reloc_count; ++i)
    if (sites[i] < sites[i - 1] + 8)
      fatal(_("%P: overlapping EDOS relocations\n"));
  f = fopen(path, "wb");
  if (!f || fwrite(&h, 1, sizeof h, f) != sizeof h ||
      fwrite(image, 1, h.file_size, f) != h.file_size ||
      fwrite(sites, sizeof *sites, h.reloc_count, f) != h.reloc_count ||
      fclose(f))
    fatal(_("%P: failed writing EDOS output\n"));
  free(sites);
  free(image);
}
