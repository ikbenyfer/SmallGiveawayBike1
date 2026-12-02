# Xbox 360 (libxenon) - bouwen in de Docker-image free60/libxenon (zie .github/workflows/build.yml)
.SUFFIXES:
ifeq ($(strip $(DEVKITXENON)),)
$(error "DEVKITXENON ontbreekt (gebruik de Docker-image free60/libxenon)")
endif

include $(DEVKITXENON)/rules

TARGET		:=	SmallGiveawayBike1
BUILD		:=	build
SOURCES		:=	. ../Game ../Render
DATA		:=
INCLUDES	:=	include .

CFLAGS	= -O2 -std=gnu99 -ffast-math -Wall -Wno-unused-parameter -Wno-unused-function -Wno-misleading-indentation \
          -DSGB_XENON -DSGB_SWGL $(MACHDEP) $(INCLUDE)
LDFLAGS	= $(MACHDEP) -Wl,--gc-sections -Wl,-Map,$(notdir $@).map
LIBS	:=	-lfat -lxenon -lz -lm
LIBDIRS	:=	$(DEVKITXENON)/usr

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT	:=	$(CURDIR)/$(TARGET)
export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR	:=	$(CURDIR)/$(BUILD)

CFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
export LD	:=	$(CC)
export OFILES	:=	$(CFILES:.c=.o)
export INCLUDE	:=	$(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
					$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
					-I$(CURDIR)/$(BUILD) -I$(LIBXENON_INC)
export LIBPATHS	:=	$(foreach dir,$(LIBDIRS),-L$(dir)/lib) -L$(LIBXENON_LIB)

.PHONY: $(BUILD) clean

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@rm -fr $(BUILD) $(OUTPUT).elf $(OUTPUT).elf32

else

DEPENDS	:=	$(OFILES:.o=.d)

$(OUTPUT).elf32: $(OUTPUT).elf
$(OUTPUT).elf: $(OFILES)

-include $(DEPENDS)

endif
