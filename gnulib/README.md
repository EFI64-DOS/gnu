# Gnulib modules for EFI64-DOS

The combined build creates the static gnu_port target for GNU Coreutils.
It builds safe and full reads and writes, basename, dirname, trailing slash
handling and symbolic mode parsing from the pinned Gnulib tree. Only the
selected modules are configured. The EDOS account lookup in src is also
used by Bash.

CMake fetches missing upstream files. Changes to allocation includes are
applied in the build directory. See each upstream file for GPL or LGPL
terms and upstream/doc/COPYING* for license texts. LICENSE applies to
original port code.
