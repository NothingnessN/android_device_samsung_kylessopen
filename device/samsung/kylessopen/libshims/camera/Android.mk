# Compatibility library for the prebuilt Samsung ICS camera HAL.
LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := libcamsh
LOCAL_MODULE_TAGS := optional
LOCAL_SRC_FILES := \
    camera_shim.cpp \
    MemoryHeapPmem.cpp
LOCAL_C_INCLUDES := \
    $(LOCAL_PATH) \
    device/samsung/kylessopen/display-legacy/include \
    system/media/camera/include
LOCAL_CFLAGS := -Wall -Werror -Wno-missing-field-initializers -fno-exceptions -fno-rtti -DHAVE_ANDROID_OS
LOCAL_SHARED_LIBRARIES := libbinder libutils libcutils liblog libdl libc libstdc++
LOCAL_LDFLAGS := -Wl,--no-undefined
include $(BUILD_SHARED_LIBRARY)
