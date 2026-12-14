# Common definitions for the msm7x27a legacy display HAL.
#
# Adapted from KylessOpenlp/android_hardware_qcom_display-legacy (cm-12.0,
# 7f5a98713dc0e877a801101424a083ba5374aecd).  The upstream tree is built as
# hardware/qcom/display-legacy; this copy lives in the device tree, so every
# include is derived from the including module's LOCAL_PATH instead of a fixed
# hardware/qcom path.

display_legacy_root := $(LOCAL_PATH)/..

common_includes := $(display_legacy_root)/include
common_includes += $(display_legacy_root)/libgralloc
common_includes += $(display_legacy_root)/libgenlock
common_includes += $(display_legacy_root)/libqdutils

# PMEM, genlock and the MDP headers come from the kernel this product builds,
# so use the exported kernel headers rather than a copy in this tree.
KERNEL_HEADERS := $(TARGET_OUT_INTERMEDIATES)/KERNEL_OBJ/usr
common_includes += $(KERNEL_HEADERS)/include
kernel_includes := $(KERNEL_HEADERS)/include
common_deps := $(KERNEL_HEADERS)

ifeq ($(TARGET_USES_POST_PROCESSING),true)
    common_flags     += -DUSES_POST_PROCESSING
    common_includes += $(TARGET_OUT_HEADERS)/pp/inc
endif

common_header_export_path := qcom/display-legacy

# Common libraries external to the display HAL.
common_libs := liblog libutils libcutils libhardware

common_flags := -DDEBUG_CALC_FPS -Wno-missing-field-initializers

ifeq ($(TARGET_USES_ION),true)
    common_flags += -DUSE_ION
endif

ifeq ($(ARCH_ARM_HAVE_NEON),true)
    common_flags += -D__ARM_HAVE_NEON
endif

ifeq ($(TARGET_NO_HW_VSYNC),true)
    common_flags += -DNO_HW_VSYNC
endif
