#pragma once

#include "spi.h"

#include <asio/serial_port.hpp>

#include <string>

namespace tt09_levenshtein
{

class Context;

class TinyTapeoutSpi : public Spi
{
public:
    explicit TinyTapeoutSpi(Context& context, std::string_view devicePath = {});
    ~TinyTapeoutSpi();

public:
    asio::awaitable<void> enable() override;
    asio::awaitable<void> xmit(std::span<const std::byte> data, std::span<std::byte> buffer) override;
    asio::awaitable<void> disable() override;

private:
    asio::awaitable<void> init();
    asio::awaitable<std::string> execute(std::string_view command);
    static std::string getDevicePath();

    Context& m_context;
    std::string m_devicePath;
    std::optional<asio::serial_port> m_serialPort;
};

} // namespace tt09_levenshtein