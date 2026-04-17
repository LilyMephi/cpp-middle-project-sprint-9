#pragma once

#include "mandelbrot_fractal_utils.hpp"
#include "types_sfml.hpp"

#include <stdexec/execution.hpp>

using namespace std::chrono_literals;
namespace ex = stdexec;

namespace mandelbrot {

static auto MakeComputeSender(RenderSettings settings, ViewPort viewport) {
    static AvrTimeCounter time_counter;
    size_t pixel_size = settings.width * settings.height;
    return ex ::then([&time_counter](FrameBuffer fb) {
               time_counter.Start();
               return fb;
           }) |
           ex::bulk(ex::par_unseq, pixel_size,
                    [settings = std::move(settings), viewport](size_t idx, FrameBuffer fb) {
                        size_t x = idx % settings.width;
                        size_t y = idx / settings.width;
                        Complex to_complex = Pixel2DToComplex(x, y, viewport, settings.width, settings.height);
                        std::uint32_t iterations =
                            CalculateIterationsForPoint(to_complex, settings.max_iterations, settings.escape_radius);
                        RgbColor rgb_color = IterationsToColor(iterations, settings.max_iterations);

                        std::size_t offset = (y * fb.width + x) * 4;
                        fb.rgba[offset + 0] = rgb_color.r;
                        fb.rgba[offset + 1] = rgb_color.g;
                        fb.rgba[offset + 2] = rgb_color.b;
                        fb.rgba[offset + 3] = 0xFF;
                    }) |
           ex::then([&time_counter](FrameBuffer fb) {
               time_counter.End();
               if (time_counter.Count() % 10 == 0) {
                   std::println("\nAverage compute time: {} ms over {} frames", time_counter.GetAvr(),
                                time_counter.Count());
               }
               return fb;
           });
}

}  // namespace mandelbrot

// static auto MakeComputeSender(/*...*/) {
//     auto fb = std::make_unique<FrameBuffer>(/*init*/);  // Thread-local per sender
//     AvrTimeCounter time_counter;  // Local
//     return stdexec::bulk(stdexec::par_unseq, pixel_size, [&](size_t idx) {
//         size_t x = idx % settings.width;
//         size_t y = idx / settings.width;  // Bug: was height!
//         // ... compute rgb_color
//         auto offset = (y * fb->width + x) * 4;
//         fb->rgba[offset + 0] = rgb_color.r;  // Still needs atomic or local fb per thread
//     }) | stdexec::then([time_counter = std::move(time_counter), fb = std::move(fb)]() mutable {
//         // Log timing
//         return std::move(*fb);
//     });
// }