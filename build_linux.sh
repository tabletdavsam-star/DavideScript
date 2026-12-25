#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
CXX="${CXX:-g++}"
"$CXX" -std=c++17 -O2 -Wall -Wextra -pedantic davidescript.cpp -o DavideScript
printf '\nBuild completata: %s/DavideScript\n' "$PWD"
