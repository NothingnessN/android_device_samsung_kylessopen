#
# Copyright (C) 2013 The Android Open-Source Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#
# UNBUILT / UNVERIFIED: CM13 bring-up for GT-S7560.

# Platform
TARGET_ARCH := arm
TARGET_ARCH_VARIANT := armv7-a-neon
TARGET_CPU_ABI := armeabi-v7a
TARGET_CPU_ABI2 := armeabi
# CM13 bionic has no Cortex-A5 variant; use generic ARMv7/NEON code.
TARGET_CPU_VARIANT := generic
TARGET_BOARD_PLATFORM := msm7x27a
# Device-specific CameraParameters extras for the legacy Samsung camera blob.
TARGET_SPECIFIC_HEADER_PATH := device/samsung/kylessopen/include
TARGET_BOOTLOADER_BOARD_NAME := kylessopen
TARGET_NO_BOOTLOADER := true
TARGET_NO_RADIOIMAGE := true

# Kernel
TARGET_KERNEL_SOURCE := kernel/samsung/kylessopen
TARGET_KERNEL_CONFIG := karma_defconfig
BOARD_KERNEL_CMDLINE := androidboot.hardware=kylessopen
ifeq ($(TARGET_BUILD_VARIANT),userdebug)
BOARD_KERNEL_CMDLINE += androidboot.selinux=permissive
endif
BOARD_KERNEL_BASE := 0x00200000
BOARD_KERNEL_PAGESIZE := 4096

# Filesystem
BOARD_BOOTIMAGE_PARTITION_SIZE := 12582912
BOARD_RECOVERYIMAGE_PARTITION_SIZE := 12582912
BOARD_SYSTEMIMAGE_PARTITION_SIZE := 1153433600
BOARD_USERDATAIMAGE_PARTITION_SIZE := 1946804224
BOARD_FLASH_BLOCK_SIZE := 131072
TARGET_USERIMAGES_USE_EXT4 := true
TARGET_USERIMAGES_USE_F2FS := true

# Recovery uses the CM13 init and UI with the device's own partition map.
TARGET_RECOVERY_FSTAB := device/samsung/kylessopen/recovery/fstab.kylessopen

# Graphics (UNBUILT / UNVERIFIED). This kernel has CONFIG_ION unset, PMEM and
# genlock, so the legacy PMEM/ashmem allocator is selected when TARGET_USES_ION
# is not true. Keep it explicitly false so an inherited value cannot switch the
# display stack to ION. CM13's EGL loader does not read egl.cfg: it picks
# libEGL_*.so from /system/lib/egl, so no BOARD_EGL_CFG is installed.
TARGET_USES_ION := false
TARGET_BOARD_PLATFORM_GPU := qcom-adreno200
BOARD_USES_ADRENO_200 := true
# Selects the device-local PMEM/ashmem display HAL and CPU-copy HWC 1.0.
# PPP/MSMFB_BLIT is deliberately disabled pending an interrupt-safe drain proof.
TARGET_QCOM_DISPLAY_VARIANT := legacy
# Keep software vsync; the HWC does not advertise hardware vsync.
TARGET_NO_HW_VSYNC := true
# Enables the device-local bionic textrel exception for the Adreno blobs.
KYLESSOPEN_GRAPHICS := adreno200

# Wi-Fi (AR6003 over SDIO; modules are built by the kernel).
BOARD_WLAN_DEVICE := ath6kl
WPA_SUPPLICANT_VERSION := VER_0_8_X
BOARD_WPA_SUPPLICANT_DRIVER := NL80211
BOARD_HOSTAPD_DRIVER := NL80211
WIFI_DRIVER_MODULE_PATH := "/system/lib/modules/ath6kl_sdio.ko"
WIFI_DRIVER_MODULE_NAME := "ath6kl_sdio"
WIFI_EXT_MODULE_PATH := "/system/lib/modules/cfg80211.ko"
WIFI_EXT_MODULE_NAME := "cfg80211"
WIFI_DRIVER_FW_PATH_STA := "sta"
WIFI_DRIVER_FW_PATH_AP := "ap"
WIFI_DRIVER_FW_PATH_P2P := "p2p"

# Bluetooth (QCA over /dev/ttyHS0, vendor library supplies the HCI attach).
BOARD_HAVE_BLUETOOTH := true
BOARD_BLUETOOTH_BDROID_BUILDCFG_INCLUDE_DIR := device/samsung/kylessopen/bluetooth

# Device audio HAL and policy live in device/samsung/kylessopen/libaudio.
TARGET_PROVIDES_LIBAUDIO := true

# Build AOSP libril.so: the stock rild (legacy blob) links against it, and
# CM's libreference-ril always depends on it.  The vendor supplies only the
# QMI/QCRIL implementation libraries (libril-qc-*.so), not libril.so itself,
# so leaving this true made the build fail on a missing libril target.
BOARD_PROVIDES_LIBRIL := false

# Extra system properties (Wi-Fi, Bluetooth, RIL, performance).
TARGET_SYSTEM_PROP := device/samsung/kylessopen/system.prop

# Retain CM13's v30 policy format. KarmaKernel support is a Stage 3 prerequisite.
BOARD_SEPOLICY_DIRS += device/samsung/kylessopen/sepolicy
