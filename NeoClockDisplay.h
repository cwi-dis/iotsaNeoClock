#ifndef _NEOCLOCKDISPLAY_H_
#define _NEOCLOCKDISPLAY_H_
#include <Arduino.h>
#include "iotsa.h"

// What the clock is doing, for iotsa's breadcrumbs (cwi-dis/iotsa#276): after a
// watchdog reset /api/status shows these numbers as "code" (#15).
enum NeoClockCrumb : uint8_t {
  NEOCLOCK_CRUMB_FRAME = IOTSA_CRUMB_APP, // 128: computing a frame
  NEOCLOCK_CRUMB_ALERT,                   // 129: playing an alert (reads its file)
  NEOCLOCK_CRUMB_WAIT,                    // 130: waiting until the strip can take a new frame
  NEOCLOCK_CRUMB_SHOW                     // 131: sending the frame; on the ESP8266 with interrupts off
};

// Thin abstraction over "something that can show NUM_LEDS colors". The only
// implementation today (NeoPixelStripDisplay) wraps Adafruit_NeoPixel, but the
// clock-face/status/alert rendering code only ever talks to this interface, so
// a future mock implementation could exercise that rendering code without any
// real hardware attached.
class NeoClockDisplay {
public:
  virtual ~NeoClockDisplay() {}
  virtual void begin() = 0;
  virtual void clear() = 0;
  virtual void setPixel(int index, uint32_t rgb) = 0;
  virtual uint32_t getPixel(int index) = 0;
  virtual void show() = 0;
};

#endif
