
# ELAN9008 rEFInd Touch Driver

UEFI `EFI_ABSOLUTE_POINTER_PROTOCOL` driver for the ELAN9008 I2C-HID touchscreen used in the ASUS ROG Flow Z13 2025.

This driver makes the touchscreen usable inside rEFInd by exposing the ELAN9008 touch controller as a UEFI Absolute Pointer device.

## Status

Experimental but working on:

* ASUS ROG Flow Z13 2025
* Model: `GZ302EA`
* Touch controller: `ELAN9008`
* HID ID: `04F3:43C7`
* Target boot manager: `rEFInd`

This is not a generic touchscreen driver. It contains hardware-specific assumptions for the Flow Z13 2025 platform.

## What it does

The driver:

* locates the firmware-provided I2C master protocol;
* probes for the ELAN9008 I2C-HID device;
* reads the HID and report descriptors;
* parses touch X/Y/tip fields from the HID report descriptor;
* powers/resets the I2C-HID device;
* polls the touchscreen interrupt GPIO;
* installs `EFI_ABSOLUTE_POINTER_PROTOCOL`;
* lets rEFInd use the touchscreen as a pointer device.

## Hardware assumptions

Current hardcoded assumptions:

```c
GPIO_MMIO_BASE = 0xFED81500
GPIO_IRQ_PIN   = 9
ELAN_I2C_ADDR  = 0x10
Vendor ID      = 0x04F3
Product ID     = 0x43C7
```

These values are known to work on the ASUS ROG Flow Z13 2025 GZ302EA.

Other devices may need code changes.

## Repository layout

```text
.
├── Makefile
├── README.md
├── src
│   └── elan9008_abs.c
└── build
    ├── elan9008_abs.o
    ├── elan9008_abs.so
    └── elan9008_abs.efi
```

`build/` is generated and should not be committed.

## Build requirements

On Arch Linux:

```bash
sudo pacman -S gcc binutils gnu-efi make
```

Required gnu-efi files are expected at:

```text
/usr/include/efi
/usr/include/efi/x86_64
/usr/lib/elf_x86_64_efi.lds
/usr/lib/crt0-efi-x86_64.o
/usr/lib/libefi.a
/usr/lib/libgnuefi.a
```

On other distributions, gnu-efi paths may differ.

## Build

```bash
make
```

Output:

```text
build/elan9008_abs.efi
```

## Install

Copy the built EFI driver into a rEFInd driver directory.

Example:

```bash
sudo make install ESP=/boot
```

or:

```bash
sudo make install ESP=/boot/efi
```

This installs the driver to:

```text
$ESP/EFI/refind/drivers_x64/elan9008_abs.efi
```

Then make sure rEFInd scans that directory. In `refind.conf`:

```text
scan_driver_dirs drivers_x64
```

Also enable touch input:

```text
enable_touch
```

## Manual install

```bash
sudo mkdir -p /boot/EFI/refind/drivers_x64
sudo cp build/elan9008_abs.efi /boot/EFI/refind/drivers_x64/
```

Adjust `/boot` if your EFI system partition is mounted elsewhere.

Common ESP mount paths:

```text
/boot
/efi
/boot/efi
```

## Secure Boot

This driver is unsigned.

With Secure Boot enabled, firmware or rEFInd may refuse to load it unless you sign it with a trusted key.

For simple testing, disable Secure Boot.

## Usage

After installation, reboot into rEFInd.

If the driver loads correctly, touchscreen input should work inside the rEFInd menu.

## Known limitations

* Hardware-specific to ELAN9008 on ASUS ROG Flow Z13 2025.
* Uses hardcoded GPIO MMIO base and interrupt pin.
* Only implements the minimal Absolute Pointer protocol needed by rEFInd.
* No multitouch support.
* No gesture support.
* No runtime OS driver functionality.
* Intended only for pre-boot UEFI usage.

## Troubleshooting

### rEFInd freezes

This usually means the driver is reading I2C when no touch report is pending, causing the firmware I2C master to block.

The current driver avoids this by reading only when the GPIO interrupt line is asserted.

### Driver does not load

Check:

* file is copied to a scanned rEFInd driver directory;
* `scan_driver_dirs` includes that directory;
* Secure Boot is disabled or the driver is signed;
* the binary was built as `efi-bsdrv-x86_64`.

### Touch does not work

Check that your device actually uses:

```text
ELAN9008 / 04F3:43C7
```

This driver is not expected to work unchanged on other touchscreen controllers.

## Clean build files

```bash
make clean
```

## License

MIT License.

Use at your own risk. This is low-level firmware code and can hang pre-boot input if adapted incorrectly.
