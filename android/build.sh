#!/bin/sh
# Build and sign the Pixelblock APK without Gradle. Needs the Android NDK,
# build-tools (aapt2, zipalign, apksigner) and a platform android.jar.
#
#   ANDROID_NDK=/path/to/android-ndk-r27c
#   ANDROID_BUILD_TOOLS=/path/to/build-tools
#   ANDROID_JAR=/path/to/platforms/android-35/android.jar
#   PIXELBLOCK_KEYSTORE=/path/to/pixelblock.p12  (PKCS12, password in PIXELBLOCK_STOREPASS)
set -eu

root=$(cd "$(dirname "$0")" && pwd)
cd "$root"

: "${ANDROID_NDK:?set ANDROID_NDK to the NDK root}"
: "${ANDROID_BUILD_TOOLS:?set ANDROID_BUILD_TOOLS to a build-tools directory}"
: "${ANDROID_JAR:?set ANDROID_JAR to platforms/android-XX/android.jar}"
ndk=$ANDROID_NDK
buildTools=$ANDROID_BUILD_TOOLS
androidJar=$ANDROID_JAR
shared=${PIXELBOY_SHARED:-$root/../desktop/src}
versionName=$(sed -n 's/.*android:versionName="\([^"]*\)".*/\1/p' AndroidManifest.xml)
versionCode=$(sed -n 's/.*android:versionCode="\([^"]*\)".*/\1/p' AndroidManifest.xml)
minSdk=$(sed -n 's/.*android:minSdkVersion="\([^"]*\)".*/\1/p' AndroidManifest.xml)
targetSdk=$(sed -n 's/.*android:targetSdkVersion="\([^"]*\)".*/\1/p' AndroidManifest.xml)

toolchain=$ndk/toolchains/llvm/prebuilt/linux-x86_64
api=23
out=build
rm -rf "$out"
mkdir -p "$out/lib"

echo "== native libraries =="
for abi in arm64-v8a armeabi-v7a x86_64; do
    case $abi in
        arm64-v8a) target=aarch64-linux-android$api ;;
        armeabi-v7a) target=armv7a-linux-androideabi$api ;;
        x86_64) target=x86_64-linux-android$api ;;
    esac
    mkdir -p "$out/lib/$abi"
    "$toolchain/bin/${target}-clang" -c -O2 -DANDROID -I"$ndk/sources/android/native_app_glue" \
        "$ndk/sources/android/native_app_glue/android_native_app_glue.c" \
        -o "$out/lib/$abi/android_native_app_glue.o"
    "$toolchain/bin/${target}-clang++" -std=c++17 -O2 -fPIC -shared \
        -I"$root/src" -I"$shared" -I"$ndk/sources/android/native_app_glue" \
        -static-libstdc++ \
        src/main.cpp "$out/lib/$abi/android_native_app_glue.o" \
        -o "$out/lib/$abi/libpixelblock.so" \
        -Wl,-soname,libpixelblock.so -landroid -llog -lOpenSLES
    rm -f "$out/lib/$abi/android_native_app_glue.o"
done

echo "== resources =="
python3 tools/make_icons.py
"$buildTools/aapt2" compile --dir res -o "$out/resources.zip"
"$buildTools/aapt2" link -o "$out/base.apk" \
    -I "$androidJar" \
    --manifest AndroidManifest.xml \
    "$out/resources.zip" \
    --min-sdk-version "$minSdk" --target-sdk-version "$targetSdk" \
    --version-code "$versionCode" --version-name "$versionName"

echo "== package =="
cp "$out/base.apk" "$out/unsigned.apk"
(cd "$out" && zip -q -0 -r unsigned.apk lib)
"$buildTools/zipalign" -f -p 4 "$out/unsigned.apk" "$out/aligned.apk"

keystore=${PIXELBLOCK_KEYSTORE:-$root/keys/pixelblock.p12}
storepass=${PIXELBLOCK_STOREPASS:-pixelblock}
"$buildTools/apksigner" sign \
    --ks "$keystore" --ks-type PKCS12 --ks-key-alias pixelblock \
    --ks-pass "pass:$storepass" \
    --min-sdk-version "$minSdk" \
    --out "pixelblock-$versionName.apk" "$out/aligned.apk"
"$buildTools/apksigner" verify --min-sdk-version "$minSdk" "pixelblock-$versionName.apk"

echo "APK: $root/pixelblock-$versionName.apk"
