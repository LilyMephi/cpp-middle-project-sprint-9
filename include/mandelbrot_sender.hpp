#pragma once

#include "mandelbrot_fractal_utils.hpp"
#include "types_sfml.hpp"

#include <stdexec/execution.hpp>

using namespace std::chrono_literals;
namespace ex = stdexec;

namespace mandelbrot {

static auto MakeComputeSender(RenderSettings settings, ViewPort viewport) {
    static AvrTimeCounter time_counter;
    return ex::then([&](FrameBuffer *fb) {
               time_counter.start();
               auto to_complex = Pixel2DToComplex(fb.w, fb.h, viewport, settings.width, settings.height);
               std::uint32_t iterations =
                   CalculateIterationsForPoint(to_complex, settings.max_iterations, settings.escape_radius);
                RgbColor rgb_color = IterationsToColor(iterations, settings.max_iterations);

           }) |
           ex::then([&](FrameBuffer *fb) {
               time_counter.End();
               if (time_counter.Count() % 10 == 0) {
                   std::println("\nAverage compute time: {} ms over {} frames", time_counter.GetAvr(),
                                time_counter.Count());
               }
               return fb;
           });
}

}  // namespace mandelbrot
