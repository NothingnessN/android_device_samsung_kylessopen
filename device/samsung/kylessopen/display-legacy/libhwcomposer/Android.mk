LOCAL_PATH := $(call my-dir)
include $(LOCAL_PATH)/../common.mk
include $(CLEAR_VARS)

LOCAL_MODULE := hwcomposer.$(TARGET_BOARD_PLATFORM)
LOCAL_MODULE_PATH := $(TARGET_OUT_SHARED_LIBRARIES)/hw
LOCAL_MODULE_TAGS := optional
LOCAL_C_INCLUDES := $(common_includes) \
    $(TOP)/hardware/libhardware/include \
    $(TOP)/frameworks/native/opengl/include
LOCAL_SHARED_LIBRARIES := liblog libcutils libhardware libEGL libGLESv1_CM \
    libgenlock libdl
LOCAL_CFLAGS := $(common_flags) -Wall -Wextra
LOCAL_CPPFLAGS := -std=gnu++11
LOCAL_SRC_FILES := hwc-reference.cpp
LOCAL_ADDITIONAL_DEPENDENCIES := $(common_deps)

include $(BUILD_SHARED_LIBRARY)
