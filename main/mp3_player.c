#include "mp3_player.h"
#include "esp_spiffs.h"

// 日志标签
static const char *TAG = "MP3_PLAYER";

// 全局变量
static audio_player_config_t player_config = {0};       // 播放器配置
static file_iterator_instance_t *file_iterator = NULL;  // 文件迭代器，用于管理音乐文件列表
static esp_codec_dev_handle_t play_dev_handle;          // 播放设备句柄
static i2s_chan_handle_t i2s_tx_chan = NULL;            // I2S发送通道
static const audio_codec_data_if_t *i2s_data_if = NULL; /* Codec data interface */

// I2S总线初始化（基于示例简化）
// 初始化I2S接口，用于音频数据传输
esp_err_t bsp_audio_init(void)
{
    esp_err_t ret = ESP_FAIL;
    if (i2s_tx_chan)
    {
        return ESP_OK; // 已初始化，避免重复初始化
    }

    // 设置I2S通道配置
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(BSP_I2S_NUM, I2S_ROLE_MASTER);
    chan_cfg.auto_clear = true; // 自动清除DMA缓冲区中的旧数据
    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, &i2s_tx_chan, NULL));

    // 设置I2S标准配置，包括时钟和引脚配置
    const i2s_std_config_t std_cfg_default = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(16000),                                                    // 使用宏定义的采样率
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(CODEC_DEFAULT_BIT_WIDTH, CODEC_DEFAULT_CHANNEL), // 使用宏定义的位宽和通道
        .gpio_cfg = {
            .mclk = GPIO_I2S_MCLK, // 主时钟引脚
            .bclk = GPIO_I2S_SCLK, // 位时钟引脚
            .ws = GPIO_I2S_LRCK,   // 字选择引脚
            .dout = GPIO_I2S_DOUT, // 数据输出引脚
            .din = GPIO_I2S_SDIN,  // 数据输入引脚（用于录音）
        },
    };

    if (i2s_tx_chan)
    {
        ESP_ERROR_CHECK(i2s_channel_init_std_mode(i2s_tx_chan, &std_cfg_default)); // 初始化标准模式
        ESP_ERROR_CHECK(i2s_channel_enable(i2s_tx_chan));                          // 启用I2S通道
    }

    // 创建I2S数据接口，用于编解码器通信
    audio_codec_i2s_cfg_t i2s_cfg = {
        .port = BSP_I2S_NUM,
        .tx_handle = i2s_tx_chan,
    };
    i2s_data_if = audio_codec_new_i2s_data(&i2s_cfg);
    if (i2s_data_if == NULL)
    {
        goto err; // 创建失败，跳转到错误处理
    }

    return ESP_OK;

err:
    if (i2s_tx_chan)
    {
        i2s_del_channel(i2s_tx_chan);
        i2s_tx_chan = NULL;
    }
    return ret;
}

// 初始化音频输出芯片（基于示例简化）
// 配置ES8311编解码器，用于音频输出
esp_codec_dev_handle_t bsp_audio_codec_speaker_init(void)
{
    if (i2s_data_if == NULL)
    {
        /* Configure I2S peripheral and Power Amplifier */
        ESP_ERROR_CHECK(bsp_audio_init());
    }
    assert(i2s_data_if);

    const audio_codec_gpio_if_t *gpio_if = audio_codec_new_gpio();

    audio_codec_i2c_cfg_t i2c_cfg = {
        .port = BSP_I2C_NUM,
        .addr = ES8311_CODEC_DEFAULT_ADDR,
    };
    const audio_codec_ctrl_if_t *i2c_ctrl_if = audio_codec_new_i2c_ctrl(&i2c_cfg);
    assert(i2c_ctrl_if);

    esp_codec_dev_hw_gain_t gain = {
        .pa_voltage = 5.0,
        .codec_dac_voltage = 3.3,
    };

    es8311_codec_cfg_t es8311_cfg = {
        .ctrl_if = i2c_ctrl_if,
        .gpio_if = gpio_if,
        .codec_mode = ESP_CODEC_DEV_WORK_MODE_DAC,
        .pa_pin = GPIO_PWR_CTRL,
        .pa_reverted = false,
        .master_mode = false,
        .use_mclk = true,
        .digital_mic = false,
        .invert_mclk = false,
        .invert_sclk = false,
        .hw_gain = gain,
    };
    const audio_codec_if_t *es8311_dev = es8311_codec_new(&es8311_cfg);
    assert(es8311_dev);

    esp_codec_dev_cfg_t codec_dev_cfg = {
        .dev_type = ESP_CODEC_DEV_TYPE_OUT,
        .codec_if = es8311_dev,
        .data_if = i2s_data_if,
    };
    return esp_codec_dev_new(&codec_dev_cfg);
}

// 设置采样率
// 配置编解码器的采样率、位宽和通道模式
esp_err_t bsp_codec_set_fs(uint32_t rate, uint32_t bits_cfg, i2s_slot_mode_t ch)
{
    esp_err_t ret = ESP_OK;

    // 定义采样信息结构体
    esp_codec_dev_sample_info_t fs = {
        .sample_rate = rate,         // 采样率
        .channel = ch,               // 通道模式
        .bits_per_sample = bits_cfg, // 位宽
    };

    if (play_dev_handle)
    {
        ret = esp_codec_dev_close(play_dev_handle);      // 关闭当前配置
        ret |= esp_codec_dev_open(play_dev_handle, &fs); // 使用新配置打开
    }
    return ret;
}

// 音频芯片初始化
// 初始化播放设备并设置默认采样率
esp_err_t bsp_codec_init(void)
{
    play_dev_handle = bsp_audio_codec_speaker_init(); // 初始化扬声器编解码器
    if (play_dev_handle == NULL)
    {
        ESP_LOGE(TAG, "bsp_audio_codec_speaker_init returned NULL - codec not initialized");
        return ESP_FAIL;
    }

    // 设置默认采样率
    esp_err_t ret = bsp_codec_set_fs(CODEC_DEFAULT_SAMPLE_RATE, CODEC_DEFAULT_BIT_WIDTH, CODEC_DEFAULT_CHANNEL);
    if (ret != ESP_OK)
    {
        ESP_LOGW(TAG, "bsp_codec_set_fs returned %s", esp_err_to_name(ret));
    }

    /*
     * 临时调试：解除静音并把音量设置高一些，方便判断当前听不到声音是软件静音/音量问题   需要在开始播放前解除禁音
     */
    esp_err_t mute_ret = bsp_codec_mute_set(false);
    if (mute_ret != ESP_OK)
    {
        ESP_LOGW(TAG, "bsp_codec_mute_set returned %s", esp_err_to_name(mute_ret));
    }
    esp_err_t vol_ret = bsp_codec_volume_set(95);
    if (vol_ret != ESP_OK)
    {
        ESP_LOGW(TAG, "bsp_codec_volume_set returned %s", esp_err_to_name(vol_ret));
    }
    else
    {
        ESP_LOGI(TAG, "已解除静音并将音量设为95（用于排查）");
    }

    return ESP_OK;
}

// 播放音乐
// 将解码后的音频数据写入编解码器，通过I2S发送到扬声器
esp_err_t bsp_i2s_write(void *audio_buffer, size_t len, size_t *bytes_written, uint32_t timeout_ms)
{
    esp_err_t ret = ESP_OK;
    ret = esp_codec_dev_write(play_dev_handle, audio_buffer, len); // 写入音频数据
    *bytes_written = len;                                          // 返回写入的字节数
    return ret;
}

// 设置静音
// 控制编解码器静音功能
esp_err_t bsp_codec_mute_set(bool enable)
{
    esp_err_t ret = ESP_OK;
    ret = esp_codec_dev_set_out_mute(play_dev_handle, enable); // 设置静音状态
    return ret;
}

// 设置音量
// 控制编解码器输出音量
esp_err_t bsp_codec_volume_set(int volume)
{
    esp_err_t ret = ESP_OK;
    float v = volume;
    ret = esp_codec_dev_set_out_vol(play_dev_handle, (int)v); // 设置音量
    return ret;
}

// 静音设置回调函数
// audio_player组件调用此函数来设置静音状态
static esp_err_t _audio_player_mute_fn(AUDIO_PLAYER_MUTE_SETTING setting)
{
    esp_err_t ret = ESP_OK;
    // 根据设置决定是否静音
    ret = bsp_codec_mute_set(setting == AUDIO_PLAYER_MUTE ? true : false);
    return ret;
}

// 音频写入回调函数
// audio_player组件调用此函数来输出解码后的音频数据
static esp_err_t _audio_player_write_fn(void *audio_buffer, size_t len, size_t *bytes_written, uint32_t timeout_ms)
{
    esp_err_t ret = ESP_OK;
    // 将音频数据写入编解码器
    ret = bsp_i2s_write(audio_buffer, len, bytes_written, timeout_ms);
    return ret;
}

// 时钟设置回调函数
// audio_player组件调用此函数来改变采样率（这里简化固定采样率）
static esp_err_t _audio_player_std_clock(uint32_t rate, uint32_t bits_cfg, i2s_slot_mode_t ch)
{
    // 简化版本：不改变采样率，使用默认配置
    return ESP_OK;
}

// 播放器事件回调函数
// 当播放器状态改变时被调用，用于控制功放和处理播放逻辑
static void _audio_player_callback(audio_player_cb_ctx_t *ctx)
{
    ESP_LOGI(TAG, "播放器事件: %d", ctx->audio_event);
    switch (ctx->audio_event)
    {
    case AUDIO_PLAYER_CALLBACK_EVENT_IDLE: // 一首歌播放结束
        ESP_LOGI(TAG, "播放结束，准备下一首");
        pa_en(0);                          // 关闭功放，节省电量
        file_iterator_next(file_iterator); // 切换到下一首歌
        int index = file_iterator_get_index(file_iterator);
        play_index(index); // 播放下一首
        break;
    case AUDIO_PLAYER_CALLBACK_EVENT_PLAYING: // 开始播放
        ESP_LOGI(TAG, "开始播放");
        pa_en(1); // 打开功放，使扬声器发声
        break;
    case AUDIO_PLAYER_CALLBACK_EVENT_PAUSE: // 暂停播放
        ESP_LOGI(TAG, "暂停播放");
        pa_en(0); // 关闭功放，停止发声
        break;
    default:
        break;
    }
}

// mp3播放器初始化
void mp3_player_init(void)
{
    // 获取文件信息
    file_iterator = file_iterator_new(SPIFFS_BASE);
    assert(file_iterator != NULL);

    // 初始化音频播放
    player_config.mute_fn = _audio_player_mute_fn;
    player_config.write_fn = _audio_player_write_fn;
    player_config.clk_set_fn = _audio_player_std_clock;
    player_config.priority = 6;
    player_config.coreID = 1;

    ESP_ERROR_CHECK(audio_player_new(player_config));
    ESP_ERROR_CHECK(audio_player_callback_register(_audio_player_callback, NULL));
}

// 播放指定索引的音乐文件
// index: 文件在列表中的索引（从0开始）
void play_index(int index)
{
    ESP_LOGI(TAG, "播放索引 %d 的音乐", index);
    if (file_iterator == NULL)
    {
        ESP_LOGE(TAG, "file_iterator is NULL, cannot play");
        return;
    }

    if ((size_t)index >= file_iterator->count)
    {
        ESP_LOGE(TAG, "index %d out of range (count=%d)", index, file_iterator ? (int)file_iterator->count : 0);
        return;
    }
    pa_en(1); // 打开功放，使扬声器发声

    char filename[128]; // 文件名缓冲区
    // 从文件迭代器获取完整路径
    int retval = file_iterator_get_full_path_from_index(file_iterator, index, filename, sizeof(filename));
    if (retval == 0)
    {
        ESP_LOGE(TAG, "无法获取文件名");
        return;
    }

    // 打开文件进行读取
    FILE *fp = fopen(filename, "rb");
    if (fp)
    {
        ESP_LOGI(TAG, "正在播放: %s", filename);
        // 调用播放器播放文件（播放器会在后台处理解码和播放）
        audio_player_play(fp);
    }
    else
    {
        ESP_LOGE(TAG, "无法打开文件: %s", filename);
    }
}

esp_err_t bsp_spiffs_mount(void)
{
    esp_vfs_spiffs_conf_t conf = {
        .base_path = SPIFFS_BASE,
        .partition_label = "storage",
        .max_files = 5,
        .format_if_mount_failed = false,
    };

    esp_err_t ret_val = esp_vfs_spiffs_register(&conf);

    ESP_ERROR_CHECK(ret_val);

    size_t total = 0, used = 0;
    ret_val = esp_spiffs_info(conf.partition_label, &total, &used);
    if (ret_val != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to get SPIFFS partition information (%s)", esp_err_to_name(ret_val));
    }
    else
    {
        ESP_LOGI(TAG, "Partition size: total: %d, used: %d", total, used);
    }

    return ret_val;
}
