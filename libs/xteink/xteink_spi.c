#include "xteink_spi.h"
#include "jswrap_xteink.h"
#include "jshardwareSpi.h"

static IOEventFlags xteink_spi = EV_SPI1;
static bool xteink_spi_ready;

void xteink_spi_init(void) {
  if (xteink_spi_ready) return;

  jshPinOutput(XTEINK_EPD_CS, 1);
  jshPinOutput(XTEINK_SD_CS, 1);

  JshSPIInfo inf;
  jshSPIInitInfo(&inf);
  inf.baudRate = 40000000;
  inf.pinSCK = XTEINK_SPI_SCLK;
  inf.pinMOSI = XTEINK_SPI_MOSI;
  inf.pinMISO = XTEINK_SPI_MISO;
  jshSPISetup(xteink_spi, &inf);
  xteink_spi_ready = true;
}

IOEventFlags xteink_spi_device(void) {
  return xteink_spi;
}
