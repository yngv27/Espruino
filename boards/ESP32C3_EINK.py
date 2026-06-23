#!/bin/false
# ESP32-C3 e-ink reader: ED043WC1 (SSD1677, 800x480) + resistor-ladder buttons
# Pin map from crosspoint-reader/community-sdk (Xteink X4)

import pinutils;
info = {
 'name'                     : "ESP32C3_EINK",
 'espruino_page_link'       : 'ESP32',
 'default_console'          : "EV_SERIAL1",
 'default_console_baudrate' : "115200",
 'variables'                : 4095,
 'io_buffer_size'           : 4096,
 'binary_name'              : 'espruino_%v_esp32c3_eink.bin',
 'build' : {
   'optimizeflags' : '-Og',
   'libraries' : [
     'ESP32',
     'NET',
     'GRAPHICS',
     'CRYPTO','SHA256','SHA512',
     'TLS',
     'FILESYSTEM',
     'BLUETOOTH',
   ],
   'makefile' : [
     'DEFINES+=-DESP_PLATFORM -DESP32=1',
     'DEFINES+=-DESP_STACK_SIZE=25000',
     'DEFINES+=-DJSVAR_MALLOC',
     'DEFINES+=-DUSE_FONT_6X8',
     'DEFINES+=-DESPR_USE_USB_SERIAL_JTAG',
     'DEFINES+=-DXTEINK=1',
     'DEFINES+=-DXTEINK_X4=1',
     'DEFINES+=-DCUSTOM_GETBATTERY=jswrap_xteink_getBattery',
     'ESP32_FLASH_MAX=1572864',
     'INCLUDE += -I$(ROOT)/libs/xteink',
     'WRAPPERSOURCES += libs/xteink/jswrap_xteink.c',
     'WRAPPERSOURCES += libs/xteink/epd_ssd1677.c',
     'WRAPPERSOURCES += libs/xteink/input_manager.c',
     'WRAPPERSOURCES += libs/xteink/battery_monitor.c',
     'WRAPPERSOURCES += libs/xteink/xteink_spi.c',
   ]
 }
};

chip = {
  'part'    : "ESP32C3",
  'family'  : "ESP32_IDF4",
  'package' : "",
  'ram'     : 400,
  'flash'   : 0,
  'speed'   : 160,
  'usart'   : 2,
  'spi'     : 1,
  'i2c'     : 1,
  'adc'     : 2,
  'dac'     : 0,
  'saved_code' : {
    'address' : 0x320000,
    'page_size' : 4096,
    'pages' : 224,
    'flash_available' : 1344,
  },
};

devices = {
  'EPD' : {
    'width' : 800, 'height' : 480,
    'pin_sck' : 'D8', 'pin_mosi' : 'D10', 'pin_cs' : 'D21',
    'pin_dc' : 'D4', 'pin_rst' : 'D5', 'pin_busy' : 'D6',
  },
  'SD' : {
    'pin_cs' : 'D12',
    'pin_di' : 'D10',
    'pin_do' : 'D7',
    'pin_clk' : 'D8',
  },
  'BTN_BACK'    : { 'pin' : 'D1', 'pinstate' : 'ADC_IN' },
  'BTN_CONFIRM' : { 'pin' : 'D1', 'pinstate' : 'ADC_IN' },
  'BTN_LEFT'    : { 'pin' : 'D1', 'pinstate' : 'ADC_IN' },
  'BTN_RIGHT'   : { 'pin' : 'D1', 'pinstate' : 'ADC_IN' },
  'BTN_UP'      : { 'pin' : 'D2', 'pinstate' : 'ADC_IN' },
  'BTN_DOWN'    : { 'pin' : 'D2', 'pinstate' : 'ADC_IN' },
  'BTN_POWER'   : { 'pin' : 'D3', 'inverted':1, 'pinstate' : 'IN_PULLUP' },
};

board_esp32 = {
   'top' : ['GND','D23','D22','D1','D3','D21','D20','D19','D18','D5','D17','D16','D4','D0'],
   'bottom' : ['D12','D14','D27','D26','D25','D33','D32','D35','D34','D39','D36','EN','3V3','GND'],
   'right' : [ 'GND','D13','D9','D10','D11','D6','D7','D8','D15','D2']
};
board_esp32["bottom"].reverse()
board_esp32["right"].reverse()
board_esp32["_css"] = """
#board {
  width:  600px;
  height: 435px;
  left: 50px;
  top: 170px;
  background-image: url(img/ESP32C3.jpg);
}
#boardcontainer {
  height: 700px;
}
#board #right {
  top: 80px;
  left: 600px;
}
#board #top {
  bottom: 440px;
  left: 155px;
}
#board #bottom  {
  top: 435px;
  left: 155px;
}
#board .rightpin {
  height: 28px;
}
#board .toppin, #board .bottompin {
  width: 24px;
}
""";

boards = [ board_esp32 ];

def get_pins():
  pins = pinutils.generate_pins(0,21)

  pinutils.findpin(pins, "PD0", True)["functions"]["ADC1_IN0"]=0;
  pinutils.findpin(pins, "PD1", True)["functions"]["ADC1_IN1"]=0;
  pinutils.findpin(pins, "PD2", True)["functions"]["ADC1_IN2"]=0;
  pinutils.findpin(pins, "PD3", True)["functions"]["ADC1_IN3"]=0;
  pinutils.findpin(pins, "PD4", True)["functions"]["ADC1_IN4"]=0;

  pinutils.findpin(pins, "PD18", True)["functions"]["USB"]=0;
  pinutils.findpin(pins, "PD19", True)["functions"]["USB"]=0;
  pinutils.findpin(pins, "PD20", True)["functions"]["USART1_RX"]=0;
  pinutils.findpin(pins, "PD21", True)["functions"]["USART1_TX"]=0;
  pinutils.findpin(pins, "PD9", True)["functions"]["I2C1_SCL"]=0;
  pinutils.findpin(pins, "PD8", True)["functions"]["I2C1_SDA"]=0;

  # Shared SPI bus for e-ink (CS D21) and microSD (CS D12)
  pinutils.findpin(pins, "PD8", True)["functions"]["SPI1_SCK"]=0;
  pinutils.findpin(pins, "PD10", True)["functions"]["SPI1_MOSI"]=0;
  pinutils.findpin(pins, "PD7", True)["functions"]["SPI1_MISO"]=0;

  for pin in pins:
    pin["functions"]["3.3"]=0;
  return pins
