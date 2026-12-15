#!/usr/bin/env bash
# 47 route checks, synthetic audio and optional drift simulation in the JVM.
set -euo pipefail
sdk=${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}
: "${sdk:?ANDROID_SDK_ROOT veya ANDROID_HOME ayarlanmalı.}"
sdk=$(realpath -- "$sdk")
cd "$(dirname "${BASH_SOURCE[0]}")"
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
javac -encoding UTF-8 --release 8 -cp "$sdk/platforms/android-36/android.jar" -d "$work" \
    app/src/tr/tini/usb/{Wire,SignalWatch,Reservoir,MediaRoute}.java tests/{LongStream,RouteCases,WirePeer}.java
java -Xmx48m -cp "$work" tr.tini.usb.RouteCases
java -Xmx64m -cp "$work" tr.tini.usb.LongStream "$@"
