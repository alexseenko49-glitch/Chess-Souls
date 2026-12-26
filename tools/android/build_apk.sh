#!/bin/bash
# Builds dist/ChessSouls-Android.apk (or $OUT) without Gradle.
# Needs: ANDROID_NDK (r27), ANDROID_BUILD_TOOLS (34), ANDROID_PLATFORM_JAR (android.jar), JDK 17+, cmake, ninja, ffmpeg, python3 + Pillow.
# ABIS="arm64-v8a x86_64" to add the emulator ABI. Signing: KEYSTORE/KEYSTORE_PASS, else a local debug key is created.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd); B=$ROOT/build-android; ABIS=${ABIS:-arm64-v8a}; BT=$ANDROID_BUILD_TOOLS; mkdir -p "$B" "$ROOT/dist"; cd "$ROOT"; OUT=${OUT:-$ROOT/dist/ChessSouls-Android.apk}
rm -rf "$B/apk/lib"
for abi in $ABIS; do
  cmake -S . -B "$B/$abi" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK/build/cmake/android.toolchain.cmake" -DANDROID_ABI=$abi -DANDROID_PLATFORM=android-26 -DANDROID_STL=c++_static -DCE_GLES=ON -DCMAKE_BUILD_TYPE=Release >/dev/null
  ninja -C "$B/$abi" -j"$(nproc)" ChessSouls | tail -1
  mkdir -p "$B/apk/lib/$abi"; "$ANDROID_NDK"/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip -o "$B/apk/lib/$abi/libchesssouls.so" "$B/$abi/libchesssouls.so"
done
if [ ! -f "$B/audio/index.txt" ] || [ engine/audio/synth.cpp -nt "$B/audio/index.txt" ]; then
  cmake -S . -B "$B/host" -G Ninja >/dev/null; ninja -C "$B/host" bake_audio | tail -1; mkdir -p "$B/audio"; "$B/host/bake_audio" "$B/audio"
  for f in "$B"/audio/*.wav; do ffmpeg -hide_banner -loglevel error -y -i "$f" -c:a libmp3lame -b:a 160k -write_xing 0 -id3v2_version 0 "${f%.wav}.mp3" & while [ "$(jobs -r | wc -l)" -ge 4 ]; do wait -n; done; done; wait; rm "$B"/audio/*.wav
fi
python3 tools/android/pack_assets.py "$ROOT" "$B/apk/assets" "$B/audio"
mkdir -p "$B/classes" "$B/dex"; javac -nowarn -source 11 -target 11 -cp "$ANDROID_PLATFORM_JAR" -d "$B/classes" tools/android/java/com/chesssouls/game/*.java 2>&1 | grep -v "^warning\|^[0-9]* warning\|JAVA_TOOL\|bootstrap" || true
"$BT/d8" --release --min-api 26 --lib "$ANDROID_PLATFORM_JAR" --output "$B/dex" "$B"/classes/com/chesssouls/game/*.class
"$BT/aapt2" compile --dir tools/android/res -o "$B/res.zip"; "$BT/aapt2" link -o "$B/base.apk" -I "$ANDROID_PLATFORM_JAR" --manifest tools/android/AndroidManifest.xml "$B/res.zip"
python3 - "$B" <<'P'
import sys,zipfile,os
b=sys.argv[1]; z=zipfile.ZipFile(b+'/base.apk','a',zipfile.ZIP_DEFLATED); z.write(b+'/dex/classes.dex','classes.dex')
for r,_,f in os.walk(b+'/apk'):
    for n in sorted(f):
        p=os.path.join(r,n); z.write(p,os.path.relpath(p,b+'/apk'),zipfile.ZIP_STORED if n.endswith(('.jpg','.png','.mp3')) else zipfile.ZIP_DEFLATED)
z.close()
P
"$BT/zipalign" -f -p 4 "$B/base.apk" "$B/aligned.apk"
KS=${KEYSTORE:-$HOME/.android/chesssouls-debug.keystore}; PASS=${KEYSTORE_PASS:-android}
if [ ! -f "$KS" ]; then mkdir -p "$(dirname "$KS")"; keytool -genkeypair -keystore "$KS" -storepass "$PASS" -keypass "$PASS" -alias chesssouls -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Chess Souls Debug" 2>/dev/null; fi
"$BT/apksigner" sign --ks "$KS" --ks-pass "pass:$PASS" --out "$OUT" "$B/aligned.apk"; rm -f "$OUT.idsig"
"$BT/apksigner" verify "$OUT"; ls -la "$OUT"
