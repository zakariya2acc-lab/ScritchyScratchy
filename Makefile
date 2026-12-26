
.SUFFIXES:

TARGET      := ScritchyScratchy
BUILD       := build
SOURCES     := source
DATA        :=
INCLUDES    :=

ARCH        := -mthumb -mthumb-interwork

CFLAGS      := -g -Wall -O2 -mcpu=arm7tdmi -mtune=arm7tdmi \
               -fomit-frame-pointer -ffast-math $(ARCH)

CXXFLAGS    := $(CFLAGS) -fno-rtti -fno-exceptions
ASFLAGS     := -g $(ARCH)

LDFLAGS     := -specs=ds_arm9.specs -g $(ARCH) \
               -Wl,-Map,$(notdir $*).map

LIBS        := -lnds9
LIBDIRS     :=

include $(DEVKITPRO)/ds_rules
