#include "view/bench_places.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>

namespace bw {

namespace {

constexpr float kKeyboardTop = kBenchMargin + kTvFirstWidth * kTvAspect + kBenchMargin;

float Distance(Extent a, Extent b) {
    return std::abs(a.width - b.width) + std::abs(a.height - b.height);
}

}  // namespace

Place DefaultPlace(BenchObject object, Extent bench) {
    const float m = kBenchMargin;
    const float w = bench.width, h = bench.height;
    switch (object) {
    case BenchObject::Tv:
        return {w - m, m, 1, 0};
    case BenchObject::Keyboard:
        return {w - m - kViewLane, kKeyboardTop, 1, 0};
    case BenchObject::Knob:
        return {m, m, 0, 0};
    case BenchObject::Analyzer:
        return {m, h - m, 0, 1};
    case BenchObject::Scope:
        return {w / 2, h - m, 0.5f, 1};
    case BenchObject::Manual:
        return {m, m + kKnobBox.height + m, 0, 0};
    case BenchObject::Brief:
        return {w / 2, m, 0.5f, 0};
    case BenchObject::Debug:
        return {w / 2, h - m, 0.5f, 1};
    }
    return {};
}

Extent FirstSize(BenchObject object, Extent bench, float aspect, int count) {
    switch (object) {
    case BenchObject::Tv:
        return {kTvFirstWidth, kTvFirstWidth * kTvAspect};
    case BenchObject::Knob:
        return {kKnobBox.width * static_cast<float>(count), kKnobBox.height};
    case BenchObject::Keyboard: {
        const float room = bench.height - kKeyboardTop - kBenchMargin;
        const float width = std::min(
            {kKeyboardFirstWidth, room / aspect, bench.width - 2 * kBenchMargin - kViewLane});
        return {width, width * aspect};
    }
    case BenchObject::Manual:
        return {600, 500};
    case BenchObject::Brief:
        return {340, 120};
    case BenchObject::Debug:
        return {420, 140};
    default:
        assert(false && "an instrument: NormalSize");
        return {};
    }
}

Extent NormalSize(BenchObject instrument) {
    switch (instrument) {
    case BenchObject::Analyzer:
        return {940, 520};
    case BenchObject::Scope:
        return {680, 520};
    default:
        assert(false && "not an instrument");
        return {};
    }
}

Extent MinimalSize(BenchObject instrument) {
    switch (instrument) {
    case BenchObject::Analyzer:
        return {620, 340};  // P8i: the strip of keys, the plates and some lanes
    case BenchObject::Scope:
        return {620, 400};  // P8h: the strip's 44 px keys
    default:
        assert(false && "not an instrument");
        return {};
    }
}

Extent NextPreset(Extent current, Extent minimal, Extent normal) {
    return Distance(current, minimal) > Distance(current, normal) ? minimal : normal;
}

Extent NextPreset(Extent current, Extent minimal, Extent normal, Extent full) {
    const std::array presets{minimal, normal, full};
    std::size_t nearest = 0;
    for (std::size_t i = 1; i < presets.size(); ++i) {
        if (Distance(current, presets[i]) < Distance(current, presets[nearest])) {
            nearest = i;
        }
    }
    return presets[(nearest + 1) % presets.size()];
}

Extent FillBench(Extent bench, std::optional<float> aspect) {
    if (!aspect) {
        return bench;
    }
    const float width = std::min(bench.width, bench.height / *aspect);
    return {width, width * *aspect};
}

bool LeavesBench(BenchObject object) {
    return object != BenchObject::Brief && object != BenchObject::Debug;
}

std::vector<Area> SideBySide(std::span<const Area> objects, std::span<const Area> already,
                             Area main, std::span<const Area> displays) {
    std::vector<Area> taken(already.begin(), already.end());  // grows with each one placed
    std::vector<Area> byX(displays.begin(), displays.end());
    std::ranges::sort(byX, {}, &Area::x);
    const auto fit = [](float y, float h, const Area& d) {
        return std::clamp(y, d.y, d.y + d.height - h);
    };
    // Whether [x, x + w) crosses a window taken (by x alone: a column is kept clear).
    const auto crossing = [&](float x, float w) {
        return std::ranges::find_if(
            taken, [&](const Area& a) { return a.x < x + w && x < a.x + a.width; });
    };
    std::vector<Area> placed;
    for (const Area& o : objects) {
        std::optional<Area> at;
        float x = main.x + main.width + kBenchMargin;  // right of the main window, outward
        for (const Area& d : byX) {
            if (at || d.x + d.width <= x) {
                continue;
            }
            x = std::max(x, d.x);
            for (auto hit = crossing(x, o.width); hit != taken.end(); hit = crossing(x, o.width)) {
                x = hit->x + hit->width + kBenchMargin;
            }
            if (x + o.width <= d.x + d.width && o.height <= d.height) {
                at = Area{x, fit(o.y, o.height, d), o.width, o.height};
            }
        }
        float right = main.x - kBenchMargin;  // else left of it, outward: its right edge
        for (auto d = byX.rbegin(); !at && d != byX.rend(); ++d) {
            if (d->x >= right) {
                continue;
            }
            right = std::min(right, d->x + d->width);
            for (auto hit = crossing(right - o.width, o.width); hit != taken.end();
                 hit = crossing(right - o.width, o.width)) {
                right = hit->x - kBenchMargin;
            }
            if (right - o.width >= d->x && o.height <= d->height) {
                at = Area{right - o.width, fit(o.y, o.height, *d), o.width, o.height};
            }
        }
        if (at) {
            taken.push_back(*at);
        }
        placed.push_back(at.value_or(o));
    }
    return placed;
}

Area OnADisplay(Area place, std::span<const Area> displays) {
    if (displays.empty()) {
        return place;
    }
    const auto overlap = [&](const Area& d) {
        const float w = std::min(place.x + place.width, d.x + d.width) - std::max(place.x, d.x);
        const float h = std::min(place.y + place.height, d.y + d.height) - std::max(place.y, d.y);
        return w > 0 && h > 0 ? w * h : 0.0f;
    };
    const auto centreDistance = [&](const Area& d) {
        const float dx = (d.x + d.width / 2) - (place.x + place.width / 2);
        const float dy = (d.y + d.height / 2) - (place.y + place.height / 2);
        return dx * dx + dy * dy;
    };
    const Area* best = &displays.front();
    for (const Area& d : displays) {
        if (overlap(d) > overlap(*best) || (overlap(d) == overlap(*best) && overlap(d) == 0 &&
                                            centreDistance(d) < centreDistance(*best))) {
            best = &d;
        }
    }
    const Area& d = *best;
    const float scale = std::min({1.0f, d.width / place.width, d.height / place.height});
    const float w = place.width * scale, h = place.height * scale;
    return {std::clamp(place.x, d.x, d.x + d.width - w),
            std::clamp(place.y, d.y, d.y + d.height - h), w, h};
}

Extent FitBench(Extent size, Extent bench) {
    const float scale = std::min({1.0f, bench.width / size.width, bench.height / size.height});
    return {size.width * scale, size.height * scale};
}

Place ReturnPlace(Place offset, Extent size, Extent bench) {
    const auto along = [](float at, float length, float room) {
        if (length > room - 2 * kBenchMargin) {
            return (room - length) / 2;
        }
        return std::clamp(at, kBenchMargin, room - kBenchMargin - length);
    };
    return {along(offset.x, size.width, bench.width), along(offset.y, size.height, bench.height), 0,
            0};
}

}  // namespace bw
