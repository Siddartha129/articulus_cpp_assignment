#ifndef GeometryUtils_h
#define GeometryUtils_h

//! A point in the plane. The meaning of the coordinates (canvas pixels or grid units) is decided
//! by the code that owns the value; see GridLayout for the conversion between the two spaces.
struct Point2D
{
    double x;
    double y;

    Point2D() : x(0.0), y(0.0) {}
    Point2D(double px, double py) : x(px), y(py) {}
};

//! A circle given by its centre and radius.
struct Circle2D
{
    Point2D center;
    double radius;

    Circle2D() : center(), radius(0.0) {}
    Circle2D(const Point2D& c, double r) : center(c), radius(r) {}
};

//! Small geometric helpers shared by the rasterizer, the fitter and the canvases.
namespace GeometryUtils
{
    //! The constant pi.
    const double kPi = 3.14159265358979323846;

    //! Euclidean distance between two points.
    double distance(const Point2D& a, const Point2D& b);

    //! Rounds to the nearest integer, halves round up. The caller must make sure the value
    //! fits into an int.
    int roundToNearestInt(double value);

    //! True when the value is neither infinite nor NaN.
    bool isFinite(double value);
}

#endif // GeometryUtils_h
