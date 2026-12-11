# Tianma NT35596 Phantom: first corrected Boot, 2026-12-11

> Historical checkpoint: see [current working state](working-checkpoint-20261211.md) for later camera/sensor fixes and user-confirmed FM/wired-headphone results.

Driver commit: 8a405ae6. Test branch test/cm13-upstream-20261211.
Stock-derived Nikel table provenance and limitations are in the driver's SOURCE.md.
No B6/OTP, tuning, userspace HAL, default device-tree kernel, System/Data or
Recovery image was changed. Only Boot was written through TWRP.

Build: ALPS GCC 4.9, nikel_defconfig, -j6 Image.gz-dtb; no warning/error lines.
Boot 9,238,528 bytes, kernel 7,848,821 bytes, appended DTB 115,161 bytes.
SHA256 153286a091cc41253d1a60dcd68503988cabd971cd11a3126fd508c92662fec3.
Independent device verify-boot.py passed; original compressed working ramdisk
was preserved (49 CPIO entries). All 1001 stock command records were checked
against the reference Image, including every command, count and payload.

Working rollback backup is the previously read full 16 MiB partition at workspace
kernel-test/2026-12-11/phone-test/boot-before.raw.img, SHA256
ec91beb4b832864565af0a7a831a9401b8b0caa9439efe5a7f66dc49c93293d8.
The compact known-working Boot is rollback/boot-working.img, SHA256
8d03b34f35b2a78d4643016e12b218518cd5c02c1692c0019ea01398447b105d.
Before writing, TWRP 3.2.1-1 was confirmed and backup hash rechecked.
Candidate transferred into /tmp with matching SHA256. Only mmcblk0p21 was
written. Full partition readback prefix matched the candidate byte-for-byte,
then adb reboot was issued.

Runtime results:
- ADB returned; uname/proc version confirms source-built kernel #3,
  ma3axata@buildmachine, Fri Dec 11 01:29:07 EET 2026.
- sys.boot_completed=1, bootanim=stopped, zygote and mediaserver running.
- SurfaceFlinger logged Boot is finished, about 52 seconds into kernel uptime.
- SELinux Enforcing. No Fatal signal/FATAL EXCEPTION in captured boot logcat.
- No old lcm-handle/BUG/Oops/panic match in the captured current dmesg (which
  is a bounded ring and does not retain all early display lines).
- BoardID=0 and LK nt35596_fhd_tianma_phantom remain in cmdline.
- Motion HAL still has an independent compatibility blocker: gsensor/enable_timer
  is absent. Sensor registration alone is not proof that event streams work.
- msensor/op_mode and msensor/rawdata DO exist at runtime; this corrects the
  earlier overly broad static conclusion that both paths were absent. Worker
  ownership, calibration and sample semantics still require comparison/testing.

User-visible image, touch, brightness, screen-off/on and CABC have not yet been
confirmed by the user in this report. Boot success does not establish camera,
modem, audio, sensors, sleep, charging or other HAL operation on this kernel.
Phone remains running the test kernel, with rollback files retained locally.
Artifacts and raw logs: workspace kernel-test/2026-12-11/tianma.
No GitHub push performed.
