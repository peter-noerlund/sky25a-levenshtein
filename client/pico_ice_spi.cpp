#include "pico_ice_spi.h"

namespace tt09_levenshtein
{

PicoIceSpi::PicoIceSpi(Context& context, std::string_view devicePath)
    : MicropythonSpi(
        context,
        devicePath,
        0x1209,
        0xB1C0,
        "import ice"
        "; import time"
        "; from machine import Pin"
        "; fpga = ice.fpga(cdone=Pin(26), clock=Pin(24), creset=Pin(27), cram_cs=Pin(9), cram_mosi=Pin(8), cram_sck=Pin(10), frequency=48)"
        "; fpga.start()"
        "; time.sleep(1)"
        "; spi_miso = Pin(0)"
        "; spi_cs = Pin(1)"
        "; spi_sck = Pin(2)"
        "; spi_mosi = Pin(3)"
        "; spi_cs.init(spi_cs.OUT)"
        "; spi = machine.SPI(baudrate=6000000, polarity=1, phase=1, sck=spi_sck, mosi=spi_mosi, miso=spi_miso)"
    )
{
}

} // namespace tt09_levenshtein