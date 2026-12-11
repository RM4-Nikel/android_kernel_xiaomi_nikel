# S5K5E8YX B6 sensor contract

GPL-2.0, based on the ALPS/MediaTek S5K5E8YX driver. Nikel-specific register
programs and OTP behavior follow the MIUI V10.2.1.0.MBFMIXM kernel.

Stock packed-kernel SHA256:
fe3d4f60ebf16cd515bdc1e71a385a495852cc78050e967c819e1993facaf661.
Raw Image SHA256:
0f44c63e859c5b9b96516adb7ae84f8c64fc1694ad00d20fdb30b85670e669ca.
Image byte zero maps to0xffffffc000080000.

## Identification and power

Raw chipID0x5e80 plus OTP page4 module7 identifies logical sensor0x5e84,
name s5k5e8yxb6mipiraw. Probe addresses are20,30,ff. Identification prefers
WB group1(flag0a1b,base0a04), then group2(flag0a33,base0a1c).
Kernel slot1 is S5K3L8, slot5 is B6, matching the userspace stock table.
Unsupported supplier slots remain null.

Power order: RST low1ms, AVDD2.8V, DVDD1.22V, DOVDD1.8V, MCLK on,
RST high5ms. Sub-camera DVDD uses VGP3, not the main VCAMD regulator.
Stock PowerOnList entry: Image offset0x115ad30.

## Modes and orientation

Stock info block:0xffffffc000c841b0. Register programs follow stock open
at0x62f7d8..0x62f9dc and preview/control at0x62e3e0/0x62e77c. Each mode
has64 writes and a frame delay; init has42 writes. Slim-video output1296x972
is retained although the legacy info block advertises1280x720.

Stock set_mirror_flip at0x62d298 writes0101 followed by323b/3301/3321:
normal00/00/04, horizontal00/02/0c, vertical02/04/14, HV02/06/1c.
All four registers must be updated together after mode changes.

## OTP ownership

The kernel applies WB once at open, following sensor initialization.
WB selection prefers group2, then group1. Read20 bytes from the selected base;
unit R/B/G words are at offsets7/9/11 and golden R/B/G at14/16/18.
Normalize R/B by G at scale1024, golden/unit ratios at1000, then choose
channel gains whose minimum is256. Gr/R/B/Gb bytes go to020e..0215 and
are read back. Invalid data, overflow and read/write errors reject open.
LSC flag is on page14 at0a05; only flag1 enables0b00=1 and3400=0.
OTP controller cleanup is attempted on success and failure.

Keep stock B6 tuning, metadata and userspace 3A data. The userspace HAL must
not apply a second sensor OTP multiplier. Host layout/arithmetic verification:
`python3 tools/nikel/test-b6-otp-layout.py` from the kernel repository root.
