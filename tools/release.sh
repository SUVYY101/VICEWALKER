#!/bin/bash
# release.sh <version> <output folder>: builds this checkout without any local path in the program and packs the zip for the releases page.
# Run it in a clean copy of the public repository (Git Bash; Visual Studio, CMake, cargo).
set -e
v="$1"; out="$(realpath -m "$2")"; [ -n "$v" ] && [ -n "$2" ] || { echo "release.sh <version> <folder>"; exit 1; }
cd "$(dirname "$0")/.."; [ ! -e third_party/rpf9crypt ] || { echo "not from the working copy: third_party/rpf9crypt is there"; exit 1; }
grep -q "\"$v\\\\0\"" src/app.rc || { echo "src/app.rc has another version than $v"; exit 1; }
home="$(cygpath -w "$USERPROFILE")"; here="$(cygpath -w "$PWD")"
export CARGO_ENCODED_RUSTFLAGS="$(printf -- '--remap-path-prefix=%s=home\x1f--remap-path-prefix=%s=src' "$home" "$here")" BUILD_DIR="$(cygpath -w "$out/build")"
mkdir -p "$out"; export VICEWALKER_NO_COPY=1; ./build.bat </dev/null > "$out/build.log" 2>&1 || { tail -20 "$out/build.log"; exit 1; }
grep -q "building without BCPack" "$out/build.log" && { echo "cargo is missing"; exit 1; }
ctest --test-dir "$out/build" -C Release --output-on-failure --no-tests=error || { echo "Regression tests failed; refusing to package."; exit 1; }
# nothing in the program may name a folder of this computer (also as two-byte text, hence without the zeros)
build="$out/build"
for exe in ViceWalker.exe vicewalker-vehicle-native.exe; do
    [ -f "$build/$exe" ] || { echo "Missing required runtime: $exe"; exit 1; }
    if tr -d '\000' < "$build/$exe" | LC_ALL=C grep -aoiE "[A-Za-z]:[\\/]+(users|a)[\\/][ -~]{0,60}|[\\/]$(basename "$(cygpath -u "$USERPROFILE")")[\\/][ -~]{0,60}" | sort -u | head -5 | grep .; then echo "$exe names folders of this computer"; exit 1; fi
done
p="$out/ViceWalker-$v"; [ ! -e "$p" ] && [ ! -e "$out/ViceWalker-$v-win64.zip" ] || { echo "Output already exists; choose a new folder."; exit 1; }; mkdir -p "$p/licences"
cp "$build/ViceWalker.exe" LeonidaWorld.cmd tools/make_tables.py LICENSE "$p/"
cp "$build/vicewalker-vehicle-native.exe" "$p/"
mkdir -p "$p/tools"
cp tools/vehicle_porter_blender.py tools/vehicle_porter_bridge.py tools/vehicle_porter_bake.py "$p/tools/"
if [ -f "$build/unicorn.dll" ]; then cp "$build/unicorn.dll" "$p/"; fi
cp -r data "$p/data"
pwin="$(cygpath -w "$p")"
powershell -NoProfile -ExecutionPolicy Bypass -File tools/package-docs.ps1 -Destination "$pwin" || exit 1
powershell -NoProfile -ExecutionPolicy Bypass -File tools/package-licenses.ps1 -Destination "$(cygpath -w "$p/licences")" || exit 1
powershell -NoProfile -ExecutionPolicy Bypass -File tools/check-release-layout.ps1 -PackageDirectory "$pwin" || exit 1
( cd "$out" && powershell -NoProfile -Command "Compress-Archive -Path 'ViceWalker-$v' -DestinationPath 'ViceWalker-$v-win64.zip'" && sha256sum "ViceWalker-$v-win64.zip" )
