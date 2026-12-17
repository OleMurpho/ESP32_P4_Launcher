/* One-shot isolated boot. No App Manager, DevLink, C6 networking, Store,
 * file manager, USB host, or home tasks can touch /sd while USB owns it. */
#include "usb_storage.h"
#include "bsp.h"
#include "lx_comp.h"
#include "lx_gfx.h"
#include "lx_usbd.h"
#include "esp_attr.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_vfs_fat.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

#define STORAGE_MAGIC 0x53444D53u
static RTC_NOINIT_ATTR uint32_t s_request;

/* Limit the initial contribution to the reference 4.3" board, including v3.
 * Expand only after checking the device-port wiring on the other boards. */
bool usb_storage_supported(void)
{
    const char *id = bsp_info()->id;
    return !strcmp(id, "guition_p4_43") || !strcmp(id, "guition_p4_43_v3");
}

bool usb_storage_requested(void)
{
    bool requested = s_request == STORAGE_MAGIC && esp_reset_reason() == ESP_RST_SW;
    s_request = 0; /* one shot, including failure/panic */
    return requested && usb_storage_supported();
}

void usb_storage_request_restart(void)
{
    s_request = STORAGE_MAGIC;
    esp_restart();
}

static void center(lx_canvas_t *c, int y, const char *text, uint16_t color, int scale)
{
    lx_text(c, (c->w - lx_text_width(text, scale)) / 2, y, text, color, scale);
}

static void draw(const char *state, const char *detail, bool safe)
{
    const bsp_info_t *b = bsp_info();
    uint16_t *fb = lx_comp_launcher_begin();
    if (!fb) return;
    lx_canvas_t c;
    lx_canvas_init(&c, fb, b->display_w, b->display_h, b->display_rot);
    lx_fill(&c, 0, 0, c.w, c.h, LX_RGB(16, 25, 43));
    center(&c, 48, "USB SD STORAGE", LX_RGB(224, 240, 255), 3);
    center(&c, 128, state, safe ? LX_RGB(102, 220, 159) : LX_RGB(105, 181, 255), 2);
    center(&c, 184, detail, LX_RGB(220, 230, 243), 2);
    center(&c, 235, "Do not remove the SD card.", LX_RGB(220, 230, 243), 2);
    lx_fill(&c, 100, c.h - 115, c.w - 200, 80, LX_RGB(38, 84, 150));
    center(&c, c.h - 100, safe ? "Hold to return to Launcher" : "Eject on PC, then hold here",
           LX_RGB(255, 255, 255), 2);
    center(&c, c.h - 64, "2 seconds", LX_RGB(215, 230, 250), 1);
    lx_comp_launcher_end();
}

void usb_storage_run(void)
{
    /* Display and touch may be used, but no normal startup services. */
    if (bsp_display_init() != ESP_OK || lx_comp_init() != ESP_OK || bsp_touch_init() != ESP_OK)
        esp_restart();
    draw("Preparing card...", "Starting isolated USB mode", false);
    sdmmc_card_t *card = NULL;
    esp_err_t err = bsp_sdcard_mount("/sd");
    if (err == ESP_OK) err = lx_fat_sdcard_detach_for_usb("/sd", &card);
    if (err == ESP_OK) err = lx_usbd_msc_start(card);
    if (err != ESP_OK) {
        draw("Unable to start USB storage", "Returning to normal Launcher...", true);
        vTaskDelay(pdMS_TO_TICKS(3500));
        esp_restart();
    }
    bool seen_host = false;
    int64_t held_since = 0, next_draw = 0;
    for (;;) {
        lx_usbd_msc_poll();
        bool connected = lx_usbd_msc_connected();
        if (connected) seen_host = true;
        bool ejected = lx_usbd_msc_ejected();
        int64_t now = esp_timer_get_time();
        if (now >= next_draw) {
            draw(ejected ? "PC ejected the card" : connected ? "Connected to PC" : "Waiting for PC",
                 ejected ? "Safe to return." : connected ? "Use Windows Explorer." : "Connect the DevLink USB port.",
                 ejected || !seen_host);
            next_draw = now + 500000;
        }
        /* A long press is an explicit confirmation of safe removal, including
         * systems whose safe-removal command doesn't send START STOP UNIT.
         * Do not interpret USB reset, suspend or detach as a safe eject. */
        bsp_touch_point_t pt;
        int w, h;
        lx_comp_display_size(&w, &h);
        bool held = bsp_touch_read(&pt, 1) > 0 && pt.x >= 100 && pt.x < w - 100 &&
                    pt.y >= h - 115 && pt.y < h - 35;
        if (!held) held_since = 0;
        else if (!held_since) held_since = now;
        else if (now - held_since >= 2000000) break;
        vTaskDelay(1);
    }
    /* No command callbacks can race this: the polling loop has stopped and
     * all SD writes complete synchronously. A fresh boot mounts FAT anew. */
    lx_usbd_msc_stop();
    esp_restart();
}
