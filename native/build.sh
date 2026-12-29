#!/usr/bin/env bash
# Сборка libnovaasr.so и загрузка модели TinyASR (запускается из корня репозитория)
set -euo pipefail
export CARGO_TARGET_ARMV7_LINUX_ANDROIDEABI_RUSTFLAGS="-C target-feature=+neon"
REV=c2e03f26442ab2e4b9e14c3919a85eede2f86d84
NDK="${ANDROID_NDK_LATEST_HOME:?не задан путь к NDK}"
BIN="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin"
rm -rf build-asr && git clone -q https://github.com/dkaraush/tinyasr.git build-asr
git -C build-asr checkout -q "$REV"
rustup target add aarch64-linux-android armv7-linux-androideabi
build() { # цель Rust, префикс clang, папка ABI
  (cd build-asr && CC="$BIN/${2}26-clang" AR="$BIN/llvm-ar" cargo build --release --features c-api --target "$1")
  mkdir -p "app/src/main/jniLibs/$3"
  "$BIN/${2}26-clang" -shared -fPIC -O2 -Ibuild-asr/include native/nova_asr.c \
    "build-asr/target/$1/release/libtinyasr.a" -lm -ldl -llog \
    -Wl,-z,max-page-size=16384 -o "app/src/main/jniLibs/$3/libnovaasr.so"
}
build aarch64-linux-android aarch64-linux-android arm64-v8a
build armv7-linux-androideabi armv7a-linux-androideabi armeabi-v7a
mkdir -p app/src/main/assets/tinyasr
gunzip -c build-asr/models/en-ru-uk.tzf.gz > app/src/main/assets/tinyasr/asr.tzf
gunzip -c build-asr/models/silero_vad.onnx.gz > app/src/main/assets/tinyasr/vad.onnx
