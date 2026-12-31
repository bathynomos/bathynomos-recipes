# shellcheck shell=bash disable=SC2154
# The screens before the game, for PortableMC, which has none: a program of this repository.

install_tools wayland wayland-protocols libxkbcommon mesa libglvnd pipewire fontconfig freetype2

sdl3
library sdl3_ttf https://github.com/libsdl-org/SDL_ttf/releases/download/release-3.2.2/SDL3_ttf-3.2.2.tar.gz \
    63547d58d0185c833213885b635a2c0548201cc8f301e6587c0be1a67e1e045d \
    -DBUILD_SHARED_LIBS=ON -DSDLTTF_VENDORED=OFF -DSDLTTF_HARFBUZZ=OFF -DSDLTTF_PLUTOSVG=OFF -DSDLTTF_SAMPLES=OFF
licences sdl3_ttf LICENSE.txt
fetch qrcodegen https://github.com/nayuki/QR-Code-generator/archive/refs/tags/v1.8.0.tar.gz \
    2ec0a4d33d6f521c942eeaf473d42d5fe139abcfa57d2beffe10c5cf7d34ae60
licences qrcodegen Readme.markdown

mkdir "$work/portablemc-screens"
cd "$work/portablemc-screens" || exit
# shellcheck disable=SC2046,SC2086
gcc -std=gnu17 $CFLAGS -Wall -Wextra -Werror -I"$work/qrcodegen/c" \
    /builds/portablemc-screens/src/portablemc-screens.c "$work/qrcodegen/c/qrcodegen.c" \
    $(pkg-config --cflags --libs sdl3 sdl3-ttf fontconfig) $LDFLAGS -o portablemc-screens
cp /LICENSE "$output/licences/GPL-3.0-or-later.txt"

install -D --target-directory="$output" portablemc-screens
shared_libraries libSDL3.so.0 libSDL3_ttf.so.0
