LOCAL_PATH := $(call my-dir)
include $(LOCAL_PATH)/../common.mk
include $(CLEAR_VARS)

# Only the pieces alloc_controller.cpp needs: comptype.h is header-only and
# asks MDPVersion for the panel's MDP revision.
LOCAL_MODULE                  := libqdutils
LOCAL_MODULE_TAGS             := optional
LOCAL_SHARED_LIBRARIES        := $(common_libs) libdl libui libcutils
LOCAL_C_INCLUDES              := $(common_includes)
LOCAL_CFLAGS                  := $(common_flags)
LOCAL_ADDITIONAL_DEPENDENCIES := $(common_deps)
LOCAL_SRC_FILES               := mdp_version.cpp profiler.cpp
include $(BUILD_SHARED_LIBRARY)
