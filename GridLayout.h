#ifndef GridLayout_h
#define GridLayout_h

#include "GeometryUtils.h"
#include "GridModel.h"

//! GridLayout keeps the two coordinate spaces of the application apart and converts between them.
//!
//!  - Canvas space: continuous pixel coordinates, origin in the upper left corner, X pointing
//!    right and Y pointing down (the convention of the Canvas class and of the mouse events).
//!  - Grid space:   logical coordinates in which the grid point of column c and row r sits at
//!    exactly (c, r). One unit is the distance between two neighbouring grid points.
//!
//! The layout centres the grid in the canvas with a margin and uses the same scale on both axes,
//! so the conversion is a uniform scaling plus a translation. Distances measured in grid space
//! therefore keep their meaning (a circle in grid space is a circle on screen).
class GridLayout
{
public:
    //! Creates a layout for an empty canvas; call fitToCanvas() before using it.
    GridLayout();

    //! Recomputes origin and spacing for a canvas of the given size in pixels.
    //! Must be called again whenever the window is resized.
    void fitToCanvas(double canvasWidth, double canvasHeight);

    //! Distance in pixels between two neighbouring grid points.
    double spacing() const;

    //! Converts a position in grid space to canvas space.
    Point2D gridToCanvas(const Point2D& gridPosition) const;

    //! Converts a position in canvas space to grid space. The result is not snapped to a grid point.
    Point2D canvasToGrid(const Point2D& canvasPosition) const;

    //! Finds the grid point under a canvas position. Runs in constant time because the grid is regular:
    //! the nearest point is found by rounding instead of scanning all points.
    //! \param canvasPosition   Position in canvas space, for example a mouse click.
    //! \param cell             Receives the grid point when the function returns true.
    //! \return                 False when the position is not close enough to any grid point.
    bool findGridCell(const Point2D& canvasPosition, GridCell& cell) const;

private:
    double _originX;    //!< Canvas X coordinate of grid column 0.
    double _originY;    //!< Canvas Y coordinate of grid row 0.
    double _spacing;    //!< Pixels per grid unit.
};

#endif // GridLayout_h
