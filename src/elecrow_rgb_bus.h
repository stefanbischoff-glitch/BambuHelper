#pragma once

#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_rgb.h>
#include <esp_heap_caps.h>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>

class ElecrowRgbBus : public lgfx::Bus_RGB {
  static constexpr int width = 480;
  static constexpr int height = 480;
  static constexpr size_t pixelCount = width * height;

  esp_lcd_panel_handle_t scanout = nullptr;
  uint16_t* render = nullptr;
  void* screens[2] = {};
  uint8_t next = 1;
  volatile uint32_t completedFrames = 0;
  uint32_t lastSubmit = 0;
  bool submitted = false;

  static bool IRAM_ATTR onFrameComplete(esp_lcd_panel_handle_t,
                                const esp_lcd_rgb_panel_event_data_t*, void* context) {
    auto* bus = static_cast<ElecrowRgbBus*>(context);
    bus->completedFrames = bus->completedFrames + 1;
    return false;
  }

public:
  bool init() override {
    if (scanout) return true;
    const auto& pins = config();
    esp_lcd_rgb_panel_config_t cfg = {};
    cfg.clk_src = LCD_CLK_SRC_DEFAULT;
    cfg.timings.pclk_hz = pins.freq_write;
    cfg.timings.h_res = width;
    cfg.timings.v_res = height;
    cfg.timings.hsync_front_porch = pins.hsync_front_porch;
    cfg.timings.hsync_back_porch = pins.hsync_back_porch;
    cfg.timings.hsync_pulse_width = pins.hsync_pulse_width;
    cfg.timings.vsync_front_porch = pins.vsync_front_porch;
    cfg.timings.vsync_back_porch = pins.vsync_back_porch;
    cfg.timings.vsync_pulse_width = pins.vsync_pulse_width;
    cfg.timings.flags.hsync_idle_low = !pins.hsync_polarity;
    cfg.timings.flags.vsync_idle_low = !pins.vsync_polarity;
    cfg.timings.flags.de_idle_high = pins.de_idle_high;
    cfg.timings.flags.pclk_active_neg = pins.pclk_active_neg;
    cfg.timings.flags.pclk_idle_high = pins.pclk_idle_high;
    cfg.data_width = 16;
    cfg.bits_per_pixel = 16;
    cfg.num_fbs = 2;
    // Scan out directly from PSRAM. This avoids refilling SRAM bounce
    // buffers from the DMA EOF and VSYNC interrupts on this board.
    cfg.bounce_buffer_size_px = 0;
    cfg.dma_burst_size = 64;
    cfg.flags.fb_in_psram = true;
    cfg.hsync_gpio_num = pins.pin_hsync;
    cfg.vsync_gpio_num = pins.pin_vsync;
    cfg.de_gpio_num = pins.pin_henable;
    cfg.pclk_gpio_num = pins.pin_pclk;
    cfg.disp_gpio_num = -1;
    for (int i = 0; i < 16; ++i) cfg.data_gpio_nums[i] = pins.pin_data[i];

    render = static_cast<uint16_t*>(heap_caps_calloc(
        pixelCount, sizeof(uint16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    esp_err_t err = render ? esp_lcd_new_rgb_panel(&cfg, &scanout) : ESP_ERR_NO_MEM;
    esp_lcd_rgb_panel_event_callbacks_t callbacks = {};
    callbacks.on_frame_buf_complete = onFrameComplete;
    if (err == ESP_OK) err = esp_lcd_rgb_panel_get_frame_buffer(scanout, 2, &screens[0], &screens[1]);
    if (err == ESP_OK) err = esp_lcd_rgb_panel_register_event_callbacks(scanout, &callbacks, this);
    if (err == ESP_OK) err = esp_lcd_panel_reset(scanout);
    if (err == ESP_OK) err = esp_lcd_panel_init(scanout);
    if (err == ESP_OK) return true;
    Serial.printf("Elecrow RGB init failed: %s\n", esp_err_to_name(err));
    release();
    return false;
  }

  void release() override {
    if (scanout) esp_lcd_panel_del(scanout);
    scanout = nullptr;
    heap_caps_free(render);
    render = nullptr;
    next = 1;
    completedFrames = 0;
    submitted = false;
  }

  uint8_t* getDMABuffer(uint32_t length) override {
    return length == 0 ? reinterpret_cast<uint8_t*>(render) : nullptr;
  }

  bool present() {
    if (!scanout) return false;
    // DMA can have prefetched the previous framebuffer link. Allow two
    // completed frames before recycling the old scanout buffer.
    if (submitted && uint32_t(completedFrames - lastSubmit) < 2) return false;
    auto* out = static_cast<uint16_t*>(screens[next]);
    // LovyanGFX renders its 16-bit framebuffer in bus byte order. ESP-IDF
    // expects native little-endian RGB565; the GPIO map handles R/B order.
    for (size_t i = 0; i < pixelCount; ++i) out[i] = __builtin_bswap16(render[i]);
    if (esp_lcd_panel_draw_bitmap(scanout, 0, 0, width, height, out) != ESP_OK) return false;
    lastSubmit = completedFrames;
    submitted = true;
    next ^= 1;
    return true;
  }
};
