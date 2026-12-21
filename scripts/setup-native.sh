#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

case "$(uname -s)-$(uname -m)" in
    Linux-x86_64)
        platform=linux-x64
        runtime_sha=8344d55f93d5bc5021ce342db50f62079daf39aaafb5d311a451846228be49b3
        ;;
    Darwin-arm64)
        platform=osx-arm64
        runtime_sha=cab6dcbd77e7ec775390e7b73a8939d45fec3379b017c7cb74f5b204c1a1cc07
        ;;
    Darwin-x86_64)
        platform=osx-x86_64
        runtime_sha=e4ec94a7696de74fb1b12846569aa94e499958af6ffa186022cfde16c9d617f0
        ;;
    *)
        echo 'Supply your architecture’s ONNX Runtime 1.22 CPU SDK via -DONNXRUNTIME_ROOT when configuring CMake.' >&2
        exit 2
        ;;
esac

download() {
    local url=$1 destination=$2 expected=$3
    if [[ ! -f "$destination" ]]; then
        curl --fail --silent --show-error --location --retry 3 "$url" -o "$destination.part"
        mv "$destination.part" "$destination"
    fi
    printf '%s  %s\n' "$expected" "$destination" | shasum -a 256 -c -
}

mkdir -p .deps/onnxruntime models
runtime="onnxruntime-$platform-1.22.0.tgz"
download "https://github.com/microsoft/onnxruntime/releases/download/v1.22.0/$runtime" \
    ".deps/$runtime" "$runtime_sha"
tar -xzf ".deps/$runtime" --strip-components 1 -C .deps/onnxruntime
download 'https://github.com/Megvii-BaseDetection/YOLOX/releases/download/0.1.1rc0/yolox_s.onnx' \
    models/yolox_s.onnx c5c2d13e59ae883e6af3b45daea64af4833a4951c92d116ec270d9ddbe998063
