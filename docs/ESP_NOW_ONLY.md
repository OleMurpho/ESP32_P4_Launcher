# ESP-NOW only (experimental)

Settings → Wi-Fi and time → ESP-NOW only. Toggle to apply without restarting the device. A pending transition waits
for any in-progress blocking scan to finish, then stops/restarts Wi-Fi
(not the P4 or C6), cancels retries, and persists the setting. This keeps the saved SSID/password untouched, but suppresses
the launcher's scanning, auto-join and reconnect policy, including app NET
scans, STA joins and SoftAP requests. Ethernet is unchanged. The C6
hosted link and the Wi-Fi radio remain available on demand for ESPN.
Normal Wi-Fi operation resumes after switching off; the saved network is
joined again. Ethernet is unchanged.

An ESPN app can request an allowed channel with start(channel). In this
mode the launcher fails with PAPP_E_IO if an explicit request returned a
different channel, instead of treating the old channel as success.
The app can choose its own channel: there is no global fixed channel.
Channel 0 continues to mean the existing channel.

This only controls the launcher's Wi-Fi operations, not interference
from nearby Wi-Fi networks. The C6 firmware must support ESPN; firmware
from other vendors may have different autonomous connection behaviour.

## PAPP control (ESPN interface v2)

The appended `get_only()` and `set_only(bool)` members are optional. The SDK
keeps the minimum import version at 1, so previously built PAPPs need no
recompile, and new apps can still run on older firmware. The SDK helpers
check both interface version and size before calling the new functions:

```c
int mode = papp_espn_get_only();  // 0 normal, 1 only, negative if unavailable
if (mode == 0) {
    int r = papp_espn_set_only(true); // wait for transition, persist in NVS
    if (r != PAPP_E_OK) { /* report the failure to the user */ }
}
// Start ESPN on the chosen channel only after a successful transition.
```

To restore normal Wi-Fi, call `papp_espn()->stop()` if a session is active,
then `papp_espn_set_only(false)`. An active session must be stopped before
changing the mode (the API returns PAPP_E_LIMIT otherwise). On timeout or
app exit a queued transition may finish later: check the resulting mode
before starting a session. The setting is global and persistent, not an
app-local preference. Apps should expose an explicit user control rather
than silently changing it. The policy does not hide the saved file from
filesystem APIs, and is not a security boundary.

## Test plan (requires a device)
- Save a working network; enable the option while connected and during a scan,
  confirm no P4 reboot; then power cycle, open Wi-Fi
  settings: no scan, association, retry or DHCP; saved credentials intact.
- Use USB DevLink and ESPN app; test start(1), start(6), start(8), start(11),
  and compare ESPN info().channel with the requested channel; check packet
  transfers, repeats, RSSI and latency. Confirm channel mismatch is an error.
- Test scan requests (UI/NET/diagnostic), NET join, SoftAP, failed radio start,
  pause/resume, app exit and relaunch. Check for unwanted channel excursions
  with Wi-Fi capture or a second radio.
- Turn the mode off and verify the saved network reconnects without reboot.
- From a PAPP, enable/disable using the SDK helpers, before and after a stopped
  ESPN session. Confirm legacy PAPP binaries still run and older firmware
  reports PAPP_E_UNSUPPORTED for the new helpers.
- Confirm normal mode is the default and existing Wi-Fi/app behavior unchanged.

Tested (PR #159): Guition 7" v3.2 in this mode, start(6) -> channel 6, ping/pong with a 7" v1.0
on channel 11 (50/50); off + restart rejoins the saved network. Not tried: another board in this mode on
other channels, app NET scan/join/SoftAP refusals.
