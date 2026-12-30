#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
VERSION="v0.1.3"
EDITION="full"
TARGET_MODE="device"

for arg in "$@"; do
    case "$arg" in
        --full) EDITION="full" ;;
        --lite) echo "[WARN] ZuLuxer has no Lite edition; building Full 16-DLL edition." >&2; EDITION="full" ;;
        --device) TARGET_MODE="device" ;;
        --sim) TARGET_MODE="sim" ;;
        *) echo "Unknown arg: $arg" >&2; exit 2 ;;
    esac
done

LITE_FLAG=OFF
APP_NAME="ZuLuxer"
MODULES=(
    "zumadllchecker.dll" "zumacustommap.dll" "zumacplxcredit.dll" "zumatestingkit.dll"
    "zumadisplay.dll" "zumareshandler.dll" "zumapriority.dll" "zumablends.dll"
    "zumapathattr.dll" "zumaextraoption.dll" "zumacolorblind.dll" "zumaerrorreport.dll"
    "zumaextraskin.dll" "zumacustompath.dll" "zumaextracolor.dll" "zumaluxorport.dll"
    "zumaextraadv.dll"
    "zumapopup.dll"
)

if [ "$TARGET_MODE" = "sim" ]; then
    SYSROOT="iphonesimulator"
    IOS_ARCH="$(uname -m)"
else
    SYSROOT="iphoneos"
    IOS_ARCH="arm64"
fi

DEPS_DIR="${ZC_IOS_DEPS_DIR:-$SCRIPT_DIR/deps/$TARGET_MODE}"
BUILD_DIR="$SCRIPT_DIR/build/${EDITION}_${TARGET_MODE}"
mkdir -p "$DEPS_DIR/lib" "$DEPS_DIR/include" "$BUILD_DIR"

SDK_PATH="$(xcrun --sdk "$SYSROOT" --show-sdk-path)"
CC_BIN="$(xcrun --sdk "$SYSROOT" -f clang)"
AR_BIN="$(xcrun --sdk "$SYSROOT" -f ar)"
RANLIB_BIN="$(xcrun --sdk "$SYSROOT" -f ranlib)"
MIN_VER_FLAG="-miphoneos-version-min=13.0"
[ "$TARGET_MODE" = "sim" ] && MIN_VER_FLAG="-mios-simulator-version-min=13.0"
COMMON_CFLAGS="-arch $IOS_ARCH -isysroot $SDK_PATH $MIN_VER_FLAG -O2"

build_static_deps() {
    local work="$SCRIPT_DIR/build/deps_src_${TARGET_MODE}"
    mkdir -p "$work"

    if [ ! -f "$DEPS_DIR/lib/libpng.a" ]; then
        echo "[DEPS] Building libpng static ($TARGET_MODE/$IOS_ARCH)..."
        curl -fsSL "https://download.sourceforge.net/libpng/libpng-1.6.43.tar.gz" -o "$work/libpng.tar.gz"
        tar -xzf "$work/libpng.tar.gz" -C "$work"
        cmake -S "$work/libpng-1.6.43" -B "$work/b_png" \
            -DCMAKE_SYSTEM_NAME=iOS \
            -DCMAKE_SYSTEM_PROCESSOR="$IOS_ARCH" \
            -DCMAKE_OSX_SYSROOT="$SYSROOT" \
            -DCMAKE_OSX_ARCHITECTURES="$IOS_ARCH" \
            -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
            -DCMAKE_INSTALL_PREFIX="$DEPS_DIR" \
            -DPNG_SHARED=OFF -DPNG_STATIC=ON -DPNG_TESTS=OFF -DPNG_EXECUTABLES=OFF -DPNG_ARM_NEON=off
        cmake --build "$work/b_png" --parallel
        cmake --install "$work/b_png"
    fi

    if [ ! -f "$DEPS_DIR/lib/libjpeg.a" ]; then
        echo "[DEPS] Building libjpeg-turbo static ($TARGET_MODE/$IOS_ARCH)..."
        curl -fsSL "https://github.com/libjpeg-turbo/libjpeg-turbo/releases/download/3.0.3/libjpeg-turbo-3.0.3.tar.gz" -o "$work/jpeg.tar.gz"
        tar -xzf "$work/jpeg.tar.gz" -C "$work"
        cmake -S "$work/libjpeg-turbo-3.0.3" -B "$work/b_jpeg" \
            -DCMAKE_SYSTEM_NAME=iOS \
            -DCMAKE_SYSTEM_PROCESSOR="$IOS_ARCH" \
            -DCMAKE_OSX_SYSROOT="$SYSROOT" \
            -DCMAKE_OSX_ARCHITECTURES="$IOS_ARCH" \
            -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
            -DCMAKE_INSTALL_PREFIX="$DEPS_DIR" \
            -DENABLE_SHARED=OFF -DENABLE_STATIC=ON -DWITH_SIMD=OFF -DWITH_TURBOJPEG=OFF
        cmake --build "$work/b_jpeg" --parallel
        cmake --install "$work/b_jpeg"
    fi

    if [ ! -f "$DEPS_DIR/lib/libgif.a" ]; then
        echo "[DEPS] Building giflib static ($TARGET_MODE/$IOS_ARCH)..."
        curl -fsSL "https://sourceforge.net/projects/giflib/files/giflib-5.2.2.tar.gz/download" -o "$work/gif.tar.gz"
        tar -xzf "$work/gif.tar.gz" -C "$work"
        (
            cd "$work/giflib-5.2.2"
            "$CC_BIN" $COMMON_CFLAGS -c dgif_lib.c egif_lib.c gifalloc.c gif_err.c gif_font.c gif_hash.c openbsd-reallocarray.c
            "$AR_BIN" rcs "$DEPS_DIR/lib/libgif.a" dgif_lib.o egif_lib.o gifalloc.o gif_err.o gif_font.o gif_hash.o openbsd-reallocarray.o
            "$RANLIB_BIN" "$DEPS_DIR/lib/libgif.a"
            cp -f gif_lib.h "$DEPS_DIR/include/"
        )
    fi

    if [ ! -f "$DEPS_DIR/lib/libfreetype.a" ]; then
        echo "[DEPS] Building FreeType static ($TARGET_MODE/$IOS_ARCH)..."
        curl -fsSL "https://download.savannah.gnu.org/releases/freetype/freetype-2.13.2.tar.gz" -o "$work/ft.tar.gz"
        tar -xzf "$work/ft.tar.gz" -C "$work"
        cmake -S "$work/freetype-2.13.2" -B "$work/b_ft" \
            -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
            -DCMAKE_SYSTEM_NAME=iOS \
            -DCMAKE_SYSTEM_PROCESSOR="$IOS_ARCH" \
            -DCMAKE_OSX_SYSROOT="$SYSROOT" \
            -DCMAKE_OSX_ARCHITECTURES="$IOS_ARCH" \
            -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
            -DCMAKE_INSTALL_PREFIX="$DEPS_DIR" \
            -DBUILD_SHARED_LIBS=OFF -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BZIP2=ON \
            -DFT_DISABLE_BROTLI=ON -DFT_DISABLE_PNG=ON -DFT_DISABLE_ZLIB=ON
        cmake --build "$work/b_ft" --parallel
        cmake --install "$work/b_ft"
    fi
}

build_static_deps

echo "=== Building $APP_NAME $VERSION for iOS ($TARGET_MODE/$IOS_ARCH) ==="
cmake -S "$SCRIPT_DIR" -B "$BUILD_DIR" \
    -DCMAKE_SYSTEM_NAME=iOS \
    -DCMAKE_SYSTEM_PROCESSOR="$IOS_ARCH" \
    -DCMAKE_OSX_SYSROOT="$SYSROOT" \
    -DCMAKE_OSX_ARCHITECTURES="$IOS_ARCH" \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
    -DCMAKE_BUILD_TYPE=Release \
    -DZUCOMPLELUXE_EDITION_LITE="$LITE_FLAG" \
    -DZC_IOS_DEPS_DIR="$DEPS_DIR"
cmake --build "$BUILD_DIR" --parallel

APP_BUNDLE="$BUILD_DIR/${APP_NAME}.app"
test -f "$APP_BUNDLE/$APP_NAME" || { echo "[ERROR] Missing built executable: $APP_BUNDLE/$APP_NAME" >&2; exit 1; }
mkdir -p "$APP_BUNDLE/fonts" "$APP_BUNDLE/assets/modules"
cp -f "$REPO_ROOT/res/fonts/"*.ttf "$APP_BUNDLE/fonts/" 2>/dev/null || true
for sub in images levels properties fonts; do
    if [ -d "$REPO_ROOT/assets/$sub" ]; then
        mkdir -p "$APP_BUNDLE/assets/$sub"
        cp -Rf "$REPO_ROOT/assets/$sub/." "$APP_BUNDLE/assets/$sub/"
    fi
done
for m in "${MODULES[@]}"; do
    [ -f "$REPO_ROOT/bin/modules/$m" ] && cp -f "$REPO_ROOT/bin/modules/$m" "$APP_BUNDLE/assets/modules/$m"
done

if [ "$TARGET_MODE" = "device" ]; then
    IPA_STAGE="$SCRIPT_DIR/build/ipa_${EDITION}"
    OUT_IPA="$SCRIPT_DIR/build/${APP_NAME}-${VERSION}-ios-arm64-64bit.ipa"
    rm -rf "$IPA_STAGE" "$OUT_IPA"
    mkdir -p "$IPA_STAGE/Payload"
    cp -Rf "$APP_BUNDLE" "$IPA_STAGE/Payload/${APP_NAME}.app"
    (cd "$IPA_STAGE" && zip -r -9 "$OUT_IPA" Payload >/dev/null)
    echo "=== Packaged unsigned/sideloadable IPA: $OUT_IPA ==="
else
    if command -v codesign >/dev/null 2>&1; then
        codesign --force --sign - "$APP_BUNDLE"
    fi
    echo "=== Built Simulator app: $APP_BUNDLE ==="
    echo "Install/launch via: xcrun simctl install booted '$APP_BUNDLE'"
fi
