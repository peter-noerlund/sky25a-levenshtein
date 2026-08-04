#include "micropython_spi.h"

#include "from_hex.h"
#include "unique_enumerate_udev.h"
#include "unique_udev.h"
#include "unique_udev_device.h"

#include <asio/buffer.hpp>
#include <asio/read.hpp>
#include <asio/read_until.hpp>
#include <asio/this_coro.hpp>
#include <asio/use_awaitable.hpp>
#include <asio/write.hpp>
#include <fmt/format.h>
#include <libudev.h>

#include <array>
#include <cstdint>
#include <iterator>
#include <stdexcept>

namespace tt09_levenshtein
{

MicropythonSpi::MicropythonSpi(Context& context, std::string_view devicePath, std::uint16_t vendorId, std::uint16_t productId, std::string_view initSequence)
    : m_context(context)
    , m_devicePath(devicePath)
    , m_vendorId(vendorId)
    , m_productId(productId)
    , m_initSequence(initSequence)
{
}


MicropythonSpi::~MicropythonSpi()
{
    if (m_serialPort.has_value())
    {
        asio::write(*m_serialPort, asio::buffer(std::to_array<const std::uint8_t>({0x03, 0x03, 0x02})));
    }
}

asio::awaitable<void> MicropythonSpi::init()
{
    if (m_serialPort.has_value())
    {
        co_return;
    }

    if (m_devicePath.empty())
    {
        m_devicePath = getDevicePath();
    }

    auto executor = co_await asio::this_coro::executor;

    m_serialPort = asio::serial_port(executor, m_devicePath);

    // Based on the tt-commander-app, we send Ctrl+C twice, Ctrl+B to exit RAW REPL mode and Ctrl+D to reset

    const auto resetSequence = std::to_array<const std::uint8_t>({0x03, 0x03, 0x02, 0x04});
    co_await asio::async_write(*m_serialPort, asio::buffer(resetSequence), asio::use_awaitable);

    std::string lineBuffer;
    co_await asio::async_read_until(*m_serialPort, asio::dynamic_buffer(lineBuffer), ">>> ", asio::use_awaitable);

    // Enter RAW REPL mode by sending Ctrl+A
    const auto rawReplCommand = std::to_array<const std::uint8_t>({0x01});
    co_await asio::async_write(*m_serialPort, asio::buffer(rawReplCommand), asio::use_awaitable);

    lineBuffer.clear();
    co_await asio::async_read_until(*m_serialPort, asio::dynamic_buffer(lineBuffer), "raw REPL; CTRL-B to exit\r\n>", asio::use_awaitable);

    co_await execute(m_initSequence);
}

asio::awaitable<std::string> MicropythonSpi::execute(std::string_view command)
{
    co_await asio::async_write(*m_serialPort, asio::buffer(command), asio::use_awaitable);

    const auto commitCommand = std::to_array<const std::uint8_t>({0x04});
    co_await asio::async_write(*m_serialPort, asio::buffer(commitCommand), asio::use_awaitable);

    std::array<char, 2> okBuffer;
    co_await asio::async_read(*m_serialPort, asio::buffer(okBuffer), asio::use_awaitable);

    if (okBuffer[0] != 'O' || okBuffer[1] != 'K')
    {
        throw std::runtime_error("Device did not return expected response");
    }

    std::string response;
    auto cnt = co_await asio::async_read_until(*m_serialPort, asio::dynamic_buffer(response), "\x04>", asio::use_awaitable);
    response.resize(cnt);

    std::string_view responseView(response);

    auto exceptionStart = responseView.find('\x04');
    if (exceptionStart == std::string_view::npos)
    {
        throw std::runtime_error("Device returned invalid data");
    }

    auto exceptionEnd = responseView.find('\x04', exceptionStart + 1);
    if (exceptionEnd == std::string_view::npos)
    {
        throw std::runtime_error("Device returned invalid data");
    }   

    auto exception = responseView.substr(exceptionStart + 1, exceptionEnd - exceptionStart - 1);
    if (!exception.empty())
    {
        throw std::runtime_error(fmt::format("Device threw exception: {}", exception));
    }

    response.resize(exceptionStart);

    co_return response;
}

asio::awaitable<void> MicropythonSpi::enable()
{
    co_await init();

    co_await execute("spi_cs(0)");
}

asio::awaitable<void> MicropythonSpi::xmit(std::span<const std::byte> data, std::span<std::byte> buffer)
{
    std::string command = "spi.write(b'";
    for (auto b : data)
    {
        fmt::format_to(std::back_inserter(command), "\\x{:02x}", b);
    }
    fmt::format_to(std::back_inserter(command), "'); print(spi.read({}).hex())", buffer.size());
    
    auto response = co_await execute(command);

    std::string_view responseView(response);

    for (auto& b : buffer)
    {
        if (responseView.empty())
        {
            throw std::runtime_error("Invalid response from device");
        }

        b = std::byte(fromHex<std::uint8_t>(responseView.substr(0, 2)));

        responseView.remove_prefix(2);
    }
}

asio::awaitable<void> MicropythonSpi::disable()
{
    co_await execute("spi_cs(1)");
}

std::string MicropythonSpi::getDevicePath()
{
    UniqueUdev udev(udev_new());
    UniqueUdevEnumerate udevEnum(udev_enumerate_new(udev.get()));
    udev_enumerate_add_match_subsystem(udevEnum.get(), "tty");
    udev_enumerate_scan_devices(udevEnum.get());

    auto ttyDevices = udev_enumerate_get_list_entry(udevEnum.get());
    decltype(ttyDevices) ttyDevice;
    udev_list_entry_foreach(ttyDevice, ttyDevices)
    {
        UniqueUdevDevice device(udev_device_new_from_syspath(udev.get(), udev_list_entry_get_name(ttyDevice)));
        if (!device)
        {
            continue;
        }

        auto usbDevice = udev_device_get_parent_with_subsystem_devtype(device.get(), "usb", "usb_device");
        if (!usbDevice)
        {
            continue;
        }

        auto vendor = fromHex<unsigned int>(udev_device_get_sysattr_value(usbDevice, "idVendor"));
        if (fromHex<unsigned int>(udev_device_get_sysattr_value(usbDevice, "idVendor")) != m_vendorId)
        {
            continue;
        }

        if (fromHex<unsigned int>(udev_device_get_sysattr_value(usbDevice, "idProduct")) != m_productId)
        {
            continue;
        }

        auto devicePath = udev_device_get_devnode(device.get());
        if (devicePath)
        {
            return std::string(devicePath);
        }
    }

    throw std::runtime_error("No device found");
}

} // namespace tt09_levenshtein