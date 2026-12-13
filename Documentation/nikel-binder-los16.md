# Nikel Binder / hwbinder for LineageOS 16

Active branch: `lineage-16.0-test`. This is a compile-validated candidate,
not a device-validated kernel. No Boot image or phone installation was made.

## Source

Binder driver, allocator, allocator selftest source, trace and UAPI were
backported as a consistent set from raymanfx/android_kernel_shift_mt6797,
commit `89fb7a488b5bf201ecb68a1e9a5113ed738a6a40` (lineage-15.1).
The surrounding Android Makefile and all non-Binder Kconfig entries are retained.
Unconverted configurations default to binder only; nikel_defconfig explicitly
selects `binder,hwbinder,vndbinder`. Each misc device owns a separate context.
The imported node scheduling-policy decode was fixed to use its dedicated mask.

## Compatibility checks

The kernel retains CONFIG_COMPAT and the 64-bit Binder wire protocol (version 8).
The compile-only ABI test covers both AArch64 and ARM32: fixed-width pointers,
legacy transaction/ioctl layouts and scatter/gather transaction commands.
Run it from any directory, with the Android source checkout as the first argument:

```sh
tools/nikel/tests/check-binder-uapi.sh /home/ma3axata/los16 /tmp/nikel-binder-uapi
```

The matching Pie libhwbinder supports an original context-manager ioctl fallback,
and hwservicemanager can obtain caller context with getpidcon when no SID arrives.
BINDER_SET_CONTEXT_MGR_EXT and BR_TRANSACTION_SEC_CTX are NOT implemented in this
backport. Their fallback must still be tested in a real Pie image. No userspace
checks, SELinux checks or neverallows were disabled to accommodate the driver.
The normal Pie ueventd file already names all three Binder character devices;
this change does not update device init, VINTF or policy.

## Build and preservation

Built using the checkout's AArch64 GCC 4.9 prebuilt with nikel_defconfig:

```sh
make O=/home/ma3axata/los16/out-kernel-binder-test ARCH=arm64 \
  CROSS_COMPILE=/home/ma3axata/los16/prebuilts/gcc/linux-x86/aarch64/aarch64-linux-android-4.9/bin/aarch64-linux-android- \
  TARGET_BUILD_VARIANT=userdebug nikel_defconfig
make -j4 O=/home/ma3axata/los16/out-kernel-binder-test ARCH=arm64 \
  CROSS_COMPILE=/home/ma3axata/los16/prebuilts/gcc/linux-x86/aarch64/aarch64-linux-android-4.9/bin/aarch64-linux-android- \
  TARGET_BUILD_VARIANT=userdebug Image.gz-dtb
```

The Pie compiler exposed two existing maybe-uninitialized diagnostics. Separate
commits initialize the WLAN center-channel local and move the MT6605 invalid-GPIO
rejection into the final selector else branch. Channel/regulatory tables, GPIO
mappings and valid/invalid ioctl outcomes remain unchanged; Werror stays enabled.
No board DTS, panel, camera/OTP, Goodix, sensors, IR or LED sources were changed.

Build-source commit: `5c071d5c31a3239ef743ca856f9263407ba48339` (later documentation only).
Image.gz-dtb: 7917014 bytes.
SHA256: `d0e70a5eb8274ffb0d37c2ad7a7244dfaed9e8ef92ec62963f34e18d8727006a`.
The gzip stream matches the raw ARM64 Image; ELF and Binder symbols/config were
checked. The appended DTB is byte-identical to the working CM13 user Boot:
`425a82b8c350e1b10e722de8cf1d803b66c2f386f101b065fc01c057902fdd56` (115517 bytes).
A source diff allowlist and 168 preserved-file hashes were checked.

The linker reports 61 section mismatches (CM13 logs had 60 with the older build
setup). Verbose modpost output contains none in Binder or the two compile-fixed
drivers; references are in unchanged MTK board code. This count difference is
recorded, not treated as proof that warnings are harmless. No unrelated board
section annotations were modified. Allocator runtime selftests are disabled.

No Binder transactions, context isolation, suspend, hardware operation or Pie
boot have been tested on the device. Keep the working CM13 Boot and Git/archive
baseline for rollback. `cm-13.0`, ALPS, vendor tuning and release keys are retained.
