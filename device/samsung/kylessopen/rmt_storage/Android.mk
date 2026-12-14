LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := rmt_storage
LOCAL_MODULE_TAGS := optional
LOCAL_SRC_FILES := rmt_storage.c
LOCAL_CFLAGS := -Wall -Wextra -Wno-unused-parameter
LOCAL_MODULE_PATH := $(TARGET_ROOT_OUT)/sbin
LOCAL_UNSTRIPPED_PATH := $(TARGET_ROOT_OUT_UNSTRIPPED)/sbin
include $(BUILD_EXECUTABLE)
