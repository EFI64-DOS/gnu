# GNU Wget HTTPS subset for EFI64-DOS

Setup installs the freestanding client in /bin/wget.exe.

    wget https://example.com/
    wget -qO- https://example.com/
    wget -O /tmp/page.html https://example.com/
    wget --spider https://example.com/

Supports a single HTTPS URL with a DNS name on port 443, up to ten HTTPS
redirects, chunked responses, -q, -O, --spider, --help and --version.
The OS TLS service validates the server and hostname with the system CA file.
The request limit is 2047 bytes and the entire response must fit in 8 MiB.
Implicit output uses exclusive creation. Explicit -O opens the file only
after a successful response. No recursive retrieval, resume, proxy, FTP,
plain HTTP, authentication, or certificate verification bypass.

## Build

    edos-tcc -nostdlib -Isrc src/wget.c -o WGET.EXE

Only the four files under src are required. This port supplies its own
entry point and uses the EDOS syscall ABI for file I/O and TLS IPC.
It links neither the SDK runtime nor a TLS library.

## Sources and license

The combined GNU Wget program is GPL-3.0-or-later. See COPYING and the additional permission in the source
notices. The HTTP serializer, header/status parser, and URI merger come
from [GNU Wget](https://github.com/mirror/wget/tree/8775506f632f14404e4755dbae679dea07abf12a).
To regenerate src/http.h and src/url.h from that revision, clone
https://github.com/mirror/wget into upstream and run python3 extract.py.
The EDOS command line, transport and freestanding support are in wget.c and port.h.

## License

Original EFI64-DOS contributions use [GPL-2.0-only OR GPL-3.0-or-later](LICENSE), subject to the exceptions listed there.
