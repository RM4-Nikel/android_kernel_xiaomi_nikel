# LineageOS 16 Nikel kernel port

Active port branch: `lineage-16.0-test`; preserved working release: `cm-13.0`.
This branch starts from the working Nikel 3.18.22 kernel. No Binder backport or
Pie boot validation has been completed yet. Keep board drivers and calibration;
compare SHIFT/Halium changes individually, without importing their device tree.
The current Binder only registers /dev/binder; multi-context hwbinder support
is a prerequisite for the selected HIDL path.

---

# Xiaomi Redmi Note 4 (Nikel) kernel

Linux 3.18 kernel for MediaTek MT6797 and LineageOS 13.0.

## Android build

Checkout this repository at `kernel/xiaomi/nikel` on `cm-13.0`.
The Nikel device tree selects `nikel_defconfig` and `Image.gz-dtb`, using the
AArch64 GCC 4.9 prebuilt. Building the Android product builds the kernel.

## Standalone build

```sh
make O="$NIKEL_KERNEL_OUT" ARCH=arm64 CROSS_COMPILE="$NIKEL_GCC_PREFIX" nikel_defconfig
make -j6 O="$NIKEL_KERNEL_OUT" ARCH=arm64 CROSS_COMPILE="$NIKEL_GCC_PREFIX" Image.gz-dtb
```

Use source/output paths without spaces. `NIKEL_GCC_PREFIX` is the complete
compiler prefix ending in `aarch64-linux-android-`.
Pair the kernel with Nikel's source sensors HAL and
`NIKEL_SENSORS_CUSTOM_KERNEL_BMI_FRAME=true`.
Stock camera tuning/metadata remain required; B6 OTP is applied in the kernel.

Consumer IR uses the stock Nikel ABI: alternating 32-bit mark/space durations
in microseconds. The driver generates the carrier on GPIO135/PWM0.
Run `gcc tools/nikel/tests/irtx-pattern.c -o /tmp/irtx-pattern-test` and
`/tmp/irtx-pattern-test` to check encoding and input validation.

The following section describes the preserved CM13 baseline.
See [COPYING](COPYING) for licensing and individual source notices for attribution.
