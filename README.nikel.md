# Xiaomi Redmi Note 4 Nikel — CM13 custom kernel

The `cm-13.0` branch contains the source-kernel bring-up tested with our
LineageOS13.0 device/vendor trees. The current phone checkpoint is kernel#9:
both cameras are detected, the B6 front red cast is fixed, sensor directions
and compass work, and FM radio and wired headphones are user-confirmed.

Read the [working checkpoint](Documentation/nikel/working-checkpoint-20261211.md)
for exact tested hashes, evidence limits and rollback. Earlier dated reports
record intermediate failures, not the final status. The tested source is
`89ead05e`; subsequent documentation commits retain the full fix history.

## Build and pair with userspace

Use the ALPS AArch64 GCC4.9 toolchain and paths without spaces:

```sh
make O="$NIKEL_KERNEL_OUT" ARCH=arm64 CROSS_COMPILE="$NIKEL_GCC_PREFIX" nikel_defconfig
make -j6 O="$NIKEL_KERNEL_OUT" ARCH=arm64 CROSS_COMPILE="$NIKEL_GCC_PREFIX" Image.gz-dtb
python3 tools/nikel/test-b6-otp-layout.py
```

Set `NIKEL_KERNEL_OUT` to the output directory and `NIKEL_GCC_PREFIX` to the
full toolchain prefix ending in `aarch64-linux-android-`. Output is
`arch/arm64/boot/Image.gz-dtb` beneath that directory. Build the device sensors
HAL with `NIKEL_BUILD_SENSORS_FROM_SOURCE=true` and
`NIKEL_SENSORS_CUSTOM_KERNEL_BMI_FRAME=true`. Repack against the validated
Nikel CM13 Boot ramdisk with `tools/nikel/repack-test-boot.py`, then use the
device tree's `tools/verify-boot.py`. These steps do not flash the phone.
The device tree's default remains its previously validated stock prebuilt;
select this Image explicitly with `TARGET_PREBUILT_KERNEL` for a future build.

B6 tuning/metadata remain stock and sensor OTP is applied once in the kernel.
The user-confirmed tests are not an exhaustive hardware certification or a new
ZIP release. This source is old Linux3.18 despite the imported backports.

## По-русски

Рабочая ветка — `cm-13.0`, проверенное на телефоне ядро —#9. Обе камеры
определяются; красный оттенок фронтальной B6 устранён восстановлением стоковых
регистров ориентации. Пользователь подтвердил правильные оси, компас, FM-радио
и проводные наушники. Tuning, метаданные B6 и OTP сохранены.

Для этого ядра нужен sensors HAL с флагом
`NIKEL_SENSORS_CUSTOM_KERNEL_BMI_FRAME=true`; стоковый FIFO использует другое
сопоставление осей. По умолчанию device tree всё ещё выбирает стоковое ядро.
Новый ZIP на этом этапе не собирался. Результаты, точные хеши, ограничения
проверки и сохранённые варианты отката указаны в
[отчёте рабочего состояния](Documentation/nikel/working-checkpoint-20261211.md).
