#!/usr/bin/env bash
set -euo pipefail
android_root=${1:?Usage: check-binder-uapi.sh ANDROID_ROOT OUTPUT_DIR}
output_dir=${2:?Usage: check-binder-uapi.sh ANDROID_ROOT OUTPUT_DIR}
script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
kernel_dir=$(cd -- "$script_dir/../../.." && pwd)
uapi_dir="$android_root/bionic/libc/kernel"
mkdir -p "$output_dir"
for abi in arm64 arm32; do
    if [[ "$abi" == arm64 ]]; then
        compiler="$android_root/prebuilts/gcc/linux-x86/aarch64/aarch64-linux-android-4.9/bin/aarch64-linux-android-gcc"
        arch_headers=asm-arm64
    else
        compiler="$android_root/prebuilts/gcc/linux-x86/arm/arm-linux-androideabi-4.9/bin/arm-linux-androideabi-gcc"
        arch_headers=asm-arm
    fi
    "$compiler" -std=gnu11 -ffreestanding -nostdinc \
        -I"$kernel_dir" -I"$uapi_dir/uapi" -I"$uapi_dir/android/uapi" \
        -I"$uapi_dir/uapi/$arch_headers" \
        -c "$script_dir/binder-uapi.c" -o "$output_dir/binder-uapi-$abi.o"
    echo "$abi: Binder protocol 8, legacy ioctls and SG layouts passed"
done
