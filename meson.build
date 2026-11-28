project('libpari-trap', 'c',
  version: '1.0.0',
  license: 'GPL-2.0-or-later',
  meson_version: '>= 0.60',
  default_options: ['warning_level=2', 'buildtype=release'])

cc = meson.get_compiler('c')

# PARI: found by the C compiler, or under -Dpari_prefix=DIR (its include/
# and lib/; bin/ too, where Windows keeps the import library).
pari_prefix = get_option('pari_prefix')
pari_inc = []
pari_dirs = []
pari_rpath = ''
if pari_prefix != ''
  pari_inc = include_directories(pari_prefix / 'include')
  pari_dirs = [pari_prefix / 'lib', pari_prefix / 'bin']
  pari_rpath = pari_prefix / 'lib'
endif
pari = cc.find_library('pari', dirs: pari_dirs, required: true)
if not cc.has_header('pari/pari.h', include_directories: pari_inc)
  error('pari/pari.h not found: install PARI\'s development files or pass -Dpari_prefix')
endif

# On Windows libpari reaches its thread-locals (the error trap included)
# through MinGW's emulated TLS from the shared libgcc: libpari_trap must use
# the same runtime, or it would arm its own copy of PARI's error trap.
link_args = []
if host_machine.system() == 'windows'
  link_args += '-shared-libgcc'
endif

inc = include_directories('include')

libpari_trap = shared_library('pari_trap', 'src/libpari_trap.c',
  include_directories: [inc, pari_inc],
  dependencies: pari,
  link_args: link_args,
  build_rpath: pari_rpath,
  version: meson.project_version(),
  soversion: '1',
  install: true)

install_headers('include/libpari_trap.h')

test_exe = executable('test_libpari_trap', 'tests/test_libpari_trap.c',
  include_directories: [inc, pari_inc],
  dependencies: [pari, dependency('threads')],
  link_with: libpari_trap,
  build_rpath: pari_rpath)
test('libpari_trap', test_exe, timeout: 120)
