# USB SD Storage (experimental)

Settings → USB SD → Start on Guition 4.3" (v1.x or v3.x). Connect the
PC to the usual USB Serial/JTAG/DevLink port. The launcher closes SD and
reboots once into an isolated native Full-Speed USB MSC mode. Only
display, touch, SDMMC and the device USB controller are used; the normal
launcher, its filesystem clients, network and host USB drivers do not start.

Eject the removable drive in the PC operating system first, then hold
the on-screen return button for two seconds. A new boot restores the
normal Launcher and remounts FAT. A disconnect/suspend does not mean safe
eject. On hosts that don't issue SCSI START STOP UNIT with eject, the
long press is a manual confirmation of OS-level safe removal.

Start with a spare, backed-up FAT32 microSD. No auto-formatting is added.
Only already-mountable 512-byte-sector SD cards are supported. The first
version deliberately does not implement HS port-role switching, other
boards, or simultaneous device-side SD access. The USB development PID
0x82F1 is provisional and requires maintainer review before release.

## Validation

Host backend check:
  gcc -std=c11 -Wall -Wextra -Werror -Itests/host/msc_stubs -Icomponents/lx_usbd components/lx_usbd/lx_msc.c tests/host/msc_backend_test.c -o /tmp/p4_msc_test
  /tmp/p4_msc_test

This exercises real callback code with mocked SDMMC and TinyUSB: unaligned
and multi-sector reads/writes, preservation of adjacent bytes, DMA
alignment, out-of-range rejection, cache synchronization, eject and
latched errors. It is not a USB enumeration or hardware test.

Hardware test checklist:
- Build the intended launcher firmware with its pinned ESP-IDF and managed
  components; check partition image size, boot on both silicon revisions.
- Back up SD; use a spare FAT32 card; verify Settings button and display.
- Enumerate Windows USB MSC on the DevLink port; verify capacity.
- Copy/edit/rename/delete small and large files, compare SHA-256 from the
  PC before/after, then eject. Verify safe return and app listing.
- Verify cancellation, no SD, locked/busy file transfer, repeated cycles,
  unplug with no writes, and failed I/O. Use disposable media for removal
  mid-write: risk of host-side filesystem damage is unavoidable.
- Confirm DevLink reappears, HID PAPP works, host keyboard/USB disk and
  normal Wi-Fi still work on return; verify no SD clients during MSC boot.
- Test Windows safe removal also on systems that don't send START STOP UNIT.

Not compiled as ESP-IDF firmware or tested on a device yet.
