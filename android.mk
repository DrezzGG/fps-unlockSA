LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_CPP_EXTENSION := .cpp .cc

ifeq ($(TARGET_ARCH_ABI), armeabi-v7a)
    LOCAL_MODULE := VSyncUnlockFps32
else
    LOCAL_MODULE := VSyncUnlockFps64
endif

LOCAL_SRC_FILES := main.cpp \
    deps/aml/mod/logger.cpp \
    deps/aml/mod/config.cpp

LOCAL_C_INCLUDES := $(LOCAL_PATH)/deps/aml $(LOCAL_PATH)/deps/psdk
LOCAL_CXXFLAGS += -O2 -DNDEBUG -std=c++17
LOCAL_LDLIBS += -llog -ldl -lEGL

include $(BUILD_SHARED_LIBRARY)
