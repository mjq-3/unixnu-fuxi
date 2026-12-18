#!/bin/bash
# Full-feature extras appended to Kerfand's standard package step (CI side).
set -euo pipefail
W=$(cd .. && pwd)                 # workspace root holding UniXNU / UniXNU-fuxi
OS=ios-27.0.1-24A446-v57ap
P="$W/UniXNU/out/fuxi/$OS/fuxi/payload/stage/EFI/UniXNU/Payloads"
REPO="$W/UniXNU-fuxi"
SDK="$(xcrun --sdk iphoneos --show-sdk-path || true)"
cd "$W"
mkdir -p backup/round999
cp -n "$P/kernel.macho.gpuaddon" backup/round999/gpuaddon.orig 2>/dev/null || true
cp -n "$P/kernel.macho.trustcache" backup/round999/trustcache.orig 2>/dev/null || true
ADDON=UniXNU/scripts/addon-add-dir.py

echo "== [extras] NativeMetal =="
mkdir -p work/ref
if [ ! -d work/ref/foxnm/.git ]; then
  git clone -q https://github.com/FoXLinne/NativeMetal.git work/ref/foxnm
  git -C work/ref/foxnm checkout -q 3ecd503b7ec309c5a8fe9100212345f0791092fe
fi
git -C work/ref/foxnm apply --whitespace=nowarn "$REPO/upstream-patches/NativeMetal.patch" || true
rm -rf work/nm-ios work/nm-host
mkdir -p work/nm-ios
cp -R "$REPO/scripts/nativemetal/." work/nm-ios/
cp -R work/nm-ios/host work/nm-host 2>/dev/null || true
for f in work/nm-ios/build-fox.py work/nm-ios/pack-fox.sh work/nm-ios/host/build.sh; do
  [ -f "$f" ] && sed -i '' "s#/Users/kerfand/UniXNU-Fuxi-iOS27#$W#g" "$f" || true
done
python3 work/nm-ios/build-fox.py || echo "[extras] build-fox failed"
zsh work/nm-ios/pack-fox.sh 999 || echo "[extras] pack-fox failed"

echo "== [extras] sensord =="
mkdir -p work/sensord/bin
K="$REPO/package"
if [ -f "$K/fuxi-logdump.m" ]; then
  xcrun clang -target arm64e-apple-ios17.0 -isysroot "$SDK" \
    -O2 -g0 -Wall -fobjc-arc -I"$K" "$K/fuxi-logdump.m" "$K/fuxi-sensord.m" \
    "$K/SensorsCompass.c" "$K/SensorsFixed.c" -framework Foundation -framework IOKit \
    -o work/sensord/bin/fuxi-logdump || echo "[extras] sensord compile failed"
fi

echo "== [extras] AppleID dylib =="
cat > work/libMobileGestalt.tbd <<'TBD'
--- !tapi-tbd
tbd-version: 4
targets: [ arm64e-ios ]
install-name: /usr/lib/libMobileGestalt.dylib
current-version: 1
compatibility-version: 1
exports:
  - targets: [ arm64e-ios ]
    symbols: [ _MGCopyAnswer ]
...
TBD
if [ -f "$K/FuxiAppleID.mm" ]; then
  xcrun clang++ -target arm64e-apple-ios17.0 -isysroot "$SDK" -dynamiclib -O2 -g0 \
    -Wall -Wextra -fobjc-arc -Wl,-not_for_dyld_shared_cache \
    -install_name /usr/lib/libFuxiAppleID.dylib \
    "$K/FuxiAppleID.mm" work/libMobileGestalt.tbd \
    -framework Foundation -framework Security -o work/libFuxiAppleID.dylib \
    || echo "[extras] appleid compile failed"
fi
if [ -f work/libFuxiAppleID.dylib ]; then
  codesign --force --sign - --pagesize 4096 --identifier org.unixnu.fuxi.appleid work/libFuxiAppleID.dylib || true
fi

echo "== [extras] fp-engines + AppleID into gpuaddon =="
mkdir -p work/fp-engines
if [ -d "$REPO/extras/fp-engines" ]; then cp -R "$REPO/extras/fp-engines/." work/fp-engines/ || true; fi
HASHES=""
if [ -f work/libFuxiAppleID.dylib ]; then
  H=$(codesign -dvvv work/libFuxiAppleID.dylib 2>&1 | sed -n 's/^CDHash=//p')
  echo "libFuxiAppleID cdhash=$H"
  python3 "$ADDON" backup/round999/gpuaddon.orig "$P/kernel.macho.gpuaddon" bluetooth-lib/libFuxiAppleID.dylib work/libFuxiAppleID.dylib || echo "[extras] add appleid failed"
  HASHES="$HASHES $H"
fi
if [ -f work/fp-engines/libCoreADI.so ]; then
  python3 "$ADDON" backup/round999/gpuaddon.orig "$P/kernel.macho.gpuaddon" fp-engines work/fp-engines || echo "[extras] add fp-engines failed"
fi
if [ -f work/sensord/bin/fuxi-logdump ]; then
  codesign --force --sign - --pagesize 4096 work/sensord/bin/fuxi-logdump || true
  H=$(codesign -dvvv work/sensord/bin/fuxi-logdump 2>&1 | sed -n 's/^CDHash=//p')
  echo "fuxi-logdump cdhash=$H"
  python3 "$ADDON" backup/round999/gpuaddon.orig "$P/kernel.macho.gpuaddon" wifi-bin/fuxi-logdump work/sensord/bin/fuxi-logdump || echo "[extras] add sensord failed"
  HASHES="$HASHES $H"
fi

echo "== [extras] camera HAL =="
if [ -f "$REPO/scripts/build-camera-hal.py" ]; then
  python3 "$REPO/scripts/build-camera-hal.py" work/fuxi-camera ios27 || echo "[extras] camera-hal build failed"
  if [ -f work/fuxi-camera/MediaCapture/ISP.mediacapture ]; then
    H=$(codesign -dvvv work/fuxi-camera/MediaCapture/ISP.mediacapture 2>&1 | sed -n 's/^CDHash=//p')
    echo "ISP.mediacapture cdhash=$H"
    python3 "$ADDON" backup/round999/gpuaddon.orig "$P/kernel.macho.gpuaddon" camera/MediaCapture work/fuxi-camera/MediaCapture || echo "[extras] add camera failed"
    HASHES="$HASHES $H"
  fi
fi

echo "== [extras] merge TrustCache mod6 =="
HASHES="$HASHES" python3 - <<'PY'
import os, struct
P="UniXNU/out/fuxi/ios-27.0.1-24A446-v57ap/fuxi/payload/stage/EFI/UniXNU/Payloads"
tc=open("backup/round999/trustcache.orig","rb").read()
assert struct.unpack_from("<I",tc,0)[0]==7
o6=struct.unpack_from("<I",tc,4+6*4)[0]; assert struct.unpack_from("<I",tc,o6)[0]==2
uuid=tc[o6+4:o6+20]; cnt=struct.unpack_from("<I",tc,o6+20)[0]; raw=tc[o6+24:o6+24+cnt*24]; assert len(tc)==o6+24+cnt*24
h={raw[i:i+20]:raw[i:i+24] for i in range(0,len(raw),24)}
n=0
for hx in os.environ.get("HASHES","").split():
    if len(hx)==40:
        hb=bytes.fromhex(hx); h[hb]=hb+bytes([2,0,0,0]); n+=1
open(P+"/kernel.macho.trustcache","wb").write(tc[:o6]+struct.pack("<I",2)+uuid+struct.pack("<I",len(h))+b"".join(h[k] for k in sorted(h)))
print("mod6",cnt,"->",len(h),"added",n)
PY

echo "== [extras] done =="
ls -la work/libFuxiAppleID.dylib work/sensord/bin 2>/dev/null || true
