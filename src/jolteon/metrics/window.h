#pragma once

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>

namespace jolteon::metrics
{
    struct CurvePoint
    {
        double along{};
        double value{};
    };

    template <typename Better>
    [[nodiscard]] std::optional<double> best_window(std::span<const CurvePoint> curve, double span,
                                                    Better better)
    {
        std::optional<double> best{};
        if(!(span > 0.0))
        {
            return best;
        }
        std::size_t end{0};
        for(std::size_t start{0}; start < curve.size(); ++start)
        {
            const double target = curve[start].along + span;
            end = std::max(end, start + 1);
            while(end < curve.size() && curve[end].along < target)
            {
                ++end;
            }
            if(end == curve.size())
            {
                break;
            }
            const CurvePoint & before = curve[end - 1];
            const CurvePoint & after = curve[end];
            const double fraction = (target - before.along) / (after.along - before.along);
            const double reached = before.value + ((after.value - before.value) * fraction);
            const double gained = reached - curve[start].value;
            if(!best.has_value() || better(gained, *best))
            {
                best = gained;
            }
        }
        return best;
    }
}
