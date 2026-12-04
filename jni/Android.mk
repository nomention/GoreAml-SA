LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE := ZoneDamage
AML_ABS := $(abspath $(AML_INC))
AML_SRCS := $(wildcard $(AML_ABS)/mod/*.cpp)
$(info AML sources: $(AML_SRCS))
LOCAL_SRC_FILES := main.cpp $(AML_SRCS)
LOCAL_C_INCLUDES += $(AML_INC)
LOCAL_CPPFLAGS += -std=c++17 -O2
LOCAL_LDLIBS += -llog
include $(BUILD_SHARED_LIBRARY)
