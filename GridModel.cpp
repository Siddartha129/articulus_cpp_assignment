#include "GridModel.h"
#include "GridConfig.h"
#include <cstddef>

GridModel::GridModel()
: _size(GridConfig::kPointsPerSide)
, _selectedCount(0)
, _selected(static_cast<size_t>(GridConfig::kPointsPerSide) * GridConfig::kPointsPerSide, 0)
{
}

int GridModel::size() const
{
    return _size;
}

bool GridModel::contains(int column, int row) const
{
    return column >= 0 && column < _size && row >= 0 && row < _size;
}

void GridModel::reset()
{
    _selected.assign(_selected.size(), 0);
    _selectedCount = 0;
}

bool GridModel::isSelected(int column, int row) const
{
    return contains(column, row) && _selected[indexOf(column, row)] != 0;
}

void GridModel::setSelected(int column, int row, bool selected)
{
    if (!contains(column, row)) {
        return;
    }
    unsigned char& cell = _selected[indexOf(column, row)];
    const bool wasSelected = (cell != 0);
    if (wasSelected == selected) {
        return;
    }
    cell = selected ? 1 : 0;
    _selectedCount += selected ? 1 : -1;
}

bool GridModel::toggle(int column, int row)
{
    if (!contains(column, row)) {
        return false;
    }
    const bool newState = !isSelected(column, row);
    setSelected(column, row, newState);
    return newState;
}

int GridModel::selectedCount() const
{
    return _selectedCount;
}

std::vector<Point2D> GridModel::selectedPoints() const
{
    std::vector<Point2D> points;
    points.reserve(static_cast<size_t>(_selectedCount));
    for (int row = 0; row < _size; ++row) {
        for (int column = 0; column < _size; ++column) {
            if (isSelected(column, row)) {
                points.push_back(Point2D(column, row));
            }
        }
    }
    return points;
}

int GridModel::indexOf(int column, int row) const
{
    return row * _size + column;
}
