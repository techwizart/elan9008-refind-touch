.RECIPEPREFIX := >

TARGET := elan9008_abs

SRC_DIR := src
BUILD_DIR := build

SRC := $(SRC_DIR)/$(TARGET).c
OBJ := $(BUILD_DIR)/$(TARGET).o
SO := $(BUILD_DIR)/$(TARGET).so
EFI := $(BUILD_DIR)/$(TARGET).efi

EFI_INC := /usr/include/efi
EFI_INC_ARCH := /usr/include/efi/x86_64
EFI_LIB := /usr/lib
EFI_LDS := /usr/lib/elf_x86_64_efi.lds
EFI_CRT0 := /usr/lib/crt0-efi-x86_64.o

ESP ?= /boot
REFIND_DRIVER_DIR := $(ESP)/EFI/refind/drivers_x64

CC := gcc
LD := ld.bfd
OBJCOPY := objcopy

CFLAGS := \
  -I$(EFI_INC) \
  -I$(EFI_INC_ARCH) \
  -fpic \
  -fshort-wchar \
  -mno-red-zone \
  -fno-stack-protector \
  -fno-stack-check \
  -DEFI_FUNCTION_WRAPPER

LDFLAGS := \
  -nostdlib \
  -znocombreloc \
  -T $(EFI_LDS) \
  -shared \
  -Bsymbolic \
  $(EFI_CRT0) \
  $(OBJ) \
  -L$(EFI_LIB) \
  --start-group \
  -lefi \
  -lgnuefi \
  --end-group

OBJCOPY_FLAGS := \
  -j .text \
  -j .rodata \
  -j .sdata \
  -j .data \
  -j .dynamic \
  -j .dynsym \
  -j .rel \
  -j .rela \
  -j .reloc \
  -O efi-bsdrv-x86_64

.PHONY: all clean install dirs

all: $(EFI)

dirs:
> mkdir -p $(BUILD_DIR)

$(OBJ): $(SRC) | dirs
> $(CC) $(CFLAGS) -c $(SRC) -o $(OBJ)

$(SO): $(OBJ)
> $(LD) $(LDFLAGS) -o $(SO)

$(EFI): $(SO)
> $(OBJCOPY) $(OBJCOPY_FLAGS) $(SO) $(EFI)

install: $(EFI)
> mkdir -p "$(REFIND_DRIVER_DIR)"
> cp "$(EFI)" "$(REFIND_DRIVER_DIR)/$(TARGET).efi"

clean:
> rm -rf $(BUILD_DIR)
