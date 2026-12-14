#ifndef RenderStyle_h
#define RenderStyle_h

//! Colours and pen widths used by both applications. Kept free of any OpenGL types so that the
//! constants can be shared with code that does not depend on GLUT.
namespace RenderStyle
{
    //! A simple 8-bit RGB colour.
    struct Rgb
    {
        unsigned char red;
        unsigned char green;
        unsigned char blue;
    };

    //! Colour of an unselected grid point.
    const Rgb kGray = { 127, 127, 127 };
    //! Colour of a selected grid point and of the user-drawn circle.
    const Rgb kBlue = { 0, 0, 255 };
    //! Colour of the inner/outer circles and of the best-fit circle.
    const Rgb kRed = { 220, 0, 0 };
    //! Colour of the on-screen help and status text.
    const Rgb kText = { 40, 40, 40 };

    //! Width in pixels of a thin pen.
    const float kThinLine = 1.3f;
    //! Width in pixels of a thick pen.
    const float kThickLine = 3.5f;

    //! Horizontal distance of the status text from the left canvas border, in pixels.
    const int kTextMargin = 10;
    //! Vertical distance between the text baseline and the top/bottom border, in pixels.
    const int kTextBaseline = 20;
}

#endif // RenderStyle_h
