# Legacy PMEM/ashmem display HAL for msm7x27a.
#
# Build the legacy PMEM/ashmem allocator, genlock, qdutils helpers and the
# CPU-only HWC 1.0 experiment. MDP copybit and MDP4 overlay modules are excluded.

LOCAL_PATH := $(call my-dir)

ifeq ($(TARGET_QCOM_DISPLAY_VARIANT),legacy)
include $(call all-makefiles-under,$(LOCAL_PATH))
endif
