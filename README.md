# libpari-trap

Call a [PARI/GP](https://pari.math.u-bordeaux.fr/) library function with
PARI's error trap armed, from a program whose own runtime must not be unwound
by a C `longjmp`.

PARI reports errors with a `longjmp` to the error trap of the calling thread.
A program that embeds libpari from a language runtime (Julia, Python, Rust,
…) cannot let that `longjmp` unwind the runtime's frames, and cannot arm the
trap itself: `setjmp` must run in a C frame that stays alive for the whole
call. `libpari_trap()` is that frame. It arms `pari_CATCH`, calls the libpari
function through a pointer, and returns PARI's error number instead of
letting the error escape.

It also makes PARI errors safe on threads started with `pari_thread_start()`.
Without an armed trap, PARI (2.17, 2.19) handles such an error in
`mt_err_recover()`, which crashes on those threads.

Used by [LibPARI.jl](https://github.com/s-celles/LibPARI.jl), which needs it
for one PARI context per Julia thread.

## API

```c
#include <libpari_trap.h>   /* before <pari/pari.h> */
#include <pari/pari.h>

intptr_t status;
GEN x = (GEN) libpari_trap((void *) gp_read_str, LIBPARI_TRAP_NARGS_1, &status,
                           (intptr_t) "1/0", 0, 0, 0, 0, 0, 0, 0);
if (status == LIBPARI_TRAP_OK)
  output(x);
else if (status >= 0)                  /* a PARI error number, here e_INV */
  pari_printf("%s\n", pari_err2str(pari_err_last()));
```

- `libpari_trap(fn, nargs, &status, a0, …, a7)` calls `fn` with its first
  `nargs` arguments (`LIBPARI_TRAP_NARGS_0` … `LIBPARI_TRAP_NARGS_8`). It
  returns the result, or 0 on a PARI error. `status` is `LIBPARI_TRAP_OK`, a
  PARI error number (`enum err_list`, ≥ 0), or `LIBPARI_TRAP_BAD_NARGS`.
- Every argument is a pointer-sized integer (`intptr_t`): a `GEN` is a
  pointer, and PARI's word type `long` is pointer-sized on every platform
  (pari.h redefines it as `long long` on 64-bit Windows).
- `libpari_trap_abi_version()` returns `LIBPARI_TRAP_ABI_VERSION`. A caller
  loading the library at run time should check it before calling
  `libpari_trap()`.
- The calling thread needs a PARI context: the one `pari_init()` set up, or
  one started with `pari_thread_start()`.

Include `libpari_trap.h` (and any system header) **before** `pari/pari.h`.
On 64-bit Windows, `pari.h` does `#define long long long`, which breaks the
`long long` of system headers included after it.

## Build

Requires a C compiler, [meson](https://mesonbuild.com) and PARI's
development files (headers and libpari).

```sh
meson setup build                       # or: -Dpari_prefix=/path/to/pari
meson compile -C build
meson test -C build
meson install -C build
```

With [`just`](https://just.systems): `just test`, `just install`, and so on.
Set `PARI_PREFIX` if PARI is not where the compiler looks.

On Windows (MinGW), libpari_trap needs a libpari built with **emulated
TLS**, as `PARI_jll`'s is. PARI's error trap is a thread-local variable, and
Windows cannot export a native TLS variable from a DLL. With a libpari built
with native TLS, such as MSYS2's current package, no code outside
`libpari.dll` can arm the trap. The library is linked with `-shared-libgcc`,
to use the same emulated-TLS runtime as libpari.

The Julia package `PARI_jll` ships a prebuilt `libpari_trap` built from this
repository.

## Licence

GPL-2.0-or-later, the same as PARI. See [LICENSE](LICENSE).
