set -e
cd "$(dirname "$0")"
mkdir -p FreeBuds.app/Contents/MacOS
mkdir -p FreeBuds.app/Contents/Resources
renderer=$(mktemp -d /tmp/FreeBuds.XXXXXX)
trap 'rm -f "$renderer/render"; rmdir "$renderer"' EXIT
clang++ -O3 -std=c++17 -fblocks Render.cpp -framework CoreGraphics -framework ImageIO -framework CoreFoundation -o "$renderer/render"
(cd FreeBuds.app/Contents/Resources && "$renderer/render")
cp assets/FreeBuds.icns FreeBuds.app/Contents/Resources/
cp Info.plist FreeBuds.app/Contents/
clang -arch arm64 -arch x86_64 -mmacosx-version-min=13.0 -Werror=unguarded-availability-new -Oz -Wl,-dead_strip -fobjc-arc -framework Cocoa -framework ServiceManagement -framework IOBluetooth FreeBuds.m -o FreeBuds.app/Contents/MacOS/FreeBuds
codesign --force --sign - FreeBuds.app
FreeBuds.app/Contents/MacOS/FreeBuds --test
