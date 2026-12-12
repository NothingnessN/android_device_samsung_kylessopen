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
BOARD_SYSTEMIMAGE_PARTITION_SIZE := 1258291200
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
# libEGL_*.so from /system/lib/egl, so no BOARD_EGL_CFG is installed. The Adreno
# blobs, gralloc.msm7x27a, libmemalloc and libgenlock are added in a later
# graphics stage; only the DisplayInfo shim is wired now.
TARGET_USES_ION := false

# Retain CM13's v30 policy format. KarmaKernel support is a Stage 3 prerequisite.
BOARD_SEPOLICY_DIRS += device/samsung/kylessopen/sepolicy
