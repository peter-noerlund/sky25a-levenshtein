#include "tiny_tapeout_spi.h"

namespace tt09_levenshtein
{

TinyTapeoutSpi::TinyTapeoutSpi(Context& context, std::string_view devicePath)
    : MicropythonSpi(
        context,
        devicePath,
        0x2E8A,
        0x0005,
        "tt.shuttle.tt_um_pchri03_levenshtein.enable()"
        "; spi_cs = tt.pins.pin_ui_in4"
        "; spi_sck = tt.pins.pin_ui_in5"
        "; spi_mosi = tt.pins.pin_ui_in6"
        "; spi_miso = tt.pins.pin_uo_out7"
        "; spi_cs.init(spi_cs.OUT)"
        "; spi_sck.init(spi_sck.OUT)"
        "; spi_mosi.init(spi_mosi.OUT)"
        "; spi_miso.init(spi_miso.IN)"
        "; spi_cs(1)"
        "; spi_sck(1)"
        "; spi = machine.SoftSPI(baudrate=500000, polarity=1, phase=1, sck=spi_sck, mosi=spi_mosi, miso=spi_miso)"
    )
{
}

} // namespace tt09_levenshtein