# pkgconf for EFI64-DOS

This port builds the upstream pkgconf 3.0.0 CLI and static library with
EFI64-DOS musl. The system build fetches the pinned source into
`pkgconf/upstream` if missing. Local sources stay untouched.

From a configured EFI64-DOS workspace, run

```sh
cmake --build cmake-build-debug --target pkgconf -j4
cmake --build cmake-build-debug --target installer-iso -j4
```

Setup installs the same native executable as `/usr/bin/pkgconf.exe` and
`/usr/bin/pkg-config.exe`. It installs `libpkgconf.a` in `/usr/lib64` and
the public headers under `/usr/include/pkgconf/libpkgconf`. Use
`#include <libpkgconf/libpkgconf.h>` with `pkg-config --cflags --libs libpkgconf`.

The build writes metadata to `cmake-build-debug/pkgconf/pkgconfig`.
The guest searches the lib, lib64 and share pkgconfig directories under
`/usr/local` first, then `/usr`. The shipped files go in `/usr/lib/pkgconfig`.
Use `guest_pc` in CMakeLists.txt for additional installed libraries and
list their paths in both system/packages.json and installer/INSTALL.LST.

The CLI adapter uses musl getopt_long_only and preserves upstream's
64-bit flag accumulation. Directory scanning uses SYS_LIST_NAMES with
the kernel's 1024-slot snapshot limit. A full snapshot reports EOVERFLOW
because the kernel does not distinguish an exact fit from truncation.
See upstream/COPYING for pkgconf's license.
