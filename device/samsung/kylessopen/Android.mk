LOCAL_PATH := $(call my-dir)
KYLESSOPEN_PATH := $(LOCAL_PATH)

ifeq ($(TARGET_DEVICE),kylessopen)
include $(KYLESSOPEN_PATH)/liblights/Android.mk
include $(KYLESSOPEN_PATH)/libshims/displayinfo/Android.mk
include $(KYLESSOPEN_PATH)/libshims/camera/Android.mk
include $(KYLESSOPEN_PATH)/display-legacy/Android.mk
include $(KYLESSOPEN_PATH)/rmt_storage/Android.mk
include $(KYLESSOPEN_PATH)/libaudio/Android.mk
include $(KYLESSOPEN_PATH)/libbt-vendor/Android.mk
include $(KYLESSOPEN_PATH)/btmac/Android.mk
endif
