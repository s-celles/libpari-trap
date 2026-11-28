# Main entry points for libpari-trap. `just` lists them.
# PARI is found by the C compiler, or under PARI_PREFIX (its include/, lib/).

pari_prefix := env_var_or_default("PARI_PREFIX", "")

# List the recipes
default:
    @just --list

# Configure the build directory
setup:
    meson setup build --reconfigure {{ if pari_prefix != "" { "-Dpari_prefix=" + pari_prefix } else { "" } }}

# Build the library and the tests
build: setup
    meson compile -C build

# Run the tests
test: build
    meson test -C build --print-errorlogs

# Install into PREFIX (default /usr/local)
install prefix="/usr/local": setup
    meson configure build -Dprefix={{prefix}}
    meson install -C build

# Remove the build directory
clean:
    rm -rf build
