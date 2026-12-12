LOCAL_PATH := $(call my-dir)

ifeq ($(TARGET_DEVICE),kylessopen)
include $(LOCAL_PATH)/liblights/Android.mk
include $(LOCAL_PATH)/libshims/displayinfo/Android.mk
endif
