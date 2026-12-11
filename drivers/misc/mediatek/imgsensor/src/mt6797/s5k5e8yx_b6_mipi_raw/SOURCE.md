# Nikel S5K5E8YX B6 reconstruction

The ALPS generic sensor supplies the common mode state, gain/exposure and ioctl
implementation. B6 identity, power, register programs and OTP come from the
local MIUI V10.2.1.0.MBFMIXM kernel, not Hermes tuning or OTP arithmetic.
This kernel driver remains GPL-2.0 as its ALPS/MediaTek base.

Pinned stock packed kernel SHA256:
fe3d4f60ebf16cd515bdc1e71a385a495852cc78050e967c819e1993facaf661.
Uncompressed Image SHA256:
0f44c63e859c5b9b96516adb7ae84f8c64fc1694ad00d20fdb30b85670e669ca.
Image byte zero maps to 0xffffffc000080000. Saved original disassembly and
independent earlier runtime WB readback are under workspace camera-research/
2026-12-09-nikel-otp-path. New artifacts: kernel-test/2026-12-11/front-b6.

## Identity and power

Samsung chip reads 0x5e80. Stock feature_control checks OTP page 4, preferring
flag 0x0a1b/group1 base0x0a04, otherwise flag0x0a33/group2 base0x0a1c.
Only module byte7 maps to logical ID0x5e84/name s5k5e8yxb6mipiraw.
Other module suppliers are not mislabeled as B6. Addresses {0x20,0x30,0xff}.
Stock info starts at 0xffffffc000c841b0; mode timing fields match the ALPS base.

Stock PowerOnList entry is at Image offset0x115ad30, starting with its name
pointer. Six u32/u32/u32 records after the pointer:
RST low1ms, AVDD2800000, DVDD1220000, DOVDD1800000, MCLK high, RST high5ms.
This is a named B6 entry, preserving all other modules' power sequences.
Stock supply adaptation: The sub-camera DVDD (DT property vcamd_sub-supply) must
reference VGP3, as the stock DT phandle0x2f resolves to ldo_vgp3 and the TWRP
probe logs regulator_set_voltage_sel(name=vgp3 selector=3) at1220000 uV.
The previous source tree incorrectly used main VCAMD, whose1210000 uV limit
led to a misleading clamp. B6 now keeps the stock1220000 uV on VGP3; the
legacy generic1200000 adjustment is not applied to B6. Main supplies and
main2 bindings are unchanged.


## Register programs

Stock write_cmos_sensor is 0xffffffc00062d260.
Initial program is open() range0xffffffc00062f7d8..0xffffffc00062f9dc.
Mode programs come from preview0xffffffc00062e3e0 and control0xffffffc00062e77c,
executing the stock scenario jump table and capture fps150/240/300 branches.
A bounded offline ARM64 constant/control-flow interpreter extracted all literal
register writes and delays, rejecting unsupported instructions/calls. Delay
arguments use the ARM64 __const_udelay multiplier4295. No kernel code was run
on the host. Arrays include42 init writes and64 writes + one frame delay per
mode. B6 shading registers0x3306..0x330c and other stock-only writes are retained.
Captured stock slim-video register program outputs1296x972 although its info
block advertises1280x720; this historical behavior is reproduced, not silently
changed. These programs still need camera/runtime tests on the new kernel.

## OTP ownership and guards

Apply WB once at open, after stock initial sensor stream-on. OTP-WB selects
group2 first (page4 flag0x0a33), then group1(flag0x0a1b). Read20 bytes from
base0x0a1c/0x0a04. Unit R/B/G are big-endian words at offsets7/9/11; golden
R/B/G at offsets14/16/18. Normalize R and B by each module's own G using 1024
fixed point, derive golden/unit ratios at scale1000, and normalize gains so
minimum channel gain is256. Write G,R,B,G to0x020e..0x0215 and verify each byte.
This reproduces saved stock R=0x10d,G=0x100,B=0x116 for the actual unit/golden
values. Do not use Hermes' different ratio/LSC interpretation.

LSC reads page14 register0x0a05. Only flag1 writes0x0b00=1,0x3400=0, matching
stock open(). All OTP-controller paths attempt stop (0x0a00=4 then0), including
errors. Reads/writes are checked; invalid/zero values, overflow and readback
failure reject open rather than advertise a calibrated image. Wide intermediate
math avoids overflow on malformed OTP. Host tests include the captured stock
gains, unity, both minimum-gain branches and invalid/overflow inputs.

No userspace tuning, metadata provider, 3A libraries or second OTP multiplier
is changed. This is an initial source reconstruction, not a claim of complete
stock behavioral equivalence across every feature-control case or supplier.

## Kernel/userspace slot ABI

The stock sensor list recovered from TWRP's kernel at virtual0xffffffc00120a390
has OV13853 at0, S5K3L8 at1, its supplier variants at2..4, B6 at5 and B6
supplier variants at6..7. HAL passes these indexes directly in SET_DRIVER.
For the Nikel B6 build, kernel slot1 retains S5K3L8 and slot5 selects B6.
Unsupported supplier slots remain null and fail SET_DRIVER; they are not
mapped to another supplier's calibration. Generic builds keep their old list.
The first test Boot had B6 at2 and enumerated only one camera; it is not a
validated camera fix. I2C timeout analysis continues with the corrected slots.

Runtime correction: the first source reconstruction transposed golden R and B.
Stock open disassembly0x62fa74..0x62fad0 maps global+0x25/26 to golden R
(OTP base+14), global+0x27/28 to B (base+16), +0x29/2a to G (base+18).
The first live candidate produced R13d/G10a/B100 despite matching ID/module.
The saved stock gains10d/100/116 remain the runtime acceptance criterion;
testing only the arithmetic helper with already-decoded values missed this
parsing error. The source now uses golden R14/B16/G18.

## Orientation companion registers

Stock set_mirror_flip at0xffffffc00062d298 uses a four-entry signed-byte jump
table at0xffffffc000c840ac. Cases0/1/2/3 target62d368/62d32c/62d2f0/62d3a4.
Each writes0101=case followed by323b/3301/3321 respectively:
normal00/00/04, horizontal00/02/0c, vertical02/04/14, HV02/06/1c.
The generic ALPS function only wrote0101, leaving these companion registers
at prior/default values. Restore all four writes after each mode transition.
The precise analogue/ISP interpretation of these undocumented registers is
not claimed; stock behavior, rather than a guessed black offset, is restored.
User reported front-camera red tint even with an opaque covered lens; a
stock-kernel A/B test and candidate test are required to assess improvement.
No OTP coefficient or userspace tuning change accompanies this correction.

On-device result: Boot #9 repeatedly read back0101=3/323b=2/3301=6/3321=1c.
User confirmed the opaque covered-lens red cast disappeared and normal front
photo looks correct; stock-kernel control had also removed the cast. See
Documentation/nikel/front-b6-tint-20261211.md for scope and rollback hashes.
