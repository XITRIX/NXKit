#!/bin/sh
# Build the matching release/trivial-ABI Graphite Vulkan and text archives.
set -eu
task_root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
: "${ANDROID_NDK_HOME:?Set ANDROID_NDK_HOME to an installed Android NDK (29.0.14206865 tested)}"
if [ ! -f "$ANDROID_NDK_HOME/source.properties" ]; then
    echo "Invalid ANDROID_NDK_HOME: $ANDROID_NDK_HOME" >&2
    exit 1
fi
cd "$task_root/Submodules/skia"
# Serialized builtin-effect keys must work before their first normal draw.
python3 "$task_root/scripts/android/apply_skia_patches.py"
out_dir=${SKIA_ANDROID_OUT_DIR:-out/android-arm64}
bin/gn gen "$out_dir" --args="target_os=\"android\" target_cpu=\"arm64\" ndk=\"$ANDROID_NDK_HOME\" ndk_api=29 is_official_build=true is_debug=false is_trivial_abi=true skia_enable_graphite=true skia_enable_ganesh=false skia_enable_precompile=true skia_use_vulkan=true skia_use_gl=false skia_use_metal=false skia_use_dawn=false skia_use_partition_alloc=false skia_use_icu=true skia_use_system_icu=false skia_use_system_harfbuzz=false skia_use_system_freetype2=false skia_use_system_expat=false skia_use_system_libpng=false skia_use_system_libjpeg_turbo=false skia_use_system_libwebp=false skia_use_system_zlib=false skia_enable_fontmgr_android=true skia_enable_fontmgr_android_ndk=false"
ninja -C "$out_dir" -j "${NXKIT_BUILD_JOBS:-8}" skia skparagraph skshaper skunicode_core skunicode_icu
