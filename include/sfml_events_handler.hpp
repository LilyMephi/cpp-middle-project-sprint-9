#pragma once

#include <SFML/Graphics.hpp>
#include <stdexec/execution.hpp>

#include "types_core.hpp"

class SfmlEventHandler {
public:
    template <typename Receiver>
    struct OperationState {
        Receiver receiver_;
        sf::RenderWindow &window_;
        RenderSettings render_settings_;
        AppState &state_;
        float last_zoom_time_ = 0.0f;

        static constexpr float ZOOM_INTERVAL_MS = 100.0f;

        template <typename R>
        explicit OperationState(R &&r, sf::RenderWindow &window, RenderSettings render_settings, AppState &state)
            : receiver_{std::forward<R>(r)}, window_{window}, render_settings_{render_settings}, state_{state} {}

        void start() &noexcept {
            HandleEvents();
            if (state_.should_exit)
                ex::set_stopped(std::move(receiver_));
            else
                ex::set_value(std::move(receiver_));
        }

    private:
        void HandleEvents() {
            sf::Event event;
            while (window_.pollEvent(event)) {
                switch (event.type) {
                case sf::Event::Closed: {
                    state_.should_exit = true;
                    break;
                }
                case sf::Event::KeyPressed: {
                    HandleKeyPress(event.key);
                    break;
                }
                case sf::Event::MouseButtonPressed: {
                    if (event.mouseButton.button == sf::Mouse::Left) {
                        state_.left_mouse_pressed = true;
                    } else if (event.mouseButton.button == sf::Mouse::Right) {
                        state_.right_mouse_pressed = true;
                    }
                    HandleMousePress(event.mouseButton);
                    break;
                }
                case sf::Event::MouseButtonReleased: {
                    HandleMouseRelease(event.mouseButton);
                    break;
                }
                case sf::Event::MouseWheelScrolled: {
                    sf::Vector2i mouse_pos = sf::Mouse::getPosition(window_);
                    HandleAutoZoom();
                    break;
                }
                default:
                    break;
                }
                HandleAutoZoom();
            }
        }

        void HandleKeyPress(const sf::Event::KeyEvent &key) {
            switch (key.code) {
            case sf::Keyboard::Escape:
                state_.should_exit = true;
                return;
            case sf::Keyboard::X:
                state_.auto_zoom_enabled = !state_.auto_zoom_enabled;
                if (state_.auto_zoom_enabled) {
                    sf::Vector2i mouse_pos(AppState::AUTO_ZOOM_TARGET_X * 400 + 400,
                                           -AppState::AUTO_ZOOM_TARGET_Y * 300 + 300);
                    ZoomToPoint(mouse_pos.x, mouse_pos.y, true, 0.8);
                }
                break;
            case sf::Keyboard::C:
                state_.viewport = AppState::INITIAL_VIEWPORT;
                state_.auto_zoom_enabled = false;
                break;
            case sf::Keyboard::Equal: {
                sf::Vector2i mouse_pos = sf::Mouse::getPosition(window_);
                ZoomToPoint(mouse_pos.x, mouse_pos.y, true);
            } break;
            case sf::Keyboard::Hyphen: {
                sf::Vector2i mouse_pos = sf::Mouse::getPosition(window_);
                ZoomToPoint(mouse_pos.x, mouse_pos.y, false);
            } break;
            default:
                break;
            }
        }

        void HandleMousePress(const sf::Event::MouseButtonEvent &mouse) {
            float current_time = state_.zoom_clock.getElapsedTime().asSeconds();
            if (current_time - last_zoom_time_ < ZOOM_INTERVAL_MS / 1000.0f) {
                return;
            }

            bool zoom_in = (mouse.button == sf::Mouse::Left);
            sf::Vector2i mouse_pos = sf::Mouse::getPosition(window_);
            ZoomToPoint(mouse_pos.x, mouse_pos.y, zoom_in);
        }

        void HandleMouseRelease(const sf::Event::MouseButtonEvent &mouse) {
            if (mouse.button == sf::Mouse::Left) {
                state_.left_mouse_pressed = false;
            } else if (mouse.button == sf::Mouse::Right) {
                state_.right_mouse_pressed = false;
            }
        }

        void HandleAutoZoom() {
            if (!state_.auto_zoom_enabled)
                return;

            float current_time = state_.zoom_clock.getElapsedTime().asSeconds();
            if (current_time - last_zoom_time_ < ZOOM_INTERVAL_MS / 1000.0f) {
                return;
            }

            sf::Vector2i target_pos(
                AppState::AUTO_ZOOM_TARGET_X * window_.getSize().x * 0.5f + window_.getSize().x * 0.5f,
                -AppState::AUTO_ZOOM_TARGET_Y * window_.getSize().y * 0.5f + window_.getSize().y * 0.5f);
            ZoomToPoint(target_pos.x, target_pos.y, true, 0.85);
        }

        void ZoomToPoint(int pixel_x, int pixel_y, bool zoom_in, double factor = 0.8) {
            last_zoom_time_ = state_.zoom_clock.getElapsedTime().asSeconds();

            const double target_x = state_.viewport.x_min +
                                    (static_cast<double>(pixel_x) / render_settings_.width) * state_.viewport.width();
            const double target_y = state_.viewport.y_min +
                                    (static_cast<double>(pixel_y) / render_settings_.height) * state_.viewport.height();

            const double zoom_factor = zoom_in ? factor : (1.0 / factor);
            const double new_width = state_.viewport.width() * zoom_factor;
            const double new_height = state_.viewport.height() * zoom_factor;

            state_.viewport.x_min = target_x - new_width * 0.5;
            state_.viewport.x_max = target_x + new_width * 0.5;
            state_.viewport.y_min = target_y - new_height * 0.5;
            state_.viewport.y_max = target_y + new_height * 0.5;

            state_.need_rerender = true;
            state_.zoom_clock.restart();
        }
    };

    sf::RenderWindow &window_;
    RenderSettings render_settings_;
    AppState &state_;

    SfmlEventHandler(sf::RenderWindow &window, RenderSettings render_settings, AppState &state)
        : window_{window}, render_settings_{render_settings}, state_{state} {}

    /* Ваш код методов connect() и get_completion_signatures() здесь */

    template <typename Receiver>
    auto connect(Receiver receiver_) {
        return OperationState<std::decay_t<Receiver>>(std::forward<Receiver>(receiver_), window_, render_settings_,
                                                      state_);
    }
};
template <class Env>
constexpr auto get_completion_signatures(SfmlEventHandler, Env) noexcept {
    return ex::completion_signatures<ex::set_value_t(), ex::set_stopped_t()>();
}
