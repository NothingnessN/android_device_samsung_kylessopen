#
# Copyright (c) 2013, Rudolf Tammekivi.
#
# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 2 and
# only version 2 as published by the Free Software Foundation.
#

LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_MODULE := btmac

LOCAL_MODULE_TAGS := optional

LOCAL_CFLAGS := -DLOG_TAG=\"BT_MAC\"

LOCAL_SRC_FILES := \
	btmac.c

LOCAL_SHARED_LIBRARIES := libc libcutils liblog

# The stock oncrpc/nv blobs are installed from the legacy vendor set.
LOCAL_LDFLAGS += -L$(TOP)/vendor/samsung/kylessopen/proprietary/legacy/system/lib -loncrpc -lnv

include $(BUILD_EXECUTABLE)
