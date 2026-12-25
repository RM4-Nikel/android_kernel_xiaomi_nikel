# Nikel multirevision kernel checks

The ARM64 3.18.22+ test kernel built with GCC 4.9. The linked kernel and
compiled DTB were checked alongside the device bring-up tests. The audit and sensor changes used on
the test handset are now included on this branch. Pair the kernel with
the matching device tree for the dedicated sensor paths. A clean build
of the merged branches has not been flashed.

[Sensor and SELinux verification](https://github.com/RM4-Nikel/android_device_xiaomi_nikel/blob/lineage-16.0-test/docs/los16-sensors-audio-mtk-20261217.md)

| Component | Selection and test result |
| --- | --- |
| Tianma NT35596 Phantom | LK selected `nt35596_fhd_tianma_phantom` on BoardID 0. Display and backlight resumed. |
| Tianma Phantom 2 | Separate LK name and command table. All 19 init and 5 suspend records matched the recovery reference. Mock wake checks covered brightness 1 through 255. Physical testing pending. |
| BOE NT35532 | Driver retained in the linked LCM list. Physical testing pending. |
| FocalTech FT5346 | Bound first at I2C4 address 0x38. No automatic flash or factory lockdown read during probe. The old lockdown proc entry was removed. |
| Goodix GT915L | 0x5d, product 915 or 915L and a valid resident configuration required. Mock tests covered IDs, multitouch, keys, release and malformed reports. |
| Atmel MXT308U | 0x4a, validated maXTouch object table with T5 and T100. Mock tests covered CRC rejection, T15 keys, contact bounds and release. |
| Goodix fingerprint | Companion and HAL initialized on the handset. Authentication testing pending on this build. |
| FPC1145 | Repeated 0x9400 reads on SPI1 select the TEE bridge. Mock checks covered mismatches, bus errors and the wrong bus. Physical testing pending. |

The two alternate touch drivers use the module configuration without
installing firmware. Confirm coordinate orientation, key order, interrupt
polarity and suspend on each panel. SPI errors fall back to the legacy
Goodix path, so a Goodix node alone cannot identify an unknown sensor.

[Phantom timing and table provenance](../drivers/misc/mediatek/lcm/nt35596_fhd_tianma_phantom/SOURCE.md)
and [device installation report](https://github.com/RM4-Nikel/android_device_xiaomi_nikel/blob/lineage-16.0-test/docs/los16-multirev.md).
