# Nintendo DS homebrew build using devkitPro/libnds
TARGET := flipnote_ds
BUILD := build
SOURCES := source
DATA :=
INCLUDES :=

ARCH := -mthumb -mthumb-interwork
CFLAGS := -g -Wall -O2 -ffunction-sections -fdata-sections $(ARCH)
CFLAGS += $(INCLUDES) -DARM9
CXXFLAGS := $(CFLAGS) -fno-rtti -fno-exceptions
ASFLAGS := $(ARCH)
LDFLAGS := -specs=ds_arm9.specs $(ARCH) -Wl,--gc-sections
LIBS := -lnds9

include $(DEVKITPRO)/libnds/include/nds_rules
