# Nikel SELinux policy-v30 xperms bring-up

Observed on the first clean LOS16 boot: init starts at 3.48 seconds, then the
kernel rejects the monolithic policy with `avtab: invalid type or class`.
Init deliberately reboots to bootloader. Permissive cannot bypass policy parsing.

The original Android M ioctl operations encoding uses one selector byte and a
256-bit bitmap. Modern v30 xperms uses a specified byte, driver byte and bitmap.
The old reader loses byte alignment and rejects a later AVTAB key.

Adapted from raymanfx/android_kernel_shift_mt6797 commit
89fb7a488b5bf201ecb68a1e9a5113ed738a6a40: avtab, AVC, security services,
conditional evaluation and their declarations. Only the matching ioctl hook
changes are used from hooks.c; unrelated netlink/module/tracefs changes were
not imported. The donor keeps Android M compatibility and the corresponding
policy writer, as well as modern ioctl permission checks and audit decisions.
No unconditional allow or policy-load failure bypass is introduced.

A separate diagnostic commit removes the duplicate 256-KiB pstore console
setting, retaining 64 KiB so installed TWRP can read the same physical layout.
Board drivers, Binder and device tree are unchanged by these SELinux changes.
Runtime load and hardware checks remain required after compilation.

After xperms, on-device policy load succeeded and init reached SetMmapRndBits,
then rebooted because /proc/sys/vm/mmap_rnd_bits was absent. Real mmap entropy
controls for ARM64/compat are adapted from only the related sections of the same
SHIFT donor: arch Kconfig, mm declarations, bounded sysctls and randomization.
No unrelated donor MM changes are imported. The upstream get_random_long
prerequisite is ec9ee4acd97c0039a61c0ae4f12705767ae62153. This implements the
upstream d07e22597d1d / 8f0d3aa9de57 / 5ef11c35ce86 features cited by Pie init.
Nikel's 4-KiB/39-bit VA supports 24 native and 16 compat entropy bits. Init's
entropy validation remains unchanged.
