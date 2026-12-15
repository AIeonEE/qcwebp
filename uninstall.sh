#!/bin/sh
set -eu
prefix=${PREFIX:-"$HOME/.local"}
rm -f -- "$prefix/bin/qcwebp" "$prefix/share/applications/qcwebp.desktop" \
    "$prefix/share/icons/hicolor/scalable/apps/qcwebp.svg"
for size in 48 64 128 256; do
    rm -f -- "$prefix/share/icons/hicolor/${size}x${size}/apps/qcwebp.png"
done
if command -v update-desktop-database >/dev/null && [ -d "$prefix/share/applications" ]; then
    update-desktop-database "$prefix/share/applications"
fi
