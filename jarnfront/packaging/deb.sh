#!/bin/sh
set -eu
[ "$(uname -m)" = x86_64 ] || { echo "Debianpaketet kräver amd64"; exit 1; }
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
mkdir -p "$d/DEBIAN"
cat > "$d/DEBIAN/control" <<'CONTROL'
Package: jarnfront
Version: 0.3.0-1
Architecture: amd64
Maintainer: Jarnfront <jarnfront@localhost.invalid>
Section: games
Priority: optional
Depends: libc6 (>= 2.41), libstdc++6 (>= 14), libgcc-s1, libsdl2-2.0-0, libcairo2, fonts-dejavu-core
Description: Turn-based hex strategy game and scenario editor in Swedish
 Four battles, a three-battle campaign, hotseat and a local AI. Includes a map editor
 and the software sources for rebuilding this preview.
CONTROL
install -Dm755 jarnfront "$d/usr/bin/jarnfront"
install -Dm644 packaging/jarnfront.desktop "$d/usr/share/applications/jarnfront.desktop"
install -Dm644 packaging/jarnfront.svg "$d/usr/share/icons/hicolor/scalable/apps/jarnfront.svg"
for f in scenarios/*.front campaign/*.front; do install -Dm644 "$f" "$d/usr/share/jarnfront/$f"; done
doc="$d/usr/share/doc/jarnfront"
for f in README.md SCENARIER.md ANALYS.md; do install -Dm644 "$f" "$doc/$f"; done
tar --exclude='*.o' --exclude='*.d' -czf "$doc/source.tar.gz" src tests packaging Makefile scenarios campaign *.md
dpkg-deb --root-owner-group -Zxz --build "$d" jarnfront_0.3.0-1_amd64.deb
