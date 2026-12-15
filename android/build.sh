#!/usr/bin/env bash
# No signing key is stored, generated or downloaded by this repository.
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
mode=${1:---unsigned}
case "$mode" in
  --unsigned) filename=Tini-unsigned.apk ;;
  --signed) filename=Tini.apk ;;
  *) echo 'Kullanım: bash android/build.sh [--unsigned|--signed] [hedef.apk]' >&2; exit 2 ;;
esac
output=$(realpath -m -- "${2:-$root/build/$filename}")
version=$(python3 "$root/tools/version.py")
sdk=${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}
: "${sdk:?ANDROID_SDK_ROOT veya ANDROID_HOME ayarlanmalı.}"
sdk=$(realpath -- "$sdk")
tools="$sdk/build-tools/36.0.0"
platform="$sdk/platforms/android-36/android.jar"
for file in "$platform" "$tools/aapt2" "$tools/lib/d8.jar" "$tools/core-lambda-stubs.jar" "$tools/zipalign" "$tools/apksigner"; do
  [[ -r "$file" ]] || { echo "Eksik SDK dosyası: $file" >&2; exit 2; }
done
if [[ "$mode" == '--signed' ]]; then
  key=$(realpath -- "${TINI_KEYSTORE:?TINI_KEYSTORE tanımlanmalı.}")
  pass=$(realpath -- "${TINI_PASSWORD_FILE:?TINI_PASSWORD_FILE tanımlanmalı.}")
  for secret in "$key" "$pass"; do
    [[ -f "$secret" && -r "$secret" && "$secret" != "$root/"* ]] || {
      echo 'Anahtarı ve parola dosyasını proje dışında sakla.' >&2; exit 2;
    }
  done
fi
cd "$root/android"
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mkdir -p "$work"/{gen,classes,dex,assets}
cp "$root/LICENSE" "$work/assets/LICENSE"
"$tools/aapt2" compile --dir app/res -o "$work/resources.zip"
"$tools/aapt2" link -I "$platform" -A "$work/assets" --manifest app/AndroidManifest.xml --java "$work/gen" \
  --min-sdk-version 26 --target-sdk-version 36 -o "$work/base.apk" "$work/resources.zip"
mapfile -d '' sources < <(find app/src "$work/gen" -name '*.java' -print0 | LC_ALL=C sort -z)
javac -J-Xmx220m -encoding UTF-8 -source 8 -target 8 -g:none -Xlint:unchecked \
  -bootclasspath "$platform" -classpath "$tools/core-lambda-stubs.jar:$platform" -d "$work/classes" "${sources[@]}"
python3 - "$work" <<'PY'
from pathlib import Path
from zipfile import ZipFile
import sys
work = Path(sys.argv[1]); classes = work / 'classes'
with ZipFile(work / 'in.jar','w') as archive:
    for f in sorted(classes.rglob('*.class')):
        archive.write(f, f.relative_to(classes))
PY
java -Xms32m -Xmx320m -cp "$tools/lib/d8.jar" com.android.tools.r8.D8 --release --min-api 26 \
  --lib "$platform" --output "$work/dex" "$work/in.jar"
python3 - "$work" <<'PY'
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
import sys
work = Path(sys.argv[1])
with ZipFile(work/'base.apk','a') as apk:
    for f in sorted((work/'dex').glob('classes*.dex')):
        apk.writestr(ZipInfo(f.name), f.read_bytes(), compress_type=ZIP_DEFLATED, compresslevel=9)
PY
"$tools/zipalign" -f -p 4 "$work/base.apk" "$work/aligned.apk"
result="$work/aligned.apk"
if [[ "$mode" == '--signed' ]]; then
  result="$work/signed.apk"
  "$tools/apksigner" sign --ks "$key" --ks-key-alias "${TINI_KEY_ALIAS:-tini}" --ks-pass "file:$pass" \
    --v1-signing-enabled true --v2-signing-enabled true --v3-signing-enabled true \
    --v4-signing-enabled false --out "$result" "$work/aligned.apk"
  "$tools/apksigner" verify --verbose --print-certs "$result"
else
  echo 'İmzasız deneme paketi oluşturuluyor. İmzalamadan kurulamaz veya yayımlanamaz.'
fi
"$tools/zipalign" -c 4 "$result"
mkdir -p "$(dirname "$output")"
cp "$result" "$output"
echo "Tını $version · Android → $output"
