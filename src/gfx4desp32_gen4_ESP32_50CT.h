// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 4D Systems Pty Ltd

#ifndef __GFX4D_GEN4_50CT__
#define __GFX4D_GEN4_50CT__

#define DISPLAY_TOUCH_TYPE          DISP_TOUCH_CTP
#define GEN4_50CT_PIXEL_CLOCK_HZ    (16 * 1000 * 1000)
#define GEN4_50CT_SWAP_TOUCHY       1

#include "gfx4desp32_rgb_common.h"
#include "gfx4desp32_rgb_panel_t.h"

#include "esp_timer.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "driver/gpio.h"
#include "esp_lcd_types.h"
#include "esp_err.h"
#include "esp_log.h"

const uint8_t GT967_CONFIG[228] = {
  0x41,0x20,0x03,0xE0,0x01,0x05,0x35,0x0C,0x01,0x08,0x28,0x05,0x50,0x32,0x03,0xD5,
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x17,0x1E,0x23,0x14,0x86,0x25,0x9A,0x49,0x4B,
  0xB8,0x08,0x0C,0x08,0x63,0x5C,0x32,0x2F,0x00,0x10,0x00,0x00,0xE0,0x83,0x29,0x14,
  0x3C,0x28,0x05,0x3C,0x64,0x94,0x55,0x02,0x07,0x00,0x00,0x04,0x94,0x3F,0x00,0x87,
  0x46,0x00,0x7D,0x4D,0x00,0x73,0x55,0x00,0x69,0x5F,0x00,0x69,0x00,0x00,0x00,0x00,
  0x78,0x50,0x35,0xCF,0xFF,0x27,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0x16,0x13,0x12,0x11,0x10,0x0F,0x0E,0x0D,0x0C,0x09,0x08,0x07,0x06,0x05,0x04,0x03,
  0x02,0x01,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x28,0x27,
  0x26,0x25,0x24,0x0D,0x0C,0x0B,0x0A,0x09,0x08,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
  0xFF,0xFF,0xF0,0xF0,0xF0,0x00,0x00,0x00,0x00,0x00,0x7F,0x00,0x00,0xFF,0xFF,0xFF,
  0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0xBB,0x01
};

class gfx4desp32_gen4_ESP32_50CT : public gfx4desp32_rgb_panel_t {
private:
    const char* TAG = "gfx4desp32_gen4_ESP32_50CT";

    int bk_pin = GEN4_RGB_PIN_NUM_BK_LIGHT;
    int bk_on_lvl = GEN4_RGB_BK_LIGHT_ON_LEVEL;
    int bk_off_lvl = GEN4_RGB_BK_LIGHT_OFF_LEVEL;

    int sd_gpio_SCK = GEN4_RGB_SD_SCK;
    int sd_gpio_MISO = GEN4_RGB_SD_MISO;
    int sd_gpio_MOSI = GEN4_RGB_SD_MOSI;
    int sd_gpio_CS = GEN4_RGB_SD_CS;

    esp_lcd_rgb_panel_config_t panel_config = {
        .clk_src = LCD_CLK_SRC_PLL160M,//  LCD_CLK_SRC_DEFAULT,
        .timings = {
            .pclk_hz = GEN4_50CT_PIXEL_CLOCK_HZ,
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
    gfx4desp32_gen4_ESP32_50CT();
    ~gfx4desp32_gen4_ESP32_50CT();
};

#endif  // __GFX4D_GEN4_50CT__