#pragma once

#include <SFML/Graphics.hpp>
#include <stdexec/execution.hpp>
#include <stdexec/stop_token.hpp>

struct FrameReceiver {
    using receiver_concept = ex::receiver_tag;

    std::variant<std::monostate, int, std::exception_ptr, ex::set_stopped_t> value_{};

    void set_value(int value) noexcept { value_ = value; }

    void set_error(std::exception_ptr e) noexcept { value_ = e; }

    void set_stopped() noexcept { value_ = ex::set_stopped_t(); }

};