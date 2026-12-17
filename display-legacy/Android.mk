# Legacy PMEM/ashmem display HAL for msm7x27a.
#
# Only the modules needed for first light are built: gralloc.msm7x27a,
# libmemalloc and libgenlock (plus the small qdutils composition helper).
# copybit, overlay, tilerenderer and hwcomposer stay out until a later stage.

LOCAL_PATH := $(call my-dir)

ifeq ($(TARGET_QCOM_DISPLAY_VARIANT),legacy)
include $(call all-makefiles-under,$(LOCAL_PATH))
endif
