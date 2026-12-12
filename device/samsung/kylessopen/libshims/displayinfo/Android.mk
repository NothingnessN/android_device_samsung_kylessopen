# UNBUILT / UNVERIFIED.
LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := libdisplayinfoshim
LOCAL_MODULE_TAGS := optional
LOCAL_SRC_FILES := displayinfo_shim.cpp
LOCAL_CFLAGS := -Wall -Werror -fno-exceptions -fno-rtti
LOCAL_SHARED_LIBRARIES := libc
LOCAL_LDFLAGS := -Wl,--no-undefined
include $(BUILD_SHARED_LIBRARY)
