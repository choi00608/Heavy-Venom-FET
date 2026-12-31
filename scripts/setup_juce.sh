#!/bin/sh
# Restore the pinned SDK before CMake computes the product fingerprint.
set -eu
cd "$(dirname "$0")/.."
sdk=JUCE-9.0.5
hash=d92207f51ba728d3d195b6d5e93ecd049717a915fc250ff6844c32ea7272315a
if [ -d "vendor/$sdk" ]; then
    for item in CMakeLists.txt LICENSE.md modules extras/Build; do
        test -e "vendor/$sdk/$item" || { echo "Incomplete SDK in vendor/$sdk" >&2; exit 1; }
    done
    echo "Using existing vendor/$sdk"
    exit 0
fi
mkdir -p vendor
work=$(mktemp -d vendor/.juce.XXXXXX)
trap 'rm -rf "$work"' EXIT
if [ "$#" -eq 1 ]; then
    cp "$1" "$work/juce.tar.gz"
else
    curl -fL --proto '=https' --proto-redir '=https' --retry 2 \
      https://github.com/juce-framework/JUCE/archive/refs/tags/9.0.5.tar.gz -o "$work/juce.tar.gz"
fi
printf '%s  %s\n' "$hash" "$work/juce.tar.gz" | shasum -a 256 -c -
tar -xzf "$work/juce.tar.gz" -C "$work"
test -f "$work/$sdk/CMakeLists.txt"
mv "$work/$sdk" vendor/
