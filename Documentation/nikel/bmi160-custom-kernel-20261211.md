# BMI160 custom-kernel compatibility, 2026-12-11

> Historical checkpoint: see [current working state](working-checkpoint-20261211.md) for later camera/sensor fixes and user-confirmed FM/wired-headphone results.

User reported working on Tianma kernel #3: screen, touch, sound, vibration,
auto-brightness, LED, Wi-Fi, mobile network, ALS/proximity and magnetometer.
User reported failing accelerometer, gyro, compass and absent front camera.
These user observations are distinct from host-side checks.

Commits: b22d476a corrects gyro configuration addresses to 0x42/0x43 (the old
0x10/0x0f addresses are sample bytes). 2611c94f publishes unremapped die-frame
ACC/GYR with actual BOOTTIME read intervals, adds a read-only enable_timer
ownership attribute and removes register/range/power overrides from ring start.
This is a delayed-work register sampler, not a restored hardware FIFO.
The ALPS HAL, its axis mapping and all userspace camera libraries are unchanged.

Build GCC 4.9/nikel_defconfig/-j6 passed without warning/error lines. Boot
9,240,576 bytes, SHA256
81167c5e8a34ab48caa69f6490821e2b4ba898b49c50799d2b98727e33bc31df.
Same working ramdisk and DTB as the Tianma candidate. verify-boot.py passed.
TWRP read current full 16 MiB Boot and verified it matches Tianma #3 before
writing; candidate transfer hash and full partition readback prefix verified.
Only Boot was written; no System/Data/Recovery flash or wipe.
Rollback to #3: workspace kernel-test/2026-12-11/bmi160/boot-before.raw.img.
Original stock fallback is still phone-test/boot-before.raw.img.

Phone booted kernel #4, Fri Dec 11 01:41:52 EET 2026; boot_completed=1.
Before fix, SensorManager delivered no ACC/GYR events, orientation was zero.
After fix, a stationary 5-second probe after boot delivered 84 ACC and 513 GYR
events, with acceleration around (0.55,-0.86,10.15) m/s2 and small gyro bias.
Do not infer a fixed rate from these counts: the probe also registers fusion
clients, which can change requested rates. Axes/dynamic response await movement
validation. The diagnostic Java probe throws Main thread not allowed to quit
on termination; this is its app_process PID, not system_server. Its registrations
were removed; system_server remained PID 830 and kernel uptime increased.

Compass remains unresolved: Magnetic.cpp selects the direct NikelYas537 backend
only for yas537_raw, absent on this kernel. It instead selects generic MTK input,
whose orientation values remain zero. Registering a sensor is not a functional
pass. The earlier sensor-interface check only proved rawdata/op_mode existence;
it did not prove direct-backend selection or calibration equivalence.

CameraService reports exactly 1 camera. User confirms the front-camera toggle
is absent. Generic S5K5E8YX vs stock B6/OTP remains the next camera-driver issue;
no ID spoof or removal of OTP/tuning protection was performed.
Artifacts: workspace kernel-test/2026-12-11/bmi160, including movement capture.
No GitHub push performed.
