set -e
cd "$(dirname "$0")"
mkdir -p FreeBuds.app/Contents/MacOS
cp Info.plist FreeBuds.app/Contents/
clang -Oz -Wl,-dead_strip -fobjc-arc -framework Cocoa -framework IOBluetooth FreeBuds.m -o FreeBuds.app/Contents/MacOS/FreeBuds
codesign --force --sign - FreeBuds.app
FreeBuds.app/Contents/MacOS/FreeBuds --test
