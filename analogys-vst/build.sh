#!/bin/bash
# Compile le VST3 Windows et son installeur depuis Linux (Ubuntu/Debian ou WSL).
# sudo apt install git cmake ninja-build g++ g++-mingw-w64-x86-64-posix nsis zip
set -e
cd "$(dirname "$0")"
if [ ! -d dpf ]; then
  git init -q dpf
  git -C dpf fetch -q --depth 1 https://github.com/DISTRHO/DPF b2db699be0a10fb06690313ac5e097bfb4fe5d66
  git -C dpf checkout -q FETCH_HEAD
  git -C dpf submodule update -q --init --recursive --depth 1
fi
# tests du moteur audio, en natif
g++ -std=c++17 -O2 -w -fno-lifetime-dse -Isrc tests/test_engine.cpp src/Engine.cpp src/Fx*.cpp -o test_engine
./test_engine
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=mingw.cmake
cmake --build build --target Analogys-vst3
mkdir -p dist
makensis -V2 -DBUNDLE="$PWD/build/bin/Analogys.vst3" -DOUT="$PWD/dist/Analogys-1.0.0-Setup.exe" installer/analogys.nsi
cp installer/licences.txt build/bin/
rm -f dist/Analogys-1.0.0-VST3.zip
(cd build/bin && zip -qr ../../dist/Analogys-1.0.0-VST3.zip Analogys.vst3 licences.txt)
ls -l dist
