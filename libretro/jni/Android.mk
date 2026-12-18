LOCAL_PATH := $(call my-dir)

CORE_DIR = $(LOCAL_PATH)/../..

include $(CORE_DIR)/libretro/Makefile.common

COREFLAGS := -DANDROID -D__LIBRETRO__ $(INCFLAGS) -Wno-c++11-narrowing

GIT_VERSION := " $(shell git rev-parse --short HEAD || echo unknown)"
ifneq ($(GIT_VERSION)," unknown")
	COREFLAGS += -DGIT_VERSION=\"$(GIT_VERSION)\"
endif

include $(CLEAR_VARS)
LOCAL_MODULE       := retro
LOCAL_SRC_FILES    := $(SOURCES_CXX) $(SOURCES_C)
LOCAL_CFLAGS       := $(COREFLAGS)
LOCAL_CXXFLAGS     := $(COREFLAGS)
LOCAL_LDFLAGS      := -Wl,-version-script=$(CORE_DIR)/libretro/link.T
LOCAL_LDLIBS       := -lz
LOCAL_CPP_FEATURES := exceptions

ifeq ($(A35),1)
  ifeq ($(TARGET_ARCH_ABI),arm64-v8a)
    # NDK r27c profile from held-out gameplay on RK3326.
    LOCAL_CFLAGS += -fprofile-use=$(LOCAL_PATH)/a35.profdata
    LOCAL_CFLAGS += -mllvm -static-func-full-module-prefix=false
    LOCAL_CFLAGS += -ffile-prefix-map=$(abspath $(CORE_DIR))=/nestopia
    LOCAL_LDFLAGS += -Wl,--strip-all
  endif
endif

include $(BUILD_SHARED_LIBRARY)
