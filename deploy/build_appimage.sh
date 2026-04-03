#!/bin/bash
# build_appimage.sh — Build Linux AppImage for BLACKBOY Studio OS
set -e
APPDIR="BBStudioOS.AppDir"
mkdir -p "$APPDIR/usr/bin" "$APPDIR/usr/lib" "$APPDIR/usr/share/applications" "$APPDIR/usr/share/icons"

cp "$(which BBStudioOS)" "$APPDIR/usr/bin/"
cp "$(which BBStudioServer)" "$APPDIR/usr/bin/"
cp bbstudioos.desktop "$APPDIR/"
cp logo.png "$APPDIR/"

# Deploy Qt libs
linuxdeployqt "$APPDIR/usr/bin/BBStudioOS" -appimage -qmake=qmake6 \
  -extra-plugins=sqldrivers/libqsqlite.so,imageformats/libqsvg.so

echo "AppImage built: BBStudioOS-x86_64.AppImage"
