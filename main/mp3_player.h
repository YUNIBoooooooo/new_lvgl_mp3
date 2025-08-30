#ifndef MP3_PLAYER_H
#define MP3_PLAYER_H

#include "esp_err.h"
#include "esp_log.h"
#include "audio_player.h"
#include "file_iterator.h"
#include "esp_codec_dev.h"
#include "esp_codec_dev_defaults.h"
#include "es8311_codec.h"
#include "driver/i2s.h"
#include "i2c_pca9557.h" // 添加PCA9557头文件，用于控制功放pa_en
#include <stdio.h>
#include <stdbool.h>

// 定义音频硬件相关常量（根据硬件连接调整）
#define BSP_I2S_NUM I2S_NUM_1     // I2S端口号
#define GPIO_I2S_MCLK GPIO_NUM_38 // I2S主时钟引脚
#define GPIO_I2S_SCLK GPIO_NUM_14 // I2S位时钟引脚
#define GPIO_I2S_LRCK GPIO_NUM_13 // I2S字选择引脚
#define GPIO_I2S_DOUT GPIO_NUM_45 // I2S数据输出引脚
#define GPIO_I2S_SDIN GPIO_NUM_12 // I2S数据输入引脚
#define GPIO_PWR_CTRL GPIO_NUM_NC // 编解码器功放控制引脚（使用PCA9557控制，不使用GPIO直接控制）

#define CODEC_DEFAULT_SAMPLE_RATE 48000            // 默认采样率48kHz
#define CODEC_DEFAULT_BIT_WIDTH 16                 // 默认位宽16位
#define CODEC_DEFAULT_CHANNEL I2S_SLOT_MODE_STEREO // 默认立体声
#define VOLUME_DEFAULT 50                          // 默认音量
#define SPIFFS_BASE "/spiffs"                      // SPIFFS文件系统挂载点

// MP3播放器初始化函数
// 必须在app_main中首先调用，设置音频硬件和播放器组件
// 初始化 MP3 播放器，返回 ESP_OK 表示成功
void mp3_player_init(void);

// 播放指定索引的音乐文件
// index: 文件在SPIFFS中的索引，从0开始
void play_index(int index);

esp_err_t bsp_codec_init(void);

esp_err_t bsp_spiffs_mount(void);
esp_err_t bsp_codec_mute_set(bool enable);
esp_err_t bsp_codec_volume_set(int volume);

#endif // MP3_PLAYER_H
