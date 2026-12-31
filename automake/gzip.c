// SPDX-License-Identifier: MIT
// Streaming gzip filter for Automake's dist and distcheck recipes.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <zlib.h>

static int filter(FILE *input, int decode, int level)
{
    unsigned char in[16384], out[16384];
    z_stream z = {0};
    int rc = decode ? inflateInit2(&z, 31)
                    : deflateInit2(&z, level, Z_DEFLATED, 31, 8, Z_DEFAULT_STRATEGY);
    if (rc != Z_OK) return 1;
    for (;;) {
        if (!z.avail_in && !feof(input)) {
            z.next_in = in;
            z.avail_in = fread(in, 1, sizeof in, input);
            if (ferror(input)) { rc = Z_ERRNO; break; }
        }
        z.next_out = out;
        z.avail_out = sizeof out;
        rc = decode ? inflate(&z, Z_NO_FLUSH)
                    : deflate(&z, feof(input) ? Z_FINISH : Z_NO_FLUSH);
        size_t n = sizeof out - z.avail_out;
        if (fwrite(out, 1, n, stdout) != n) { rc = Z_ERRNO; break; }
        if (decode && rc == Z_STREAM_END) {
            if (!z.avail_in) {
                int c = fgetc(input);
                if (c == EOF) break;
                ungetc(c, input);
            }
            rc = inflateReset(&z);
        }
        if (rc != Z_OK) break;
    }
    if (decode) inflateEnd(&z);
    else deflateEnd(&z);
    return rc != Z_STREAM_END || ferror(input) || fflush(stdout);
}

int main(int argc, char **argv)
{
#ifndef GZIP_LEVEL
#define GZIP_LEVEL Z_DEFAULT_COMPRESSION
#endif
    int c, decode = 0, level = GZIP_LEVEL;
    if (argc == 2 && !strcmp(argv[1], "--version")) {
        printf("EFI64-DOS gzip filter (zlib %s)\n", zlibVersion());
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "--help")) {
        puts("gzip [-cdn1-9] [file ...]   read stdin or files and write stdout");
        return 0;
    }
    while ((c = getopt(argc, argv, "cdn123456789")) != -1) {
        if (c == 'd') decode = 1;
        else if (c >= '1' && c <= '9') level = c - '0';
        else if (c != 'c' && c != 'n') return 2;
    }
#ifdef DISABLE_GZIP_DECOMPRESS
    if (decode) { fputs("gzip: decompression disabled at build time\n",stderr); return 2; }
#endif
    do {
        const char *name = optind < argc ? argv[optind] : "-";
        FILE *in = strcmp(name, "-") ? fopen(name, "rb") : stdin;
        if (!in) { perror(name); return 1; }
        int rc = filter(in, decode, level);
        if (in != stdin) fclose(in);
        if (rc) { fprintf(stderr, "gzip: failed processing %s\n", name); return 1; }
    } while (++optind < argc);
    return 0;
}
