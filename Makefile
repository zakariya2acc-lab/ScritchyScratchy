
.SUFFIXES:

ifeq ($(strip $(DEVKITPRO)),)
$(error DEVKITPRO is not set)
endif

TARGET := ScritchyScratchy
BUILD := build
SOURCES := .
DATA :=
INCLUDES :=

ARCH := -mthumb -mthumb-interwork

CFLAGS := -g -Wall -O2 \
          -mcpu=arm946e-s \
          -mtune=arm946e-s \
          $(ARCH)

CXXFLAGS := $(CFLAGS)

ASFLAGS := $(ARCH)

LDFLAGS := -specs=ds_arm9.specs \
           -g $(ARCH) \
           -Wl,-Map,$(notdir $*).map

LIBS := -lnds9

include $(DEVKITPRO)/libnds/Makefile
