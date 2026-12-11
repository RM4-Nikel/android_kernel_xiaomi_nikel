# Front B6 red shadows: controlled kernel comparison, 2026-12-11

User verified Boot #8 takes photos/video, but front JPEGs have a red cast on
black, including an opaque covered-lens frame. Back camera unaffected.
Working source Boot #8 was saved and checked against the built image before A/B:
raw partition SHA25668e357ba263fb9ac729dd091e57828b19cdc5f896811ddcb0d1f700139a737c3;
compact Boot SHA25691b9ce9331885ae4f82c8cd82c8104af2c90c205868013fc8aad49e722982567.

Only Boot was changed for the control, using the saved working stock-kernel
Boot SHA2568d03b34f35b2a78d4643016e12b218518cd5c02c1692c0019ea01398447b105d.
Ramdisk, userspace camera libraries, B6 tuning, metadata and data were unchanged.
User confirmed the red tint disappears on the stock kernel. The stock runtime
also logged identical OTP gains10d/100/116 and image_mirror3. This isolates a
kernel-path difference for these test conditions; it is not an ISP tuning fix.

Source comparison identified a missing part of B6 set_mirror_flip: generic
ALPS writes only0101, whereas stock also writes323b/3301/3321. Four branches
were checked against pinned stock machine code including the jump table.
For mode3 the missing values are02/06/1c. Source commit89ead05e restores the
complete writes, adds orientation readback logging and documents provenance.
mirror-parity.json records the independent four-case comparison.

The precise meaning of the undocumented companion registers is not asserted.
No guessed black offset, colour gain or second OTP correction was introduced.
Candidate build and on-device A/B outcome will be recorded below.

Candidate Boot #9 built successfully and passed verify-boot.py and partition
readback. Compact Boot SHA256:
e739780d9bc85fb78994e94b4fab703a195d9f680c49927b3d40a70415cce2f5.
Android boot_completed=1, CameraService enumerates2 devices. B6 module7 and
OTP readback R10d/G100/B116, LSC-flag0 remain unchanged. Waiting for live
orientation readback and user confirmation of the covered/normal frames.

## Confirmed outcome

User confirmed on candidate #9: red tint disappeared with the same opaque
covered lens; the normal front-camera image is also correct. Final runtime
readback on preview and capture repeatedly matches stock:0101=3,323b=2,
3301=6,3321=1c. OTP10d/100/116 was verified in candidate-dmesg.txt before
the later ring-buffer rollover. No FATAL EXCEPTION/Fatal signal appeared in
the captured final logcat. Boot #8 and the original stock control remain
available for rollback. Existing userspace camera libraries/tuning/metadata
and sensors HAL were not changed. Video had passed on #8; this session's
final visual acceptance covers covered-lens and normal still-photo tests.

Fix commit:89ead05e. No GitHub push was requested or performed.
