#!/usr/bin/env bash
# Download only the native ARM64 userspace components to a fresh directory.
set -euo pipefail
directory=${1:?Usage: fetch-native12.sh NEW_DIRECTORY}
mkdir "$directory"
cd "$directory"
base=https://raw.githubusercontent.com/airockchip/rknn3-toolkit/141883c8e11b05ef4cca4a69d8a7572c4d855191/rknn3-runtime
for path in rkllm3-server/bin/linux-aarch64/rkllm3-server rknn3-api/Linux/aarch64/librknn3_api{,_native}.so; do
    curl -fsSL --retry 3 -O "$base/$path"
done
sha256sum -c <<'SUMS'
e1c8d61a1c9b1b238381e78afdde40b8d469290983129a463af7598c6caf0a67  rkllm3-server
571036f384a15fceccf142afed010fd5d18de588ed0d8622ed952d4ece776044  librknn3_api_native.so
048aca2732984c98b1d2d9c0b06430fed2eaad82f4592fdad1638f5b536298c6  librknn3_api.so
SUMS
chmod 755 rkllm3-server
