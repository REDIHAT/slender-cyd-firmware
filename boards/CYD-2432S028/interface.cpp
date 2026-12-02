#include "core/bus_HAL.h"
#include "core/powerSave.h"
#include "core/utils.h"
#include "hal/bright/bright.h"
#include <Arduino.h>
#include <interface.h>

#define GT911_SLAVE_ADDRESS_L 0x5D

#if defined(HAS_CAPACITIVE_TOUCH)
#include "hal/device.h"
#include "hal/inputs/touch.h"
// GT911 and CST816S/CST820 both go through the HAL now (TOUCH_CTRL_GT911/TOUCH_CTRL_CST8XX). The
// table reproduces the old per-rotation setMaxCoordinates/setSwapXY/setMirrorXY dance (GT911) and
// the old CYD28_TouchscreenC::convertRawXY pre-transform composed with InputHandler's old
// per-rotation remap (CST8xx) -- both driver families land on the exact same table.
static DeviceTouch touchCfg() {
    DeviceTouch cfg;
#if defined(TOUCH_CTRL_GT911)
    cfg.pin_sda = SYS_I2C_SDA;
    cfg.pin_scl = SYS_I2C_SCL;
    cfg.pin_rst = GT911_TOUCH_CONFIG_RST_GPIO_NUM;
    cfg.pin_irq = GT911_TOUCH_CONFIG_INT_GPIO_NUM;
#else
    cfg.pin_sda = CST816S_I2C_CONFIG_SDA_IO_NUM;
    cfg.pin_scl = CST816S_I2C_CONFIG_SCL_IO_NUM;
    cfg.pin_rst = CST816S_TOUCH_CONFIG_RST_GPIO_NUM;
    cfg.pin_irq = CST816S_TOUCH_CONFIG_INT_GPIO_NUM;
#endif
    // rotation:        0      1      2      3
    const bool swapXY[4] = {false, true, false, true};
    const bool mirrorX[4] = {false, false, true, true};
    const bool mirrorY[4] = {false, true, true, false};
    for (int i = 0; i < 4; i++) {
        cfg.SwapXY[i] = swapXY[i];
        cfg.MirrorX[i] = mirrorX[i];
        cfg.MirrorY[i] = mirrorY[i];
    }
    return cfg;
}
#elif defined(TOUCH_CTRL_XPT2046)
#include "CYD28_TouchscreenR.h"
#include "hal/device.h"
#include "hal/inputs/touch.h"
extern CYD28_TouchR touch; // defined by hal/inputs/touch.cpp
#define XPT2046_CS CYD28_TouchR_CS
static DeviceTouch touchCfg() {
    DeviceTouch cfg;
    // rotation:        0      1      2      3
    const bool swapXY[4] = {true, false, true, false};
    const bool mirrorX[4] = {true, false, false, true};
    const bool mirrorY[4] = {false, false, true, true};
    for (int i = 0; i < 4; i++) {
        cfg.SwapXY[i] = swapXY[i];
        cfg.MirrorX[i] = mirrorX[i];
        cfg.MirrorY[i] = mirrorY[i];
    }
    return cfg;
}
#endif

/***************************************************************************************
** Function name: _setup_gpio()
** Location: main.cpp
** Description:   initial setup for the device
***************************************************************************************/
void _setup_gpio() {
    // Board's default/generic SPI bus (used by drivers without their own bus, e.g. RC522-SPI)
    bruceConfigPins.i2c_bus = {(gpio_num_t)27, (gpio_num_t)22}; // sda, scl

#if defined(SYS_I2C_SDA) && defined(SYS_I2C_SCL)
    bruceConfigPins.sys_i2c = {(gpio_num_t)SYS_I2C_SDA, (gpio_num_t)SYS_I2C_SCL}; // sda, scl
#endif

    bruceConfigPins.badusb_bus = {(gpio_num_t)22, (gpio_num_t)27}; // rx, tx (CH9329)
    bruceConfigPins.SDCARD_bus = {
        (gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)5
    }; // sck,miso,mosi,cs
#if defined(ST7796_DRIVER)
    // CYD35_base variant (CYD-3248S035x)
    bruceConfigPins.outer_bus = {(gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)27};
    bruceConfigPins.PN532_bus = {(gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)27};
    bruceConfigPins.irTx = 22;
    bruceConfigPins.irRx = 27;
    bruceConfigPins.rfTx = 27;
    bruceConfigPins.rfRx = 22;
    bruceConfigPins.rotation = 1;
    bruceConfigPins.uart_bus = {(gpio_num_t)3, (gpio_num_t)1}; // rx, tx
    bruceConfigPins.gps_bus = {(gpio_num_t)3, (gpio_num_t)1};  // rx, tx
    bruceConfigPins.CC1101_bus = {
        (gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)35, (gpio_num_t)22, GPIO_NUM_NC
    }; // sck,miso,mosi,cs,gdo0,gdo2
    bruceConfigPins.NRF24_bus = {
        (gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)35, (gpio_num_t)22
    }; // sck,miso,mosi,cs(ss),ce
#if !defined(LITE_VERSION)
    bruceConfigPins.W5500_bus = {
        (gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)35, (gpio_num_t)22, GPIO_NUM_NC
    }; // sck,miso,mosi,cs,int,rst
#endif
#else
    // CYD_base variant (2.8" Slender CYD / ESP32-2432S028 with E07 PA pinout)
    bruceConfigPins.outer_bus = {(gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)17};
    bruceConfigPins.PN532_bus = {(gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)17};
    bruceConfigPins.irTx = 22;
    bruceConfigPins.irRx = 35;
    bruceConfigPins.rfTx = 22;
    bruceConfigPins.rfRx = 35;
    bruceConfigPins.rotation = ROTATION;
    bruceConfigPins.uart_bus = {(gpio_num_t)1, (gpio_num_t)3}; // rx, tx
    bruceConfigPins.gps_bus = {(gpio_num_t)1, (gpio_num_t)3};  // rx, tx
    bruceConfigPins.CC1101_bus = {
        (gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)27, (gpio_num_t)22, (gpio_num_t)35
    }; // sck,miso,mosi,cs,gdo0(tx),gdo2(rx)
    bruceConfigPins.NRF24_bus = {
        (gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)4, (gpio_num_t)16, (gpio_num_t)17
    }; // sck,miso,mosi,cs(csn),ce,irq
    bruceConfigPins.NRF24_presets = {
        {"Slender Std (CSN=4)",
         {(gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)4, (gpio_num_t)16, (gpio_num_t)17},
         nullptr,
         false},
        {"Slender PA (CSN=26)",
         {(gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)26, (gpio_num_t)16, (gpio_num_t)17},
         nullptr,
         false},
    };
    bruceConfigPins.rfModule = CC1101_SPI_MODULE;
    bruceConfigPins.rfidModule = PN532_SPI_MODULE;
#if !defined(LITE_VERSION)
    bruceConfigPins.W5500_bus = {
        (gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)27, (gpio_num_t)22, GPIO_NUM_NC
    }; // sck,miso,mosi,cs,int,rst
#endif

    // Park shared VSPI chip-select lines HIGH and radio PA/CE lines LOW before SD mount.
    pinMode(bruceConfigPins.SDCARD_bus.cs, OUTPUT);
    digitalWrite(bruceConfigPins.SDCARD_bus.cs, HIGH);
    pinMode(bruceConfigPins.CC1101_bus.cs, OUTPUT);
    digitalWrite(bruceConfigPins.CC1101_bus.cs, HIGH);
    pinMode(bruceConfigPins.NRF24_bus.cs, OUTPUT);
    digitalWrite(bruceConfigPins.NRF24_bus.cs, HIGH);
    pinMode(bruceConfigPins.NRF24_bus.io0, OUTPUT);
    digitalWrite(bruceConfigPins.NRF24_bus.io0, LOW);
    pinMode(bruceConfigPins.PN532_bus.cs, OUTPUT);
    digitalWrite(bruceConfigPins.PN532_bus.cs, HIGH);
    pinMode(bruceConfigPins.CC1101_bus.io2, INPUT);
#if defined(CC1101_TX_EN) && (CC1101_TX_EN >= 0)
    if (bruceConfigPins.NRF24_bus.cs != (gpio_num_t)CC1101_TX_EN) {
        pinMode(CC1101_TX_EN, OUTPUT);
        digitalWrite(CC1101_TX_EN, LOW);
    }
#endif
#if defined(CC1101_RX_EN) && (CC1101_RX_EN >= 0)
    pinMode(CC1101_RX_EN, OUTPUT);
    digitalWrite(CC1101_RX_EN, LOW);
#endif
#endif

#ifndef HAS_CAPACITIVE_TOUCH // Capacitive Touchscreen uses I2C to communicate
    pinMode(XPT2046_CS, OUTPUT);
    digitalWrite(XPT2046_CS, HIGH);
#endif

#if defined(HAS_CAPACITIVE_TOUCH)
    setSysI2CBus(&Wire1);
#if defined(TOUCH_CTRL_GT911)
    bruceConfigPins.sys_i2c.sda = (gpio_num_t)SYS_I2C_SDA;
    bruceConfigPins.sys_i2c.scl = (gpio_num_t)SYS_I2C_SCL;
#else
    bruceConfigPins.sys_i2c.sda = (gpio_num_t)CST816S_I2C_CONFIG_SDA_IO_NUM;
    bruceConfigPins.sys_i2c.scl = (gpio_num_t)CST816S_I2C_CONFIG_SCL_IO_NUM;
#endif
#endif

    bruceConfig.colorInverted = 0;
}

/***************************************************************************************
** Function name: _post_setup_gpio()
** Location: main.cpp
** Description:   second stage gpio setup to make a few functions work
***************************************************************************************/
void _post_setup_gpio() {
#if defined(TOUCH_CTRL_GT911)
    if (!hal_touch_init(touchCfg(), GT911_SLAVE_ADDRESS_L)) {
        Serial.println("Failed to find GT911 - check your wiring!");
    }
#endif
#if defined(TOUCH_CTRL_CST8XX)
    if (!hal_touch_init(touchCfg(), 0x15 /* CST816_SLAVE_ADDRESS -- also CST820's address */)) {
        Serial.println("Touch IC not Started");
        log_i("Touch IC not Started");
    } else log_i("Touch IC Started");
#endif
#if defined(TOUCH_CTRL_XPT2046)
    hal_touch_init(touchCfg(), 0, TFT_MOSI == CYD28_TouchR_MOSI); // shared with the display SPI bus or on its own pins
    // calibration: loadTouchCalibration()/calibrateTouch() in main.cpp (NVS "touch_cal")
#endif

    // Brightness control must be initialized after tft in this case @Pirata
    hal_bright_attach(TFT_BL);
    hal_bright_set(TFT_BL, 100);

    // Force sync color inversion to prevent bruceConf.json from overriding
    // the value set in _setup_gpio(). For CYD variants with TFT_INVERSION_ON,
    // the init() sequence sends INVON; we send INVOFF here to ensure normal colors.
#ifdef TFT_INVERSION_ON
    bruceConfig.colorInverted = 0;
    tft.invertDisplay(0);
#else
    bruceConfig.colorInverted = 1;
    tft.invertDisplay(1);
#endif

    bruceConfigPins.gpsBaudrate = 9600;

    // If the user switched NRF24 CSN in slenderPins.conf (e.g. GPIO 4 standard wiring),
    // make sure that CS line is parked HIGH after storage loads.
    if (bruceConfigPins.NRF24_bus.cs >= 0) {
        pinMode(bruceConfigPins.NRF24_bus.cs, OUTPUT);
        digitalWrite(bruceConfigPins.NRF24_bus.cs, HIGH);
    }
}

/*********************************************************************
** Function: setBrightness
** location: settings.cpp
** set brightness value
**********************************************************************/
void _setBrightness(uint8_t brightval) { hal_bright_set(TFT_BL, brightval); }

/*********************************************************************
** Function: InputHandler
** Handles the variables PrevPress, NextPress, SelPress, AnyKeyPress and EscPress
**********************************************************************/
void InputHandler(void) {
#if defined(TOUCH_CTRL_XPT2046)
    static bool wasPressed = false;
    static bool pressPending = false;
    static unsigned long lastDispatchMs = 0;
    static unsigned long releaseMs = 0;
    static BruceTouchPoint firstSample;
    static BruceTouchPoint lastApplied;

    const unsigned long now = millis();
    BruceTouchPoint t;
    const bool down = hal_touch_read(touchCfg(), t);

    if (!down) {
        if (pressPending) {
            // Ultra-short flick (<10ms) that released before the second tick still dispatches once
            pressPending = false;
            lastDispatchMs = now;
            lastApplied = firstSample;
            hal_touch_apply(firstSample);
            releaseMs = now;
            wasPressed = false;
            return;
        }
        if (wasPressed) releaseMs = now;
        wasPressed = false;
        return;
    }

    if (LongPress) {
        wasPressed = true;
        pressPending = false;
        lastDispatchMs = now;
        lastApplied = t;
        hal_touch_apply(t);
        return;
    }

    if (!wasPressed) {
        if (now - releaseMs < 30) return;
        if (!pressPending) {
            pressPending = true;
            firstSample = t;
            return;
        }
        // Dispatch the settled second sample so light initial resistive contact never skews X/Y
        pressPending = false;
        wasPressed = true;
        lastDispatchMs = now;
        lastApplied = t;
        hal_touch_apply(t);
        return;
    }

    if (t.y < tftHeight) {
        // Above footer: only stream updates when actively dragging (e.g. brightness slider),
        // preventing stationary holds on regular menu items from auto-firing SelPress.
        if ((abs(t.x - lastApplied.x) > 10 || abs(t.y - lastApplied.y) > 10) && now - lastDispatchMs >= 60) {
            lastDispatchMs = now;
            lastApplied = t;
            hal_touch_apply(t);
        }
        return;
    }

    // In the footer, allow intentional hold-to-scroll on PREV/NEXT edges while never auto-repeating SEL.
    const int selMinX = (tftWidth * 3) / 8;
    const int selMaxX = (tftWidth * 5) / 8;
    if ((t.x < selMinX || t.x > selMaxX) && now - lastDispatchMs >= 360) {
        lastDispatchMs = now - (360 - 140);
        lastApplied = t;
        hal_touch_apply(t);
    }
#else
    static long d_tmp = 0;
    if (millis() - d_tmp > 200 || LongPress) {
        BruceTouchPoint t;
        if (hal_touch_read(touchCfg(), t)) {
            d_tmp = millis();
            hal_touch_apply(t);
        }
    }
#endif
}

/*********************************************************************
** Function: powerOff
** location: mykeyboard.cpp
** Turns off the device (or try to)
**********************************************************************/
void powerOff() {
    pinMode(GPIO_NUM_0, INPUT_PULLUP);
    esp_sleep_enable_ext0_wakeup(GPIO_NUM_0, LOW);
    esp_deep_sleep_start();
}

/*********************************************************************
** Function: checkReboot
** location: mykeyboard.cpp
** Btn logic to turn off the device (name is odd btw)
**********************************************************************/
void checkReboot() {}
