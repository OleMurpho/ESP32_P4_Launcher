# ESP-NOW only (experimental)

Settings → Wi-Fi and time → ESP-NOW only. Toggle and restart the device
to apply. This keeps the saved SSID/password untouched, but suppresses
the launcher's scanning, auto-join and reconnect policy, including app NET
scans, STA joins and SoftAP requests. Ethernet is unchanged. The C6
hosted link and the Wi-Fi radio remain available on demand for ESPN.
Normal Wi-Fi operation resumes after switching off and restarting.

An ESPN app can request an allowed channel with start(channel). In this
mode the launcher fails with PAPP_E_IO if an explicit request returned a
different channel, instead of treating the old channel as success.
The app can choose its own channel: there is no global fixed channel.
Channel 0 continues to mean the existing channel.

This only controls the launcher's Wi-Fi operations, not interference
from nearby Wi-Fi networks. The C6 firmware must support ESPN; firmware
from other vendors may have different autonomous connection behaviour.

## Test plan (requires a device)
- Save a working network; enable the option, power cycle, open Wi-Fi
  settings: no scan, association, retry or DHCP; saved credentials intact.
- Use USB DevLink and ESPN app; test start(1), start(6), start(8), start(11),
  and compare ESPN info().channel with the requested channel; check packet
  transfers, repeats, RSSI and latency. Confirm channel mismatch is an error.
- Test scan requests (UI/NET/diagnostic), NET join, SoftAP, failed radio start,
  pause/resume, app exit and relaunch. Check for unwanted channel excursions
  with Wi-Fi capture or a second radio.
- Turn the mode off, restart and verify the saved network reconnects.
- Confirm normal mode is the default and existing Wi-Fi/app behavior unchanged.

Tested (PR #159): Guition 7" v3.2 in this mode, start(6) -> channel 6, ping/pong with a 7" v1.0
on channel 11 (50/50); off + restart rejoins the saved network. Not tried: another board in this mode on
other channels, app NET scan/join/SoftAP refusals.
