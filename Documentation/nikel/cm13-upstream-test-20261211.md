# Nikel CM13: upstream kernel candidate, 2026-12-11

> Historical checkpoint: see [current working state](working-checkpoint-20261211.md) for later camera/sensor fixes and user-confirmed FM/wired-headphone results.

## Provenance and scope

Base: RM4-Nikel/android_kernel_xiaomi_nikel master 70e2df0c7b9efa37b920a291ad6e32ac92d4ca98.
Parent: xzyylx00/android_kernel_xiaomi_nikel; original source: Ruben1863/android_kernel_xiaomi_nikel.
Test branch: test/cm13-upstream-20261211. Six parent commits fast-forwarded, retaining their authors and history:

- c79efa76: BQ24296 charger and battery reporting.
- 3446fd84: FT5346 IRQ/suspend and CPU hotplug changes.
- d54cc8df: CW2015 read-only fuel gauge.
- 3d4e6944: classic MTK battery meter.
- 99ee8b7e: 3.18.y security backports.
- abfaa61c: post-EOL Android/network backports.

These are upstream claims/changes, not validation on our handset. No phone access,
installation, flashing, or default device-tree kernel selection change was made.

## Build and local correction

ALPS prebuilts/gcc/linux-x86/aarch64/aarch64-linux-android-4.9/bin/aarch64-linux-android-
with nikel_defconfig, ARCH=arm64, -j6, Image.gz-dtb. Out-of-tree build:
/home/ma3axata/alps/out-kernel-nikel-20261211.
The source checkout is /home/ma3axata/alps/kernel-nikel-cm13-test.
Old Kbuild does not support the original workspace path containing spaces;
use a source and output path without spaces. No packages were installed.
Initial full compilation succeeded. GCC flagged runtime_pre/rt_time_pre in
kernel/sched/rt.c; the separate scheduler commit snapshots both diagnostic
values under rt_runtime_lock regardless of the first throttled-state check.
It does not change runtime accounting or throttling policy.

## Compatibility check

Comparison target is the current device/xiaomi/nikel tree at af9c468, whose
working default is prebuilt/kernel-stock-step-resume (2019 stock plus binary
resume correction), not this source tree. The following are static findings;
compilation does not prove runtime compatibility.

| Component | Evidence and result |
| --- | --- |
| Android ABI | ARM64 + CONFIG_COMPAT + Android Binder enabled. ARM64 Binder uses the native 64-bit ABI matching TARGET_USES_64_BIT_BINDER. |
| Power HAL | /proc/ppm/mode and /proc/cpufreq/cpufreq_power_mode exist; mode names and numeric writes match power/power.c. Upstream HPS introduces a four-little-core floor when limits permit: suspend/drain and profile behavior require runtime measurement. |
| Lights | LED class names red/green/blue/lcd-backlight/button-backlight exist. Brightness/trigger semantics and screen-on charging LED behavior still need phone checks. |
| Vibrator | timed-output driver infrastructure is present; actual pulse/stop behavior untested. |
| BMI160 | NOT drop-in compatible: HAL startBase reads gsensor/enable_timer, absent here. This kernel's bmi_ring_buf remaps axes before publication and supplies a fixed 4970000 ns interval from a delayed-work register sampler. The working HAL expects native raw axes and measured native FIFO intervals, and performs its own axis mapping. Do not alias enable_timer or claim FIFO compatibility: that would conceal double mapping and inaccurate timing. |
| YAS537 / orientation | NOT drop-in compatible: HAL uses msensor/op_mode and rawdata plus yas537_cal/mag_enable and yas537_euler/euler_enable ownership checks; this tree has a different framework driver without that interface. It also embeds calibration offsets measured on the upstream author's unit and writes a Bosch calibration file. That calibration must not be assumed valid for this handset. |
| Camera | NOT equivalent to stock B6: config contains generic s5k5e8yx_mipi_raw, s5k3l8_mipi_raw, imx258_mipi_raw; source lacks S5K5E8YX_B6_MIPI_RAW_SensorInit and the established stock B6 OTP path. Generic S5K5E8YX_SENSOR_ID is 0x5e80. Existing B6 userspace tuning/metadata were not edited, but preserving them alone does not preserve kernel OTP behavior. |
| Consumer IR | NOT drop-in compatible: working consumerir.c writes u32 pulse durations. This kernel dev_char_write DMA-copies the supplied data as a PWM bitmap. Carrier ioctl alone is insufficient. |
| GPS/Wi-Fi/Bluetooth | CONSYS_6797, combo GPS/BT/Wi-Fi and GPS support enabled. Stock mnld/WMT ioctls, firmware paths and suspend operation not exhaustively verified. |
| Audio / modem / fingerprint / display codecs | Existing working ramdisk retained. These source drivers are not the 2019 stock kernel; speech DSP, modem, Goodix TEE, display/HWC and codec operation remain unverified. A successful build is not an ABI certification. |
| step_counter | This tree does not contain the stock step-counter implementation. The stock binary resume patch cannot be applied to this different kernel. Absence is not evidence of equivalent pedometer functionality. |

The six upstream commits do not modify our sensor, camera, IR or audio driver
sources, nor their MTK UAPI headers. The only include/uapi change in that range
is linux/usb/ch9.h. Binder/ION implementation security changes still require
runtime tests. The incompatibilities above predate the six imported commits.
No speculative sensor, OTP or ioctl replacements were made to hide them.

## Boot and rollback

Artifacts: workspace kernel-test/2026-12-11. rollback/boot-working.img is copied
from releases/2026-12-09-camera-alps/verified/boot.img, SHA256
8d03b34f35b2a78d4643016e12b218518cd5c02c1692c0019ea01398447b105d.
This is a previously validated release artifact, not a newly read phone partition.
The repacker replaces only the kernel, retaining the exact compressed ramdisk,
cmdline, page geometry and other legacy header fields, regenerating the Boot
SHA1. Output must fit the 16 MiB Boot partition. Source-built DTB necessarily
replaces stock DTB and requires its own board review.

The independent device tools/verify-boot.py check accepts the candidate kernel
explicitly and validates initramfs contents against the current rootdir.
Current device and vendor working files are untouched. Keep the candidate
out of release ZIPs and do not install it as a general working-HAL replacement
until sensor, B6/OTP and IR compatibility are resolved. A subsequent controlled
phone test requires a fresh partition backup and an available recovery path.

## Final host result

Final rebuild after scheduler fix 89305d10 succeeded with no warning/error lines
in build-final.log. Test Boot is 9,232,384 bytes; kernel 7,842,982 bytes and
appended DTB 115,161 bytes. Boot SHA256:
b6a853e970ef7d5f93bc1b50b2ac4e2447234096092a2de7335d87a3bc0d4e8b.
Compressed ramdisk SHA256 remains
a0a20f453010724dc28f0d6a06a327b0b63ef50afd645c7763d8e75331eeb984.
Independent verify-boot.py passed (49 CPIO entries, current init files).
Camera UAPI comparison: kd_camera_feature{,_enum,_id}.h and kd_imgsensor.h
match exactly; kd_imgsensor_define.h differs only in pointer whitespace.
camera_isp.h additionally contains ISP_HALT_DMA_ENUM and
COMPAT_ISP_CQ_SW_PATCH. This does not establish equivalence of ISP behavior
or replace the missing B6/OTP implementation.
No runtime validation was attempted. Rollback image and device/vendor defaults
remain unchanged. GitHub push was not requested and was not performed.
