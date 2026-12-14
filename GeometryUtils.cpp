#include "GeometryUtils.h"
#include <cmath>

namespace GeometryUtils
{
    double distance(const Point2D& a, const Point2D& b)
    {
        const double dx = a.x - b.x;
        const double dy = a.y - b.y;
        return std::sqrt(dx * dx + dy * dy);
    }

    int roundToNearestInt(double value)
    {
        return static_cast<int>(std::floor(value + 0.5));
    }

    bool isFinite(double value)
    {
        // value - value is 0 for every finite number and NaN for infinities and NaN.
        return value - value == 0.0;
    }
}
