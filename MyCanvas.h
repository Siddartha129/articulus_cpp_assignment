#ifndef MyCanvas_h
#define MyCanvas_h

#include <string>
#include "Canvas.h"
#include "CircleRasterizer.h"
#include "GeometryUtils.h"
#include "GridLayout.h"
#include "GridModel.h"
#include "RenderStyle.h"

//! Problem 1: the user drags a circle over a 20x20 grid of points. When the mouse button is
//! released the grid points that best represent the circle are highlighted, together with the
//! original circle and the inner and outer circles of the highlighted points.
//!
//! This class only handles input, application state and drawing. The geometry is done by
//! CircleRasterizer in grid space; GridLayout converts between canvas and grid space.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;

private:
    //! What the user is currently doing.
    enum Interaction
    {
        Idle,           //!< Waiting for a mouse press.
        Dragging        //!< The left button is down and the radius follows the mouse.
    };

    //! Converts mouse coordinates (integer pixel indices) to canvas space (the centre of that pixel).
    static Point2D mouseToCanvas(int x, int y);
    //! Adapts the grid layout to the current window size.
    void updateLayout();
    //! Starts a new circle at the mouse position and returns the grid to its original state.
    void beginCircle(const Point2D& canvasPosition);
    //! Sets the radius of the circle being dragged from the mouse position.
    void dragCircle(const Point2D& canvasPosition);
    //! Finishes the circle: rasterizes it and highlights the nearest grid points.
    void endCircle(const Point2D& canvasPosition);
    //! Draws all grid points in their current colour.
    void drawGrid();
    //! Draws a circle given in grid space.
    void drawGridCircle(const Circle2D& circle, float lineWidth, const RenderStyle::Rgb& color);
    //! Draws the help line and the status line.
    void drawMessages();

    GridModel _grid;                //!< Selection state of the 400 points.
    GridLayout _layout;             //!< Canvas <-> grid conversion for the current window size.
    CircleRasterizer _rasterizer;   //!< Chooses the grid points that represent a circle.
    Interaction _interaction;
    bool _hasCircle;                //!< True while the user circle exists (dragging or finished).
    Circle2D _userCircle;           //!< The circle drawn by the user, in grid space (centre not snapped).
    bool _hasResult;                //!< True after a drag finished.
    RasterizedCircle _result;       //!< Highlighted points and inner/outer radii, in grid space.
    std::string _status;            //!< Message shown in the status line.
};

#endif // MyCanvas_h
