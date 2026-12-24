#!/bin/sh
# Builds the scripted render test against the native plugin build and runs it.
# Run from the project folder after: python3 ../mpc-plugin-builder-sdk/tools/build.py .
set -e
cd "$(dirname "$0")/.."
# The screen file must not hold a fixed list of progression names: they depend on the preset's Style
if grep -q '"Doo-Wop"' skins/TUI.json; then echo "FAIL: progression names are baked into skins/TUI.json"; exit 1; fi
SDK=../mpc-plugin-builder-sdk
c++ -std=c++17 -O2 -I"$SDK/framework" -o build/script_test test/script_test.cpp
# The fixture folder stands in for the plugin folder, so Content/Progressions holds the test files
MPC_PLUGIN_FOLDER="$PWD/test/fixture" ./build/script_test build/native/chord-stage.dylib build/script.wav build/sounds.wav
