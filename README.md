# Nokia Lumia 820 (`arrow`) kernel

Linux 3.4.104 (based on `LineageOS/android_kernel_samsung_d2`) for Nokia Lumia 820 (`RM-825` / `P5174` / `3VJ_03a`, MSM8960).

## Working
- Display (`Wendy` / `mipi_ams391pj01`, DSI command mode)
- Touch (`synaptics_rmi4_i2c`, `3-004b`)
- Keys (`gpio-keys`, PM8921 pwrkey)
- PM8921 BMS / charger
- Adreno 225 (`CONFIG_MSM_IOMMU_GPU_SYNC=y`)
- Wi-Fi (`prima_wlan`, WP8 Riva `0.1.1.0` HAL layout)
- Audio (WCD9310 / QDSP6, speaker + 3.5mm jack)
- LRA vibrator (`drivers/misc/arrow_vibrator.c`)

## Not working / out of scope
- Bluetooth, sensors, NFC
- Camera, modem/RIL

## Build
```sh
make ARCH=arm CROSS_COMPILE=arm-eabi- arrow_defconfig
make ARCH=arm CROSS_COMPILE=arm-eabi- -j$(nproc) zImage modules
```
