/*
* Copyright 2025 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/

#include "events_init.h"
#include <stdio.h>
#include "lvgl.h"

#if LV_USE_GUIDER_SIMULATOR && LV_USE_FREEMASTER
#include "freemaster_client.h"
#endif
static const char *TAG = "SLIDER_EVENT";

static void screen_img_1_event_handler (lv_event_t *e)
{
    audio_player_state_t st = audio_player_get_state();
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        if (st == AUDIO_PLAYER_STATE_PLAYING)
        {
            audio_player_pause(); // 正在播放 -> 暂停
        }
        else if (st == AUDIO_PLAYER_STATE_PAUSE)
        {
            audio_player_resume(); // 已暂停 -> 恢复
        }
        else if (st == AUDIO_PLAYER_STATE_IDLE)
        {
            // 如果当前没有播放，可以选择开始播放（例如播放第0首）
            play_index(0);
        }
        break;
    }
    default:
        break;
    }
}

static void screen_img_2_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        break;
    }
    default:
        break;
    }
}

static void screen_img_3_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        break;
    }
    default:
        break;
    }
}

static void screen_slider_1_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *slider = lv_event_get_target(e);

    switch (code) {
    case LV_EVENT_VALUE_CHANGED:
    {
        // 获取滑动条当前值 (0-100)
        int32_t slider_value = lv_slider_get_value(slider);
        //设置扬声器音量
        bsp_codec_volume_set(slider_value);

        break;
    }
    default:
        break;
    }
}

void events_init_screen (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_img_1, screen_img_1_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_img_2, screen_img_2_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_img_3, screen_img_3_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_slider_1, screen_slider_1_event_handler, LV_EVENT_ALL, ui);
}


void events_init(lv_ui *ui)
{

}
