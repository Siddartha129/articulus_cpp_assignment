#ifndef CircleRasterizer_h
#define CircleRasterizer_h

#include <cstddef>
#include <vector>
#include "GeometryUtils.h"
#include "GridModel.h"

//! Result of rasterizing a circle onto the grid.
struct RasterizedCircle
{
    //! Grid points that best represent the circle, in row-major order, without duplicates.
    std::vector<GridCell> cells;
    //! Smallest distance from the circle centre to a selected point (radius of the inner circle).
    double innerRadius;
    //! Largest distance from the circle centre to a selected point (radius of the outer circle).
    double outerRadius;

    RasterizedCircle() : cells(), innerRadius(0.0), outerRadius(0.0) {}

    //! True when no grid point represents the circle (degenerate or far away circle).
    bool empty() const { return cells.empty(); }
};

//! CircleRasterizer selects the grid points that "nearest represent" a circle.
//!
//! The circle is given in grid space, so its centre is never snapped to a grid point.
//!
//! Definition of "nearest": a circle crosses every grid column (a vertical line through the points
//! of one column) in at most two places. In each crossing we select the grid point of that column
//! that is closest to the crossing. We then do the same for every grid row. The union of the two
//! sets is the rasterization.
//!
//! Why this definition:
//!  - Every selected point lies within half a grid unit of the circle, measured radially
//!    (proof in Documentation/Algorithms.md), so the selection never contains points that
//!    are "just inside" or "just outside" by a large margin.
//!  - Scanning both columns and rows guarantees that there are no gaps where the circle is steep
//!    or flat, so the highlighted points form a closed, 8-connected ring.
//!  - It is not a "points inside the circle" selection and needs no tolerance parameter.
//!  - It runs in O(N) for an N x N grid, instead of the O(N^2) of testing every grid point.
class CircleRasterizer
{
public:
    //! \param gridSize Number of grid points along each side of the grid.
    explicit CircleRasterizer(int gridSize);

    //! Selects the grid points that represent the circle and computes the inner and outer radii.
    //! \param circle   Circle in grid space. Circles with a non-finite or (almost) zero radius
    //!                 are degenerate and produce an empty result.
    RasterizedCircle rasterize(const Circle2D& circle) const;

private:
    //! Marks the points nearest to the crossings of the circle with every grid column
    //! (alongColumns == true) or every grid row (alongColumns == false).
    void markNearestToCrossings(const Circle2D& circle, bool alongColumns,
                                std::vector<unsigned char>& mask) const;

    int _gridSize;
};

#endif // CircleRasterizer_h
