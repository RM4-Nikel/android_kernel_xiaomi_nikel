# sdcardfs provenance

Imported from raymanfx/android_kernel_shift_mt6797 at 89fb7a488b5bf201ecb68a1e9a5113ed738a6a40, fs/sdcardfs (13 files). Original copyright and GPL notices retained.

Four prerequisite VFS commits were imported separately: c9b3c8159e5c6611dacd90877128bc112f8d0e8f, b859254b06051bea0c43d1283a040f53d9d6613a, 8c50902e199b7207113c9fed9487fa4a8a99b7e5, 03ec1392a7913387d7a32073140f69db03d1da3e. Context was adjusted for existing namei declarations and security fixes in coredump/inode. Existing non-mount-aware VFS entrypoints remain wrappers preserving callers. No existing security check was intentionally removed.

Enable built-in CONFIG_SDCARD_FS for Pie's stock sdcard mount service. No userspace FUSE replacement, storage wipe or fake successful mount is used. Runtime validation remains required.
