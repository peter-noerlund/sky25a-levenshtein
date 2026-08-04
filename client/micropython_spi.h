#pragma once

#include "spi.h"

#include <asio/serial_port.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace tt09_levenshtein
{

class Context;

class MicropythonSpi : public Spi
{
public:
    explicit MicropythonSpi(Context& context, std::string_view devicePath, std::uint16_t vendorId, std::uint16_t productId, std::string_view initSequence);
    ~MicropythonSpi();

public:
    asio::awaitable<void> enable() override;
    asio::awaitable<void> xmit(std::span<const std::byte> data, std::span<std::byte> buffer) override;
    asio::awaitable<void> disable() override;

private:
    asio::awaitable<void> init();
    asio::awaitable<std::string> execute(std::string_view command);
    std::string getDevicePath();

    Context& m_context;
    std::string m_devicePath;
    std::uint16_t m_vendorId;
    std::uint16_t m_productId;
    std::string m_initSequence;
    std::optional<asio::serial_port> m_serialPort;
};

} // namespace tt09_levenshtein