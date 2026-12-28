#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
# Compile the bundled vitaGL in isolation. Never install into VitaSDK.
mkdir -p build
work=$(mktemp -d build/vitagl.XXXXXX)
trap 'rm -rf "$work"' EXIT
cp -R gl/Makefile gl/source "$work/"
"${MAKE:-make}" -C "$work" -B NO_SPLASHSCREEN=1 NO_DEBUG=1 ENABLE_LEGACY_PIPELINE=1
mv "$work/libvitaGL.a" build/libvitaGL.a
