zig build-obj src/main.zig \
    -target arm-linux-android \
    -O ReleaseFast \
    -fPIC \
    -femit-bin=build/valia.o


"$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/bin/armv7a-linux-androideabi26-clang" \
    -shared \
    -fPIC \
    src/platform/android_bridge.c \
    build/valia.o \
    -landroid \
    -lEGL \
    -lGLESv3 \
    -llog \
    -o build/libvalia.so

file build/libvalia.so

readelf -d build/libvalia.so | grep NEEDED

mkdir -p build/apk/lib/armeabi-v7a

cp build/libvalia.so build/apk/lib/armeabi-v7a/

"$BUILD_TOOLS/aapt2" link \
    -o build/apk/valia-unsigned.apk \
    --manifest android/AndroidManifest.xml \
    -I "$ANDROID_JAR"

cd build/apk

zip -q -0 valia-unsigned.apk \
    lib/armeabi-v7a/libvalia.so

cd ../..

"$BUILD_TOOLS/zipalign" \
    -f -P 16 -v 4 \
    build/apk/valia-unsigned.apk \
    build/apk/valia-aligned.apk

keytool -genkeypair \
    -keystore build/apk/valia-debug.keystore \
    -alias valia-debug \
    -keyalg RSA \
    -keysize 2048 \
    -validity 10000

"$BUILD_TOOLS/apksigner" sign \
    --ks build/apk/valia-debug.keystore \
    --ks-key-alias valia-debug \
    --out build/apk/valia.apk \
    build/apk/valia-aligned.apk

"$BUILD_TOOLS/apksigner" verify \
    --verbose \
    build/apk/valia.apk

adb install -r build/apk/valia.apk

adb shell am force-stop mg.lahatra3.valia

adb shell am start \
    -n mg.lahatra3.valia/android.app.NativeActivity

adb logcat -c