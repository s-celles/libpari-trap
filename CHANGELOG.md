# Changelog

All notable changes to libpari-trap are documented in this file.

The format is based on
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project
adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html). The
calling convention has its own number, `LIBPARI_TRAP_ABI_VERSION`, which a
caller loading the library checks; it changes whenever that convention does.

## [Unreleased]

## [0.1.0]

### Added

- `libpari_trap()` calls a libpari function, with 0 to 8 pointer-sized
  arguments, with PARI's error trap armed, and reports PARI's error number
  in `status` instead of letting the error longjmp out.
- `libpari_trap_abi_version()` and `LIBPARI_TRAP_ABI_VERSION` (1).
- Named constants: `enum libpari_trap_nargs` (`LIBPARI_TRAP_NARGS_0` …
  `_8`, `LIBPARI_TRAP_MAX_ARGS`) and `enum libpari_trap_status`
  (`LIBPARI_TRAP_OK`, `LIBPARI_TRAP_BAD_NARGS`).
- A meson build, a C test suite (calls, errors, arities, and errors on
  threads started with `pari_thread_start()`), and CI on Linux (Ubuntu's
  libpari), macOS (Homebrew's) and Windows (PARI_jll's libpari, which uses
  emulated TLS: a Windows libpari with native TLS cannot export its error
  trap, so no external trap works with it).

This is the trampoline LibPARI.jl used to compile from
`src/libpari_trap.c`, moved to its own repository. The binary interface is
the same; an out-of-range `nargs` is now reported as
`LIBPARI_TRAP_BAD_NARGS` instead of being ignored.

[Unreleased]: https://github.com/s-celles/libpari-trap/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/s-celles/libpari-trap/releases/tag/v0.1.0
