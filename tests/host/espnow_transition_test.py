#!/usr/bin/env python3
"""Exercise the actual network-task mode transition with mock radio/NVS calls.

This is not a hardware or concurrency test. Run with a host C compiler:
    python tests/host/espnow_transition_test.py
"""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
src = (root / 'components/lx_net/lx_net.c').read_text()
fn = src[src.index('static void apply_mode(void)'):src.index('static void retry_fire', src.index('static void apply_mode(void)'))]
stubs = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_ERR_INVALID_STATE 1
#define LX_NET_IDLE 1
#define LX_NET_OFF 2
#define LX_NET_CONNECTING 3
static atomic_bool s_espnow_only;
static atomic_int s_mode_request, s_mode_error;
static bool s_app, s_temp, s_save, s_want, s_started, s_paused, diag_busy;
static int s_retry_timer, s_retries, s_joined_us, s_sta_chan, s_ap_count, s_state;
static char s_ip[16], s_ssid[33], s_pass[65], s_saved_ssid[33], s_saved_pass[65], s_aps[64];
static int stop_count, start_count, join_count, persist_count, retry_count, stop_error, start_error, nvs_error;
static bool persisted;
static bool lx_net_diag_busy(void) { return diag_busy; }
static int esp_timer_stop(int t) { retry_count++; return 0; }
static void ap_stop(void) {}
static int esp_wifi_disconnect(void) { assert(s_mode_request); return 0; }
static int esp_wifi_stop(void) { assert(s_mode_request); stop_count++; return stop_error; }
static int wifi_start(void) { assert(s_mode_request); start_count++; return start_error; }
static int save_mode(bool b) { persist_count++; if (!nvs_error) persisted=b; return nvs_error; }
static bool file_load(void) { strcpy(s_ssid,"saved"); strcpy(s_pass,"password"); return true; }
static bool radio_start(void) { s_started=true; return true; }
static void join(void) { assert(!s_espnow_only && !s_mode_request); join_count++; }
'''
tests = r'''
int main(void) {
    s_started=true; s_want=true; s_ap_count=8; strcpy(s_ssid,"saved"); strcpy(s_pass,"password");
    s_mode_request=2; apply_mode();
    assert(s_espnow_only && persisted && !s_mode_request && !s_mode_error);
    assert(!s_want && s_ap_count==0 && !strcmp(s_pass,"password"));
    assert(stop_count==1 && start_count==1 && retry_count==1 && join_count==0);
    s_mode_request=1; apply_mode();
    assert(!s_espnow_only && !persisted && s_want && join_count==1);
    s_app=true; s_mode_request=2; apply_mode();
    assert(!s_espnow_only && s_mode_error==ESP_ERR_INVALID_STATE && stop_count==2);
    s_mode_request=6; apply_mode(); /* explicit app request */
    assert(s_espnow_only && persisted && stop_count==3);
    s_mode_request=5; apply_mode();
    assert(!s_espnow_only && !persisted && join_count==2);
    s_app=false; diag_busy=true; s_mode_request=2; apply_mode();
    assert(!s_espnow_only && s_mode_error==ESP_ERR_INVALID_STATE);
    diag_busy=false; stop_error=7; s_mode_request=2; apply_mode();
    assert(!s_espnow_only && !persisted && s_mode_error==7 && join_count==3);
    stop_error=0; nvs_error=8; s_mode_request=2; apply_mode();
    assert(!s_espnow_only && !persisted && s_mode_error==8 && join_count==4);
    nvs_error=0; start_error=9; s_mode_request=2; apply_mode();
    assert(!s_espnow_only && s_paused && s_mode_error==9 && join_count==4);
    start_error=0; s_started=false; s_paused=false; s_mode_request=2; apply_mode();
    assert(s_espnow_only && persisted && !s_mode_error && join_count==4);
    puts("Mock mode transition: PASS");
}
'''
with tempfile.TemporaryDirectory() as d:
    f = Path(d) / 'mode.c'
    f.write_text(stubs + fn + tests)
    exe = Path(d) / 'mode'
    subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', str(f), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
