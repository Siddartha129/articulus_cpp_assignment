#ifndef GridConfig_h
#define GridConfig_h

//! Every tunable constant that describes the 20x20 grid lives here, so that no magic number is
//! repeated in the rest of the code base.
namespace GridConfig
{
    //! Number of grid points along each axis (the grid is kPointsPerSide x kPointsPerSide).
    const int kPointsPerSide = 20;

    //! Fraction of the smaller canvas dimension that is left empty on each side of the grid.
    const double kMarginFraction = 0.1;

    //! A mouse click selects a grid point only when it lands closer than this fraction of the
    //! grid spacing to that point. Clicks in the gaps between points select nothing.
    const double kClickRadiusFraction = 0.4;

    //! Lower bound for the grid spacing in pixels. It protects divisions when the window is
    //! minimised and the canvas momentarily has no usable area.
    const double kMinSpacing = 1e-6;
}

#endif // GridConfig_h
