# LineageOS 16 Nikel kernel port

Active port branch: `lineage-16.0-test`; preserved working release: `cm-13.0`.
The working Nikel 3.18.22 board baseline now includes a multi-context Binder
backport with scatter/gather support, built with GCC 4.9. nikel_defconfig enables
binder, hwbinder and vndbinder; ARM64/ARM32 protocol-8 compile checks pass.
Nikel booted Android 9 with the r18p0 UK 10.6 Mali driver and GED commands
100, 101, 102 and 105. Pair it with the SHIFT6m r20p0 userspace and HWC2
from the [device build procedure](https://github.com/RM4-Nikel/android_device_xiaomi_nikel/blob/lineage-16.0-test/tools/mali-r20p0/README.md).
The device tree handles the unsupported optional video merge hint.
See the [camera and decoder tests](https://github.com/RM4-Nikel/android_device_xiaomi_nikel/blob/lineage-16.0-test/docs/los16-hwc2-media-20261216.md).
See [Binder port and build notes](Documentation/nikel-binder-los16.md).

## Notification LED

Nikel uses ISINK2 and ISINK3 for blue and green. The PMIC blink path now
accepts both channels at 8 mA. Pair this kernel with the updated device
tree for timer permissions and charging colors.
See the [LED test on Nikel](Documentation/nikel-led-20261227.md).

## Nikel hardware revisions

The same `nikel_defconfig` registers BOE NT35532, Tianma Phantom and
Phantom 2. LK selects the exact panel name. Phantom 2 has a separate
19-record startup sequence. Touch detection tries FT5346 before the
MXT308U and GT915L alternatives. SPI1 requires two matching FPC1145 IDs and a bound IRQ bridge.
The driver preserves Goodix TEE discovery when Trustonic blocks the initial
normal-world transaction with `-EINVAL`.

The test handset passed display, wake and touch checks on Tianma Phantom
and FT5346. Goodix enrollment and unlock passed on LineageOS 16
`20261227.1` in Permissive. Physical FPC1145 testing is pending.
Use the [matching HIDL service and init configuration](https://github.com/RM4-Nikel/android_device_xiaomi_nikel/blob/lineage-16.0-test/docs/los16-goodix-20261227.md).

[Driver checks and test coverage](Documentation/nikel-multirev-los16.md)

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
