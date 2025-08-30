#include <stdio.h>
#include "lcd.h"
#include "mylvgl.h"
#include "mp3_player.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"

void app_main(void)
{
    // 第一步：初始化I2C总线（用于控制ES8311编解码器和PCA9557 IO扩展器）
    bsp_i2c_init();

    bsp_spiffs_mount(); // SPIFFS文件系统初始化

    // 第二步：初始化MP3播放器（包括I2S、编解码器和播放器组件）
    mp3_player_init();

    bsp_codec_init(); // 音频初始化

    mp3_player_init();

    play_index(0);

    // 第四步：初始化LVGL图形界面库（用于显示界面）
    lvgl_init();

    // 第五步：创建LVGL显示任务，运行在CPU核心1上
    xTaskCreatePinnedToCore(lvgl_task,   // 任务函数
                            "lvgl_task", // 任务名称
                            4096 * 2,    // 任务栈大小（8KB）
                            NULL,        // 任务参数
                            5,           // 任务优先级
                            NULL,        // 任务句柄
                            1);          // 运行在CPU核心1上
}
