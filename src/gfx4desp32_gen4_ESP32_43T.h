// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 4D Systems Pty Ltd

#ifndef __GFX4D_43T__
#define __GFX4D_43T__

#define DISPLAY_TOUCH_TYPE          DISP_TOUCH_RTP
#define GEN4_43T_PIXEL_CLOCK_HZ     (16 * 1000 * 1000)
#define GEN4_43T_SWAP_TOUCHY        0

#include "gfx4desp32_rgb_common.h"
#include "gfx4desp32_rgb_panel_rt.h"

#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_lcd_types.h"
#include "esp_err.h"
#include "esp_log.h"


class gfx4desp32_gen4_ESP32_43T : public gfx4desp32_rgb_panel_rt {
private:
    const char* TAG = "gfx4desp32_gen4_ESP32_43T";

    int bk_pin = GEN4_RGB_PIN_NUM_BK_LIGHT;
    int bk_on_lvl = GEN4_RGB_BK_LIGHT_ON_LEVEL;
    int bk_off_lvl = GEN4_RGB_BK_LIGHT_OFF_LEVEL;

    int sd_gpio_SCK = GEN4_RGB_SD_SCK;
    int sd_gpio_MISO = GEN4_RGB_SD_MISO;
    int sd_gpio_MOSI = GEN4_RGB_SD_MOSI;
    int sd_gpio_CS = GEN4_RGB_SD_CS;

    // need to set default values
    int touchCalx1 = 186;
    int touchCalx2 = 3912;
    int touchCaly1 = 245;
    int touchCaly2 = 3650;

    esp_lcd_rgb_panel_config_t panel_config = {
            .clk_src = LCD_CLK_SRC_PLL160M,//  LCD_CLK_SRC_DEFAULT,
            .timings = {
                .pclk_hz = GEN4_43T_PIXEL_CLOCK_HZ,
                .h_res = GEN4_RGB_H_RES,
                .v_res = GEN4_RGB_V_RES,
                // The following parameters should refer to LCD spec
                .hsync_pulse_width = 4,
                .hsync_back_porch = 8,
                .hsync_front_porch = 8,
                .vsync_pulse_width = 4,
                .vsync_back_porch = 8,
                .vsync_front_porch = 8,
                .flags = {
            //.hsync_idle_low = true,  //!< The hsync signal is low in IDLE state 
            .vsync_idle_low = true,  //!< The vsync signal is low in IDLE state 
            //.de_idle_high = true,    //!< The de signal is high in IDLE state 
            .pclk_active_neg = true, //!< Whether the display data is clocked out on the falling edge of PCLK 
            //.pclk_idle_high = true  //!< The PCLK stays at high level in IDLE phase       
        },
    },
    .data_width = 16,  // RGB565 in parallel mode, thus 16bit in width
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 0, 0)
        .in_color_format = LCD_COLOR_FMT_RGB565,
#else
        .bits_per_pixel = 16,
#endif
    .num_fbs = 0,
    .bounce_buffer_size_px = 10 * GEN4_RGB_H_RES,
#if ESP_IDF_VERSION < ESP_IDF_VERSION_VAL(6, 0, 0)
        .sram_trans_align = 8,
        .psram_trans_align = 64,
#endif
    .hsync_gpio_num = (gpio_num_t)GEN4_RGB_PIN_NUM_HSYNC,
    .vsync_gpio_num = (gpio_num_t)GEN4_RGB_PIN_NUM_VSYNC,
    .de_gpio_num = (gpio_num_t)GEN4_RGB_PIN_NUM_DE,
    .pclk_gpio_num = (gpio_num_t)GEN4_RGB_PIN_NUM_PCLK,
    .disp_gpio_num = (gpio_num_t)GEN4_RGB_PIN_NUM_DISP_EN,
    .data_gpio_nums = {
        (gpio_num_t)GEN4_RGB_PIN_NUM_DATA0,
        (gpio_num_t)GEN4_RGB_PIN_NUM_DATA1,
        (gpio_num_t)GEN4_RGB_PIN_NUM_DATA2,
        (gpio_num_t)GEN4_RGB_PIN_NUM_DATA3,
        (gpio_num_t)GEN4_RGB_PIN_NUM_DATA4,
        (gpio_num_t)GEN4_RGB_PIN_NUM_DATA5,
        (gpio_num_t)GEN4_RGB_PIN_NUM_DATA6,
        (gpio_num_t)GEN4_RGB_PIN_NUM_DATA7,
        (gpio_num_t)GEN4_RGB_PIN_NUM_DATA8,
        (gpio_num_t)GEN4_RGB_PIN_NUM_DATA9,
        (gpio_num_t)GEN4_RGB_PIN_NUM_DATA10,
        (gpio_num_t)GEN4_RGB_PIN_NUM_DATA11,
        (gpio_num_t)GEN4_RGB_PIN_NUM_DATA12,
        (gpio_num_t)GEN4_RGB_PIN_NUM_DATA13,
        (gpio_num_t)GEN4_RGB_PIN_NUM_DATA14,
        (gpio_num_t)GEN4_RGB_PIN_NUM_DATA15,
    },
    .flags = {
            //.disp_active_low = true,
            //.stream_mode = false,
            .refresh_on_demand = false,
            .fb_in_psram = true,  // allocate frame buffer in PSRAM
            .double_fb = false,
            //.no_fb = false,
            //.bb_invalidate_cache = true,
        }
    };
public:
    gfx4desp32_gen4_ESP32_43T();
    ~gfx4desp32_gen4_ESP32_43T();
};

#endif  // __GFX4D_43T__