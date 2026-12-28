# GNU nano for EFI64-DOS

This is a source port of GNU nano 9.4 (tiny configuration with built-in help
and multiple buffers). It uses musl and PDCursesMod. CMake retrieves the
[pinned upstream snapshot](https://github.com/madnight/nano/tree/1f4d391d5964fb50098dc911f2223e833845d8fa)
into the ignored upstream directory. The adaptation is in include/ and src/.

With the installed SDK, build from the workspace root using

```sh
cmake -S gnu/nano -B build/nano \
  -DCMAKE_TOOLCHAIN_FILE=/usr/local/efi64dos-sdk/lib/cmake/efi64dos/efi64dos-toolchain.cmake
cmake --build build/nano -j4
```

Run `nano notes.txt`. Use Ctrl+O and Enter to write, Ctrl+S to save a
named buffer, Ctrl+W for literal search, Ctrl+G for help and Ctrl+X to exit.
Use the keyboard driver with ASCII Ctrl shortcuts. Files are written through
the OS file API. A read-only boot ISO cannot store edits.

The port targets single-byte text. It omits regex search, directory browsing,
shell execution, temporary-file operations, POSIX signal handling and Unix
file permissions.

The combined GNU nano program uses GPL version 3 or later (see LICENSE). This
repository distributes source. The EFI64-DOS runtime is separately licensed.

## License

Original EFI64-DOS contributions use [GPL-2.0-only OR GPL-3.0-or-later](LICENSING.md), subject to the exceptions listed there.
