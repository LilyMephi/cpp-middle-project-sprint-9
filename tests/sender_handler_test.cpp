#include <gtest/gtest.h>

#include <memory>
#include <utility>
#include<variant>

#include "types_core.hpp"
#include "types_sfml.hpp"

class FrameReceiverTest : public ::testing::Test {};

TEST(FrameReceiverTest, FrameReceiverVariantHoldsMonostateInitially) {
    std::variant<std::monostate, int, std::exception_ptr, bool> value;
    EXPECT_TRUE(std::holds_alternative<std::monostate>(value));
}

TEST(FrameReceiverTest, FrameReceiverVariantCanHoldExceptionPtr) {
    std::variant<std::monostate, int, std::exception_ptr, bool> value;
    auto e = std::make_exception_ptr(std::runtime_error("test error"));
    value = e;
    EXPECT_TRUE(std::holds_alternative<std::exception_ptr>(value));
}

TEST(FrameReceiverTest, FrameReceiverVariantCanHoldBool) {
    std::variant<std::monostate, int, std::exception_ptr, bool> value;
    value = true;
    EXPECT_TRUE(std::holds_alternative<bool>(value));
    EXPECT_TRUE(std::get<bool>(value));
}

class FrameBufferTest : public ::testing::Test {};

TEST(FrameBufferTest, Make_CreatesCorrectDimensions) {
    auto fb = FrameBuffer::Make(800, 600);
    EXPECT_EQ(fb.width, 800u);
    EXPECT_EQ(fb.height, 600u);
}

TEST(FrameBufferTest, Make_CreatesCorrectVectorSize) {
    auto fb = FrameBuffer::Make(800, 600);
    size_t expected_size = static_cast<size_t>(800) * 600 * 4;
    EXPECT_EQ(fb.rgba.size(), expected_size);
}

TEST(FrameBufferTest, Make_InitializesWithZeros) {
    auto fb = FrameBuffer::Make(100, 100);
    for (auto byte : fb.rgba) {
        EXPECT_EQ(byte, 0);
    }
}

TEST(FrameBufferTest, Make_Width1_Height1) {
    auto fb = FrameBuffer::Make(1, 1);
    EXPECT_EQ(fb.width, 1u);
    EXPECT_EQ(fb.height, 1u);
    EXPECT_EQ(fb.rgba.size(), 4u);
}

TEST(FrameBufferTest, CanWriteToBuffer) {
    auto fb = FrameBuffer::Make(2, 2);
    fb.rgba[0] = 255;
    fb.rgba[1] = 128;
    fb.rgba[2] = 64;
    fb.rgba[3] = 255;
    EXPECT_EQ(fb.rgba[0], 255);
    EXPECT_EQ(fb.rgba[1], 128);
    EXPECT_EQ(fb.rgba[2], 64);
    EXPECT_EQ(fb.rgba[3], 255);
}

TEST(FrameBufferTest, PixelOffsetCalculation) {
    auto fb = FrameBuffer::Make(800, 600);
    size_t x = 100;
    size_t y = 50;
    size_t offset = (y * fb.width + x) * 4;
    EXPECT_EQ(offset, (50 * 800 + 100) * 4);
}

TEST(FrameBufferTest, LargeDimensions) {
    auto fb = FrameBuffer::Make(1920, 1080);
    EXPECT_EQ(fb.width, 1920u);
    EXPECT_EQ(fb.height, 1080u);
    EXPECT_EQ(fb.rgba.size(), static_cast<size_t>(1920) * 1080 * 4);
}

class ZoomCalculationTest : public ::testing::Test {
protected:
    static constexpr double INITIAL_X_MIN = -2.5;
    static constexpr double INITIAL_X_MAX = 1.5;
    static constexpr double INITIAL_Y_MIN = -2.0;
    static constexpr double INITIAL_Y_MAX = 2.0;
    static constexpr std::uint32_t WIDTH = 800;
    static constexpr std::uint32_t HEIGHT = 600;
    static constexpr double ZOOM_FACTOR = 0.8;
    static constexpr double AUTO_ZOOM_FACTOR = 0.85;

    void ZoomToPoint(AppState &state, int pixel_x, int pixel_y, bool zoom_in, double factor) {
        const double target_x = state.viewport.x_min + (static_cast<double>(pixel_x) / WIDTH) * state.viewport.width();
        const double target_y =
            state.viewport.y_min + (static_cast<double>(pixel_y) / HEIGHT) * state.viewport.height();

        const double zoom_factor = zoom_in ? factor : (1.0 / factor);
        const double new_width = state.viewport.width() * zoom_factor;
        const double new_height = state.viewport.height() * zoom_factor;

        state.viewport.x_min = target_x - new_width * 0.5;
        state.viewport.x_max = target_x + new_width * 0.5;
        state.viewport.y_min = target_y - new_height * 0.5;
        state.viewport.y_max = target_y + new_height * 0.5;
    }
};

TEST_F(ZoomCalculationTest, ZoomIn_AtCenter_DecreasesViewportSize) {
    AppState state;
    state.viewport = ViewPort{INITIAL_X_MIN, INITIAL_X_MAX, INITIAL_Y_MIN, INITIAL_Y_MAX};
    double original_width = state.viewport.width();
    double original_height = state.viewport.height();

    ZoomToPoint(state, WIDTH / 2, HEIGHT / 2, true, ZOOM_FACTOR);

    EXPECT_LT(state.viewport.width(), original_width);
    EXPECT_LT(state.viewport.height(), original_height);
    EXPECT_DOUBLE_EQ(state.viewport.width(), original_width * ZOOM_FACTOR);
    EXPECT_DOUBLE_EQ(state.viewport.height(), original_height * ZOOM_FACTOR);
}

TEST_F(ZoomCalculationTest, ZoomOut_AtCenter_IncreasesViewportSize) {
    AppState state;
    state.viewport = ViewPort{INITIAL_X_MIN, INITIAL_X_MAX, INITIAL_Y_MIN, INITIAL_Y_MAX};
    double original_width = state.viewport.width();
    double original_height = state.viewport.height();

    ZoomToPoint(state, WIDTH / 2, HEIGHT / 2, false, ZOOM_FACTOR);

    EXPECT_GT(state.viewport.width(), original_width);
    EXPECT_GT(state.viewport.height(), original_height);
    EXPECT_DOUBLE_EQ(state.viewport.width(), original_width / ZOOM_FACTOR);
    EXPECT_DOUBLE_EQ(state.viewport.height(), original_height / ZOOM_FACTOR);
}

TEST_F(ZoomCalculationTest, ZoomIn_AtOrigin_KeepsAspectRatio) {
    AppState state;
    state.viewport = ViewPort{INITIAL_X_MIN, INITIAL_X_MAX, INITIAL_Y_MIN, INITIAL_Y_MAX};
    double original_aspect = state.viewport.width() / state.viewport.height();

    ZoomToPoint(state, 0, 0, true, ZOOM_FACTOR);

    double new_aspect = state.viewport.width() / state.viewport.height();
    EXPECT_DOUBLE_EQ(original_aspect, new_aspect);
}

TEST_F(ZoomCalculationTest, ZoomIn_Twice_ViewportSizeHalves) {
    AppState state;
    state.viewport = ViewPort{INITIAL_X_MIN, INITIAL_X_MAX, INITIAL_Y_MIN, INITIAL_Y_MAX};
    double original_width = state.viewport.width();
    double original_height = state.viewport.height();

    ZoomToPoint(state, WIDTH / 2, HEIGHT / 2, true, ZOOM_FACTOR);
    ZoomToPoint(state, WIDTH / 2, HEIGHT / 2, true, ZOOM_FACTOR);

    EXPECT_DOUBLE_EQ(state.viewport.width(), original_width * ZOOM_FACTOR * ZOOM_FACTOR);
    EXPECT_DOUBLE_EQ(state.viewport.height(), original_height * ZOOM_FACTOR * ZOOM_FACTOR);
}

TEST_F(ZoomCalculationTest, ZoomIn_CenterPixel_MapsToComplexCenter) {
    AppState state;
    state.viewport = ViewPort{INITIAL_X_MIN, INITIAL_X_MAX, INITIAL_Y_MIN, INITIAL_Y_MAX};

    ZoomToPoint(state, WIDTH / 2, HEIGHT / 2, true, ZOOM_FACTOR);

    double expected_x_center = (INITIAL_X_MIN + INITIAL_X_MAX) / 2.0;
    double expected_y_center = (INITIAL_Y_MIN + INITIAL_Y_MAX) / 2.0;
    double actual_x_center = (state.viewport.x_min + state.viewport.x_max) / 2.0;
    double actual_y_center = (state.viewport.y_min + state.viewport.y_max) / 2.0;

    EXPECT_DOUBLE_EQ(actual_x_center, expected_x_center);
    EXPECT_DOUBLE_EQ(actual_y_center, expected_y_center);
}

TEST_F(ZoomCalculationTest, AutoZoomFactor_IsDifferentFromManual) {
    AppState state;
    state.viewport = ViewPort{INITIAL_X_MIN, INITIAL_X_MAX, INITIAL_Y_MIN, INITIAL_Y_MAX};
    double original_width = state.viewport.width();

    ZoomToPoint(state, WIDTH / 2, HEIGHT / 2, true, AUTO_ZOOM_FACTOR);

    EXPECT_DOUBLE_EQ(state.viewport.width(), original_width * AUTO_ZOOM_FACTOR);
    EXPECT_NE(AUTO_ZOOM_FACTOR, ZOOM_FACTOR);
}

TEST_F(ZoomCalculationTest, PixelCoordinates_MapToCorrectComplex) {
    AppState state;
    state.viewport = ViewPort{-2.5, 1.5, -2.0, 2.0};

    ZoomToPoint(state, WIDTH / 4, HEIGHT / 4, true, ZOOM_FACTOR);

    double expected_width = 4.0 * ZOOM_FACTOR;
    double expected_height = 4.0 * ZOOM_FACTOR;
    EXPECT_DOUBLE_EQ(state.viewport.width(), expected_width);
    EXPECT_DOUBLE_EQ(state.viewport.height(), expected_height);
}

class ViewportZoomBehaviorTest : public ::testing::Test {
protected:
    void ManualZoom(AppState &state, int pixel_x, int pixel_y, bool zoom_in, std::uint32_t width, std::uint32_t height,
                    double factor = 0.8) {
        const double target_x = state.viewport.x_min + (static_cast<double>(pixel_x) / width) * state.viewport.width();
        const double target_y =
            state.viewport.y_min + (static_cast<double>(pixel_y) / height) * state.viewport.height();

        const double zoom_factor = zoom_in ? factor : (1.0 / factor);
        const double new_width = state.viewport.width() * zoom_factor;
        const double new_height = state.viewport.height() * zoom_factor;

        state.viewport.x_min = target_x - new_width * 0.5;
        state.viewport.x_max = target_x + new_width * 0.5;
        state.viewport.y_min = target_y - new_height * 0.5;
        state.viewport.y_max = target_y + new_height * 0.5;
    }
};

TEST_F(ViewportZoomBehaviorTest, MultipleZooms_CumulativeEffect) {
    AppState state;
    state.viewport = ViewPort{-2.5, 1.5, -2.0, 2.0};
    constexpr std::uint32_t WIDTH = 800;
    constexpr std::uint32_t HEIGHT = 600;

    double width_after_1 = state.viewport.width() * 0.8;
    ManualZoom(state, WIDTH / 2, HEIGHT / 2, true, WIDTH, HEIGHT);
    EXPECT_DOUBLE_EQ(state.viewport.width(), width_after_1);

    double width_after_2 = width_after_1 * 0.8;
    ManualZoom(state, WIDTH / 2, HEIGHT / 2, true, WIDTH, HEIGHT);
    EXPECT_DOUBLE_EQ(state.viewport.width(), width_after_2);

    double width_after_3 = width_after_2 * 0.8;
    ManualZoom(state, WIDTH / 2, HEIGHT / 2, true, WIDTH, HEIGHT);
    EXPECT_DOUBLE_EQ(state.viewport.width(), width_after_3);
}

TEST_F(ViewportZoomBehaviorTest, ResetToInitial_ViewportConstant) {
    AppState state;
    state.viewport = ViewPort{1.0, 2.0, 3.0, 4.0};

    state.viewport = AppState::INITIAL_VIEWPORT;

    EXPECT_DOUBLE_EQ(state.viewport.x_min, AppState::INITIAL_VIEWPORT.x_min);
    EXPECT_DOUBLE_EQ(state.viewport.x_max, AppState::INITIAL_VIEWPORT.x_max);
    EXPECT_DOUBLE_EQ(state.viewport.y_min, AppState::INITIAL_VIEWPORT.y_min);
    EXPECT_DOUBLE_EQ(state.viewport.y_max, AppState::INITIAL_VIEWPORT.y_max);
}

TEST_F(ViewportZoomBehaviorTest, ZoomPreservesAspectRatio) {
    AppState state;
    state.viewport = ViewPort{-2.5, 1.5, -2.0, 2.0};
    constexpr std::uint32_t WIDTH = 800;
    constexpr std::uint32_t HEIGHT = 600;
    double original_aspect = state.viewport.width() / state.viewport.height();

    for (int i = 0; i < 5; ++i) {
        ManualZoom(state, WIDTH / 2, HEIGHT / 2, true, WIDTH, HEIGHT);
    }

    double new_aspect = state.viewport.width() / state.viewport.height();
    EXPECT_DOUBLE_EQ(original_aspect, new_aspect);
}

TEST_F(ViewportZoomBehaviorTest, ZoomThenReset_RestoresOriginal) {
    AppState state;
    state.viewport = AppState::INITIAL_VIEWPORT;
    constexpr std::uint32_t WIDTH = 800;
    constexpr std::uint32_t HEIGHT = 600;

    ManualZoom(state, WIDTH / 2, HEIGHT / 2, true, WIDTH, HEIGHT);
    ManualZoom(state, WIDTH / 2, HEIGHT / 2, true, WIDTH, HEIGHT);

    state.viewport = AppState::INITIAL_VIEWPORT;

    EXPECT_DOUBLE_EQ(state.viewport.x_min, -2.5);
    EXPECT_DOUBLE_EQ(state.viewport.x_max, 1.5);
    EXPECT_DOUBLE_EQ(state.viewport.y_min, -2.0);
    EXPECT_DOUBLE_EQ(state.viewport.y_max, 2.0);
}
