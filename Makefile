
.SUFFIXES:

ifeq ($(strip $(DEVKITPRO)),)
$(error DEVKITPRO is not set)
endif

include $(DEVKITPRO)/libnds/Makefile

TARGET := ScritchyScratchy
BUILD := build
SOURCES := .
DATA :=
INCLUDES :=

ARCH := -mthumb -mthumb-interwork

CFLAGS := -g -Wall -O2 \
          -mcpu=arm946e-s \
          -mtune=arm946e-s \
          $(ARCH) \
          -DARM9

LDFLAGS :=

