/* #############################################################################
    @brief:
    这个项目是一个Hi3861开发的音乐播放器演示程序，主要功能包括：
    蜂鸣器音乐播放：通过PWM控制蜂鸣器，播放多首预设的儿歌（如《小星星》《两只老虎》《粉刷匠》等）。
    LED灯光联动：播放音乐时，不同音符会点亮不同颜色的LED灯，实现音乐与灯光的联动效果。
    OLED显示：在OLED屏幕上实时显示当前歌曲名称、播放状态、下一首歌曲提示以及播放进度条。
    按键控制：通过ADC检测两个按键，实现播放/暂停切换和切换下一首歌的功能，并带有防抖处理。
    多线程设计：采用多线程分别处理OLED显示与蜂鸣器音乐播放，保证界面和音乐同步流畅。

    @file: Player-BD.c
    @version: 1.0   
    @date: 2025-6-12
    @author: BuiDerCode
    #############################################################################    */

#include <stdio.h>         // 标准输入输出头文件
#include <unistd.h>        // Unix标准函数头文件
#include <time.h>          // 时间处理函数
#include <string.h>        // 字符串处理函数
#include "ohos_init.h"     // Ohos初始化头文件
#include "cmsis_os2.h"     // CMSIS-RTOS2 API
#include "iot_gpio.h"      // IoT GPIO API
#include "hi_io.h"         // HiSilicon IO API
#include "hi_adc.h"        // HiSilicon ADC API
#include "oled_ssd1306.h"  // OLED驱动
#include "iot_pwm.h"       // IoT PWM API
#include "hi_pwm.h"        // HiSilicon PWM API
#include "hi_watchdog.h"   // HiSilicon Watchdog API

// 音符频率分频值表，对应C6~B6等音高
static const uint16_t g_tuneFreqs[] = {
    0,     // 0号不用
    38223, // 1046.5Hz  C6(do)
    34052, // 1174.7Hz  D6(re)
    30338, // 1318.5Hz  E6(mi)
    28635, // 1396.9Hz  F6(fa)
    25511, // 1568Hz    G6(so)
    22728, // 1760Hz    A6(la)
    20249, // 1975.5Hz  B6(si)
    51020  // 784Hz     G5(so)低八度
};

// 曲谱音符数组：《粉刷匠》Painter
static const uint8_t g_scoreNotes1[] = {
   5, 3, 5, 3, 5, 3, 1, 2, 4, 3, 2, 5,
  5, 3, 5, 3, 5, 3, 1, 2, 4, 3, 2, 1,
    
   2, 2, 4, 4, 3, 1, 5, 2, 4, 3, 2, 5,
   5, 3, 5, 3, 5, 3, 1, 2, 4, 3, 2, 1
};

// 曲谱时值数组：《粉刷匠》Painter
static const uint8_t g_scoreDurations1[] = {
   2, 2, 2, 2, 2, 2, 4, 2, 2, 2, 2, 4,
   2, 2, 2, 2, 2, 2, 4, 2, 2, 2, 2, 4,
   
   2, 2, 2, 2, 2, 2, 4, 2, 2, 2, 2, 4,
   2, 2, 2, 2, 2, 2, 4, 2, 2, 2, 2, 4
};


// 修正后的曲谱音符数组：《小星星》Little Star
static const uint8_t g_scoreNotes2[] = {
    // 第一段：一闪一闪亮晶晶
    1, 1, 5, 5, 6, 6, 5,   // do do sol sol la la sol
    // 第二段：满天都是小星星
    4, 4, 3, 3, 2, 2, 1,    // fa fa mi mi re re do
    // 第三段：挂在天空放光明
    5, 5, 4, 4, 3, 3, 2,    // sol sol fa fa mi mi re
    // 第四段：好像许多小眼睛
    5, 5, 4, 4, 3, 3, 2,     // sol sol fa fa mi mi re
    // 第五段：一闪一闪亮晶晶
    1, 1, 5, 5, 6, 6, 5,    // do do sol sol la la sol
    // 第六段：满天都是小星星
    4, 4, 3, 3, 2, 2, 1     // fa fa mi mi re re do
};

// 修正后的曲谱时值数组：《小星星》Little Star
static const uint8_t g_scoreDurations2[] = {
    4, 4, 4, 4, 4, 4, 8,    
    4, 4, 4, 4, 4, 4, 8,
    4, 4, 4, 4, 4, 4, 8,
    4, 4, 4, 4, 4, 4, 8,
    4, 4, 4, 4, 4, 4, 8,
    4, 4, 4, 4, 4, 4, 8
};

//曲谱音符数组:《GGBONG》
static const uint8_t g_scoreNotes3[] = {
    3, 3, 3, 1,  3, 4, 3, 3, 3, 4, 3,  2, 2, 6, 2, 2,  2, 0,
    5, 5, 5, 2,  5, 6, 5, 5, 5, 6, 5,
    4, 4, 4, 5, 4, 3,  3, 0,
    3, 3, 3, 1,
    3, 4, 3, 3, 3, 4, 3,  2, 2, 2, 6, 2, 2,  2, 0
};

//曲谱时值数组：《GGBONG》
static const uint8_t g_scoreDurations3[] = {
    4, 4, 4, 4,  2, 4, 2, 2, 2, 2, 2,  2, 6, 4, 2, 2, 2, 4,
    4, 4, 4, 4,  2, 2, 2, 4, 2, 1, 1,
    2, 4, 2, 2, 4, 2,  2, 4,
    4, 4, 4, 4,
    2, 4, 2, 2, 2, 2, 2,  2, 4, 2, 4, 2, 2,  2, 4
};

// 曲谱音符数组：《找朋友》 Find Friends
static const uint8_t g_scoreNotes4[] = {
    1, 1, 1,  3, 5, 5, 
    5, 6, 5, 3, 2, 3, 2, 0,
    3, 1, 1,  5, 3, 2,
    1, 2, 3, 5, 2, 3, 1, 0
};

// 曲谱时值数组：《找朋友》Find Friends
static const uint8_t g_scoreDurations4[] = {
    2, 2, 4,  2, 2, 4,
    2, 2, 2, 2, 2, 2, 2, 1,
    2, 2, 4,  2, 2, 4,
    2, 2, 2, 2, 2, 2, 2, 4
};

// 《两只老虎》曲谱音符数组，数字对应g_tuneFreqs下标
static const uint8_t g_scoreNotes5[] = {
    1, 2, 3, 1,        1, 2, 3, 1,        3, 4, 5,  3, 4, 5,
    5, 6, 5, 4, 3, 1,  5, 6, 5, 4, 3, 1,  1, 8, 1,  1, 8, 1,
};
// 《两只老虎》每个音符的时值（节拍长度，单位为1/8拍）
static const uint8_t g_scoreDurations5[] = {
    4, 4, 4, 4,        4, 4, 4, 4,        4, 4, 8,  4, 4, 8,
    3, 1, 3, 1, 4, 4,  3, 1, 3, 1, 4, 4,  4, 4, 8,  4, 4, 8,
};

// 《蜜雪冰城主题曲》曲谱音符数组
static const uint8_t g_scoreNotes6[] = {
    3, 5, 5, 6, 5, 3, 1, 1, 2, 3, 3, 2, 1, 2,
    3, 5, 5, 6, 5, 3, 1, 1, 2, 3, 3, 2, 2, 1,
    4, 4, 4, 6, 5, 5, 3, 2,
    3, 5, 5, 6, 5, 3, 1, 1, 2, 3, 3, 2, 2, 1
};
// 《蜜雪冰城主题曲》每个音符的时值
static const uint8_t g_scoreDurations6[] = {
    2, 2, 3, 1, 2, 2, 2, 1, 1, 2, 2, 2, 2, 8,
    2, 2, 3, 1, 2, 2, 2, 1, 1, 2, 2, 2, 2, 8,
    4, 4, 2, 6, 4, 3, 1, 8,
    2, 2, 3, 1, 2, 2, 2, 1, 1, 2, 2, 2, 2, 8
};

// 歌曲名称列表
static const char *musicList[] = {
    "Painter", // 《粉刷匠》
    "Little star", // 《小星星》
    "GGbong", // 《GGBONG》
    "Findfriends", // 《找朋友》
    "Two tigers", // 《两只老虎》
    "Mixue song", // 《蜜雪冰城主题曲》
};
#define MUSIC_COUNT (sizeof(musicList)/sizeof(musicList[0])) // 歌曲数量

// 播放器状态枚举
typedef enum {
    PLAYER_PAUSE = 0, // 暂停
    PLAYER_PLAY       // 播放
} PlayerState;

// 定义GPIO引脚
#define RED_GPIO 10     // 红色LED
#define GREEN_GPIO 11   // 绿色LED
#define YELLOW_GPIO 12  // 黄色LED

// 定义按键GPIO引脚数组
static const int currentLED[3] = {RED_GPIO, GREEN_GPIO, YELLOW_GPIO}; // LED引脚数组

// 全局播放器状态变量
static PlayerState playerState = PLAYER_PAUSE; // 当前播放状态
static int currentSong = 0;                    // 当前歌曲编号
static int lastSong = -1;                      // 上一次显示的歌曲编号
static PlayerState lastPlayerState = -1;       // 上一次显示的播放状态

// 按键防抖变量
static int lastS1 = 0; // S1按键上一次状态
static int lastS2 = 0; // S2按键上一次状态

// 当前音符索引
static volatile int currentNoteIndex = -1; 

// 标题切换变量
static int titleToggle = 0;           // 标题切换标志
static uint64_t lastTitleToggle = 0;  // 上次标题切换时间


// OLED显示刷新函数，显示当前歌曲、状态及按键提示
static void OledPlayerShow(void)
{
    //OledFillScreen(0x00); // 清屏
    uint64_t currentTime = osKernelGetTickCount(); // 获取当前时间

    // 每300ms切换一次标题
    if (currentTime - lastTitleToggle >= 300) {
        titleToggle = !titleToggle;
        lastTitleToggle = currentTime;
    }
    // 根据切换标志显示不同的标题
    if (titleToggle) {
        OledShowString(16, 0, " @BuiDerCode ", FONT8x16);
    } else {
        OledShowString(16, 0, "Music Player", FONT8x16); // 这里可以改成你想要显示的其他内容
    }
    // 显示当前歌曲信息
    OledShowString(0, 2, musicList[currentSong], FONT8x16); // 歌曲名
    if (playerState == PLAYER_PLAY) {
        OledShowString(0, 4, "Status: Play ", FONT8x16);
    } else {
        OledShowString(0, 4, "Status: Pause", FONT8x16);
    }
    OledShowString(0, 7, "Next:", FONT6x8);
    int nextSong = (currentSong + 1) % MUSIC_COUNT;
    OledShowString(36, 7, musicList[nextSong], FONT6x8);

    // 显示进度条
    int totalNotes = 0;
    if (currentSong == 0) totalNotes = sizeof(g_scoreNotes1)/sizeof(g_scoreNotes1[0]);
    else if (currentSong == 1) totalNotes = sizeof(g_scoreNotes2)/sizeof(g_scoreNotes2[0]);
    else if (currentSong == 2) totalNotes = sizeof(g_scoreNotes3)/sizeof(g_scoreNotes3[0]);
    else if (currentSong == 3) totalNotes = sizeof(g_scoreNotes4)/sizeof(g_scoreNotes4[0]);
    else if (currentSong == 4) totalNotes = sizeof(g_scoreNotes5)/sizeof(g_scoreNotes5[0]);
    else if (currentSong == 5) totalNotes = sizeof(g_scoreNotes6)/sizeof(g_scoreNotes6[0]);
    // 先清除进度条区域
    for (int i = 0; i < 64; i++) {
        OledDrawPixel(126, i, 0);
        OledDrawPixel(125, i, 0);
        OledDrawPixel(124, i, 0);
    }
    if (totalNotes > 0 && currentNoteIndex >= 0) {
        int barLen = (currentNoteIndex + 1) * 64 / totalNotes; // 进度条最大64像素（屏幕高度）
        if (barLen > 64) barLen = 64; // 防止越界
        for (int i = 0; i < barLen; i++) {
            OledDrawPixel(126, i, 1); // 在最右侧画进度条，从上到下
            OledDrawPixel(125, i, 1); 
            OledDrawPixel(124, i, 1); 
        }
    }
}

// 蜂鸣器音乐播放以及LED控制线程
static void BeeperMusicTask(void *arg)
{
    (void)arg;
    while (1) {
        if (playerState == PLAYER_PLAY) {
            lastSong = currentSong; // 记录当前曲目，便于切歌检测
            // 根据当前歌曲选择曲谱和时值数组
            const uint8_t *g_scoreNotes = NULL;
            const uint8_t *g_scoreDurations = NULL;
            size_t noteCount = 0;
            if (currentSong == 0) {
                g_scoreNotes = g_scoreNotes1;
                g_scoreDurations = g_scoreDurations1;
                noteCount = sizeof(g_scoreNotes1) / sizeof(g_scoreNotes1[0]);
            } else if (currentSong == 1) {
                g_scoreNotes = g_scoreNotes2;
                g_scoreDurations = g_scoreDurations2;
                noteCount = sizeof(g_scoreNotes2) / sizeof(g_scoreNotes2[0]);
            } else if (currentSong == 2) {
                g_scoreNotes = g_scoreNotes3;
                g_scoreDurations = g_scoreDurations3;
                noteCount = sizeof(g_scoreNotes3) / sizeof(g_scoreNotes3[0]);
            } else if (currentSong == 3) {
                g_scoreNotes = g_scoreNotes4;
                g_scoreDurations = g_scoreDurations4;
                noteCount = sizeof(g_scoreNotes4) / sizeof(g_scoreNotes4[0]);
            } else if (currentSong == 4) {

                g_scoreNotes = g_scoreNotes5;
                g_scoreDurations = g_scoreDurations5;
                noteCount = sizeof(g_scoreNotes5) / sizeof(g_scoreNotes5[0]);
            } else if (currentSong == 5) {
                g_scoreNotes = g_scoreNotes6;
                g_scoreDurations = g_scoreDurations6;
                noteCount = sizeof(g_scoreNotes6) / sizeof(g_scoreNotes6[0]);
            } 

            // 逐个音符播放
            for (size_t i = 0; i < noteCount; i++) {
                // 如果切歌或暂停，立即跳出循环
                if (playerState != PLAYER_PLAY || currentSong != lastSong) {
                    osDelay(10);
                    break;
                }
                uint32_t tune = g_scoreNotes[i]; // 当前音符
                if (tune >= sizeof(g_tuneFreqs)/sizeof(g_tuneFreqs[0])) {
                    printf("Error: tune index %d out of range!\n", tune);
                    continue; // 跳过非法音符
                }
                currentNoteIndex = (int)i; // 更新当前音符索引
                uint16_t freqDivisor = g_tuneFreqs[tune]; // PWM分频值
                uint32_t tuneInterval = g_scoreDurations[i] * (125 * 1000); // 音符持续时间（us）
                if (freqDivisor > 0) {
                    hi_pwm_start(HI_PWM_PORT_PWM0, freqDivisor / 2, freqDivisor); // 启动PWM发声
                }

                // 控制LED灯闪烁
                int currentLEDIndex = tune % 3; // 根据音符选择LED
                IoTGpioSetOutputVal(currentLED[currentLEDIndex], IOT_GPIO_VALUE1); // 点亮对应LED
                // 其他LED熄灭
                for (int j = 0; j < 3; j++) {
                    if (j != currentLEDIndex) {
                        IoTGpioSetOutputVal(currentLED[j], IOT_GPIO_VALUE0); // 熄灭其他LED
                    }
                }

                // 延时等待音符时值
                usleep(tuneInterval); // 等待音符时值
                hi_pwm_stop(HI_PWM_PORT_PWM0); // 停止发声
                usleep(20 * 1000); // 音符间隔
                IoTGpioSetOutputVal(GREEN_GPIO, IOT_GPIO_VALUE0); // 熄灭LED
                IoTGpioSetOutputVal(YELLOW_GPIO, IOT_GPIO_VALUE0); // 熄灭LED
                IoTGpioSetOutputVal(RED_GPIO, IOT_GPIO_VALUE0); // 熄灭LED
            }
            currentNoteIndex = -1; // 播放结束或暂停时重置
        } else {
            hi_pwm_stop(HI_PWM_PORT_PWM0); // 暂停时确保蜂鸣器关闭
            osDelay(50); // 线程延时
        }
        hi_watchdog_feed(); // 喂狗，防止系统重启
    }
}

// OLED线程函数 —— 负责显示和按键检测
static void OledTask(void *arg)
{
    (void)arg;

    hi_pwm_set_clock(PWM_CLK_XTAL); // 设置PWM时钟源为外部晶体（40MHz）

    unsigned short data = 0; // ADC采样值

    OledInit(); // 初始化OLED
    OledFillScreen(0x00);
    OledShowString(28, 3, "Player-BD", FONT8x16); // 启动画面
    sleep(2);

    OledFillScreen(0x00); // 清屏

    while (1) {
        // 读取ADC2通道的值（用于检测按键）
        if (hi_adc_read(HI_ADC_CHANNEL_2, &data,
                        HI_ADC_EQU_MODEL_4, HI_ADC_CUR_BAIS_DEFAULT, 0) == HI_ERR_SUCCESS)
        {
            // S1 按下（Play/Pause）
            if (data >= 228 && data < 455) {
                if (!lastS1) { // 上次未按下
                    usleep(20 * 1000); // 防抖延时20ms
                    // 再次读取确认
                    unsigned short confirmData = 0;
                    hi_adc_read(HI_ADC_CHANNEL_2, &confirmData,
                                HI_ADC_EQU_MODEL_4, HI_ADC_CUR_BAIS_DEFAULT, 0);
                    if (confirmData >= 228 && confirmData < 455) {
                        playerState = (playerState == PLAYER_PLAY) ? PLAYER_PAUSE : PLAYER_PLAY;
                        lastS1 = 1;
                    }
                }
            } else {
                lastS1 = 0;
            }
            // S2 按下（切换下一首）
            if (data >= 455 && data < 682) {
                if (!lastS2) { // 上次未按下
                    usleep(20 * 1000); // 防抖延时20ms
                    // 再次读取确认
                    unsigned short confirmData = 0;
                    hi_adc_read(HI_ADC_CHANNEL_2, &confirmData,
                                HI_ADC_EQU_MODEL_4, HI_ADC_CUR_BAIS_DEFAULT, 0);
                    if (confirmData >= 455 && confirmData < 682) {
                        currentSong = (currentSong + 1) % MUSIC_COUNT;
                        playerState = PLAYER_PLAY; // 切歌后自动播放
                        lastS2 = 1;
                    }
                }
            } else {
                lastS2 = 0;
            }
        }

        // 更新OLED显示
        OledPlayerShow();

        usleep(50 * 1000); // 刷新间隔50ms

        hi_watchdog_feed(); // 喂狗，防止系统重启
    }
}

/* ########################################################################    */

// 入口函数
static void Player(void)
{
    // OLED线程参数
    osThreadAttr_t attr;
    attr.name = "OledTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 16384;
    attr.priority = osPriorityNormal;
    // 创建OLED线程 
    if (osThreadNew(OledTask, NULL, &attr) == NULL) {
        printf("[OledDemo] Falied to create OledTask!\n");
    }

    // 蜂鸣器线程参数
    attr.name = "BeeperMusicTask";
    attr.stack_size = 8192;
    attr.priority = osPriorityNormal;
    // 初始化蜂鸣器PWM引脚
    IoTGpioInit(HI_IO_NAME_GPIO_9);
    hi_io_set_func(HI_IO_NAME_GPIO_9, HI_IO_FUNC_GPIO_9_PWM0_OUT);
    IoTGpioSetDir(HI_IO_NAME_GPIO_9, IOT_GPIO_DIR_OUT);
    IoTPwmInit(HI_PWM_PORT_PWM0);
    
    //初始化LED
    IoTGpioInit(RED_GPIO);          // 红色灯
    IoTGpioInit(GREEN_GPIO);        // 绿色灯
    IoTGpioInit(YELLOW_GPIO);       // 黄色灯
    // 设置GPIO10为GPIO功能。
    hi_io_set_func(RED_GPIO, HI_IO_FUNC_GPIO_10_GPIO);
    // 设置GPIO10为输出模式（引脚方向为输出）。
    IoTGpioSetDir(RED_GPIO, IOT_GPIO_DIR_OUT);
    // 设置GPIO11为GPIO功能。
    hi_io_set_func(GREEN_GPIO, HI_IO_FUNC_GPIO_11_GPIO);
    // 设置GPIO11为输出模式（引脚方向为输出）。
    IoTGpioSetDir(GREEN_GPIO, IOT_GPIO_DIR_OUT);
    // 设置GPIO12为GPIO功能。
    hi_io_set_func(YELLOW_GPIO, HI_IO_FUNC_GPIO_12_GPIO);
    // 设置GPIO12为输出模式（引脚方向为输出）。
    IoTGpioSetDir(YELLOW_GPIO, IOT_GPIO_DIR_OUT);

    // 创建蜂鸣器线程
    if (osThreadNew(BeeperMusicTask, NULL, &attr) == NULL) {
        printf("[BeeperMusicExample] Falied to create BeeperMusicTask!\n");
    }
}

// 应用入口注册
APP_FEATURE_INIT(Player);


// Copyright (c) 2025 BuiDerCode. All rights reserved. :D