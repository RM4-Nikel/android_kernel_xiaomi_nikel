# Nikel Tianma NT35596 Phantom

This is a Nikel driver reconstructed from the stock-derived kernel in the user's
`twrp_nikel_3.2.1-1_miui-hellas.img`, not a renamed BOE driver.
GPL-2.0, following the MediaTek/Xiaomi kernel driver being reconstructed.

Related public Phantom reference (inspected, but not copied wholesale):
https://github.com/nofearnohappy/kernel_6.0_hermes/blob/f5fb7bcfd56b941445daa2774d6cfce0cd44718f/kernel-3.10/drivers/misc/mediatek/lcm/nt35596_fhd_tianma_phantom/nt35596_fhd_tianma_phantom.c
The Hermes implementation has short init tables, different GPIOs and a KTD3116
backlight scheme. These board-specific details are deliberately not used.

Evidence is saved in workspace kernel-test/2026-12-11/tianma and phone-test/twrp.
TWRP /proc/kallsyms plus its local kernel Image identify:
- lcm_get_params 0xffffffc000503848, lcm_init 0xffffffc000503ed0,
  lcm_resume 0xffffffc000503c68, lcm_suspend 0xffffffc000503f8c.
- Full init table: 0xffffffc0011ef7d0, 498 records of 72 bytes.
- Full resume table: 0xffffffc0011f83e0, 498 records of 72 bytes.
- Suspend table: 0xffffffc001200ff0, 5 records.
Each record is u32 command, u8 count, 64 payload bytes, tail padding.
Commands/payloads/delays are reproduced exactly in nt35596-tables.h.

Stock timings: burst DSI, four lanes, RGB888, VSA=2/VBP=4/VFP=22,
HSA=4, HBP/HFP=72/72 and PLL=475. BoardID=3 selects HBP/HFP=18/98,
PLL=448. Panel is 1080x1920, physical 68x121 mm. The handset supplies BoardID=0.
Stock power sequence uses LCM utility ENN then 12 ms then ENP, bias registers
0 and 1 set to 0x0f; reset/suspend delays follow the stock functions.
A single existing bias I2C client is shared with BOE, not registered twice.
The shared write now checks for a missing client before dereferencing it.

LK exact-name selection is required. compare_id returns false so a probing
fallback cannot select/reset this panel on an unrelated board. BOE remains in
the configured driver list. No arbitrary GPIO numbers are introduced.
Existing B6 tuning, metadata, OTP and userspace HAL files are untouched.
This first candidate does not reproduce the stock CABC/PWM mode-selection and
brightness-dependent init-table mutation; ordinary brightness is DCS 0x51 with
Nikel backlight enable callback. Full CABC and low-brightness/resume validation
remain follow-up work; successful boot alone must not claim them tested.
