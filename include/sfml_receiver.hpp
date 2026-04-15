#pragma once

#include <SFML/Graphics.hpp>
#include <stdexec/execution.hpp>

struct FrameReceiver {
    void set_value() noexcept {}  // Пустой, т.к. sender void
    void set_stopped() noexcept {}
    void set_error(std::exception_ptr) noexcept {}
};