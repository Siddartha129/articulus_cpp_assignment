#include "GridLayout.h"
#include "GridConfig.h"
#include <algorithm>

GridLayout::GridLayout()
: _originX(0.0)
, _originY(0.0)
, _spacing(GridConfig::kMinSpacing)
{
}

void GridLayout::fitToCanvas(double canvasWidth, double canvasHeight)
{
    const double smallerSide = std::min(canvasWidth, canvasHeight);
    const double gridSide = smallerSide * (1.0 - 2.0 * GridConfig::kMarginFraction);
    const double intervals = static_cast<double>(GridConfig::kPointsPerSide - 1);
    _spacing = std::max(gridSide / intervals, GridConfig::kMinSpacing);
    // Centre the grid: the margin on each side is whatever the grid does not use.
    const double usedSide = _spacing * intervals;
    _originX = (canvasWidth - usedSide) * 0.5;
    _originY = (canvasHeight - usedSide) * 0.5;
}

double GridLayout::spacing() const
{
    return _spacing;
}

Point2D GridLayout::gridToCanvas(const Point2D& gridPosition) const
{
    return Point2D(_originX + gridPosition.x * _spacing, _originY + gridPosition.y * _spacing);
}

Point2D GridLayout::canvasToGrid(const Point2D& canvasPosition) const
{
    return Point2D((canvasPosition.x - _originX) / _spacing, (canvasPosition.y - _originY) / _spacing);
}

bool GridLayout::findGridCell(const Point2D& canvasPosition, GridCell& cell) const
{
    const Point2D grid = canvasToGrid(canvasPosition);
    const int last = GridConfig::kPointsPerSide - 1;
    // Reject clicks that are clearly outside before converting to int (avoids overflow).
    if (grid.x < -1.0 || grid.x > last + 1.0 || grid.y < -1.0 || grid.y > last + 1.0) {
        return false;
    }
    const int column = GeometryUtils::roundToNearestInt(grid.x);
    const int row = GeometryUtils::roundToNearestInt(grid.y);
    if (column < 0 || column > last || row < 0 || row > last) {
        return false;
    }
    // Distance from the click to the candidate point, measured in grid units.
    const double dx = grid.x - column;
    const double dy = grid.y - row;
    const double limit = GridConfig::kClickRadiusFraction;
    if (dx * dx + dy * dy > limit * limit) {
        return false;
    }
    cell = GridCell(column, row);
    return true;
}
