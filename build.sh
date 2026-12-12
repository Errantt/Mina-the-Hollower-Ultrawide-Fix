#!/bin/sh
# Builds MinaUltrawideFix.asi on Linux (needs: python3 + capstone + pyelftools, GNU as, mingw-w64 g++).
# 1. cave/MinaUltrawide.CT holds the patched game code (Cheat Engine Auto Assembler).
# 2. tools/ce2gas.py turns it into GNU as source, which is assembled to an object file.
# 3. tools/genhdr.py turns the object file and tools/patterns.json into src/cave_gen.h.
# 4. src/main.cpp finds the game addresses at startup, links the code and installs it.
# tools/genpat.py regenerates tools/patterns.json from a game exe (only needed after a game update).
set -e
mkdir -p build
python3 tools/ce2gas.py cave/MinaUltrawide.CT build/cave.s
as --64 -o build/cave.o build/cave.s
python3 tools/genhdr.py build/cave.o tools/patterns.json src/cave_gen.h
x86_64-w64-mingw32-g++ -O2 -std=c++17 -shared -static -static-libgcc -static-libstdc++ -s \
  -o build/MinaUltrawideFix.asi src/main.cpp
echo "built build/MinaUltrawideFix.asi"
x86_64-w64-mingw32-g++ -O2 -std=c++17 -shared -static -static-libgcc -static-libstdc++ -s -DPROXY_VERSION \
  -o build/version.dll src/main.cpp src/proxy_version.cpp src/version.def
echo "built build/version.dll"
