LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := zygisk_cf_esp
LOCAL_SRC_FILES := module.cpp
LOCAL_CPPFLAGS := -std=c++17 -fno-exceptions -fno-rtti -I$(LOCAL_PATH)/include
LOCAL_LDLIBS := -ldl -llog
LOCAL_LDFLAGS := -Wl,-z,max-page-size=16384
include $(BUILD_SHARED_LIBRARY)
