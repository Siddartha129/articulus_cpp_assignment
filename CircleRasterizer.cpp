#include "CircleRasterizer.h"
#include <algorithm>
#include <cmath>

namespace
{
    //! Circles smaller than this (in grid units) are treated as a single point and not rasterized.
    const double kMinRadius = 1e-9;
}

CircleRasterizer::CircleRasterizer(int gridSize)
: _gridSize(gridSize)
{
}

RasterizedCircle CircleRasterizer::rasterize(const Circle2D& circle) const
{
    RasterizedCircle result;
    const bool usable = GeometryUtils::isFinite(circle.center.x)
                     && GeometryUtils::isFinite(circle.center.y)
                     && GeometryUtils::isFinite(circle.radius)
                     && circle.radius > kMinRadius;
    if (!usable) {
        return result;
    }

    // One flag per grid point, so a point found by both scans is only reported once.
    std::vector<unsigned char> mask(static_cast<size_t>(_gridSize) * _gridSize, 0);
    markNearestToCrossings(circle, true, mask);
    markNearestToCrossings(circle, false, mask);

    // Collect the marked points and the distance range they cover in one pass.
    double innerRadius = 0.0;
    double outerRadius = 0.0;
    for (int row = 0; row < _gridSize; ++row) {
        for (int column = 0; column < _gridSize; ++column) {
            if (mask[static_cast<size_t>(row) * _gridSize + column] == 0) {
                continue;
            }
            const double d = GeometryUtils::distance(circle.center, Point2D(column, row));
            if (result.cells.empty()) {
                innerRadius = outerRadius = d;
            } else {
                innerRadius = std::min(innerRadius, d);
                outerRadius = std::max(outerRadius, d);
            }
            result.cells.push_back(GridCell(column, row));
        }
    }
    result.innerRadius = innerRadius;
    result.outerRadius = outerRadius;
    return result;
}

void CircleRasterizer::markNearestToCrossings(const Circle2D& circle, bool alongColumns,
                                              std::vector<unsigned char>& mask) const
{
    // "line" is the index of the column (or row) being scanned. "across" is the other coordinate,
    // along which we look for the crossing. Using these two names lets one loop serve both scans.
    const double lineCentre = alongColumns ? circle.center.x : circle.center.y;
    const double acrossCentre = alongColumns ? circle.center.y : circle.center.x;
    const double radiusSquared = circle.radius * circle.radius;

    for (int line = 0; line < _gridSize; ++line) {
        // The scanned line is at distance "offset" from the centre; it meets the circle only if
        // |offset| <= radius, at two points a half-chord on either side of the centre.
        const double offset = line - lineCentre;
        const double halfChordSquared = radiusSquared - offset * offset;
        // Written as a negated >= so that NaN (from overflowing huge values) is skipped as well.
        if (!(halfChordSquared >= 0.0)) {
            continue;
        }
        const double halfChord = std::sqrt(halfChordSquared);
        for (int side = -1; side <= 1; side += 2) {
            const double crossing = acrossCentre + side * halfChord;
            // Crossings that would round to a position outside the grid have no point to select.
            // Checking in floating point first also keeps the conversion to int safe.
            if (!(crossing >= -0.5 && crossing < _gridSize - 0.5)) {
                continue;
            }
            const int across = GeometryUtils::roundToNearestInt(crossing);
            const int column = alongColumns ? line : across;
            const int row = alongColumns ? across : line;
            mask[static_cast<size_t>(row) * _gridSize + column] = 1;
        }
    }
}
