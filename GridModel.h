#ifndef GridModel_h
#define GridModel_h

#include <vector>
#include "GeometryUtils.h"

//! Logical position of a grid point: column 0..N-1 (left to right), row 0..N-1 (top to bottom).
struct GridCell
{
    int column;
    int row;

    GridCell() : column(0), row(0) {}
    GridCell(int c, int r) : column(c), row(r) {}
};

//! GridModel stores the selection state of the 20x20 grid of points. Unselected points are drawn
//! gray and selected points blue. The model knows nothing about pixels: it only works in the
//! logical grid space, where the point in column c and row r sits at coordinates (c, r).
class GridModel
{
public:
    //! Creates a grid with every point unselected.
    GridModel();

    //! Number of points along each side of the grid.
    int size() const;

    //! True when (column, row) is a valid grid position.
    bool contains(int column, int row) const;

    //! Returns the grid to its original state, with every point unselected.
    void reset();

    //! True when the point is selected. Positions outside the grid are never selected.
    bool isSelected(int column, int row) const;

    //! Sets the selection state of a point. Positions outside the grid are ignored.
    void setSelected(int column, int row, bool selected);

    //! Flips the selection state of a point and returns the new state.
    //! Positions outside the grid are ignored and reported as unselected.
    bool toggle(int column, int row);

    //! Number of currently selected points.
    int selectedCount() const;

    //! Logical coordinates of all selected points, in row-major order.
    std::vector<Point2D> selectedPoints() const;

private:
    int indexOf(int column, int row) const;

    int _size;
    int _selectedCount;
    std::vector<unsigned char> _selected;
};

#endif // GridModel_h
