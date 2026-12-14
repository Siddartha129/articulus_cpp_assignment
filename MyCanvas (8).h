#ifndef MyCanvas_h
#define MyCanvas_h

#include <string>
#include "Canvas.h"
#include "CircleFitter.h"
#include "GeometryUtils.h"
#include "GridLayout.h"
#include "GridModel.h"
#include "RenderStyle.h"

//! Problem 2: the user clicks grid points to select (blue) and deselect (gray) them. Pressing G
//! computes and draws the circle that best fits the selected points; pressing C returns the grid
//! to its original state.
//!
//! This class only handles input, application state and drawing. The mathematics is done by
//! CircleFitter in grid space; GridLayout converts between canvas and grid space.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

private:
    //! Converts mouse coordinates (integer pixel indices) to canvas space (the centre of that pixel).
    static Point2D mouseToCanvas(int x, int y);
    //! Adapts the grid layout to the current window size.
    void updateLayout();
    //! Toggles the grid point under the mouse, if there is one.
    void togglePointAt(const Point2D& canvasPosition);
    //! Fits a circle to the selected points and shows it, or explains why that is not possible.
    void fitCircle();
    //! Returns the grid to its original state and removes the fitted circle.
    void clearAll();
    //! Draws all grid points in their current colour.
    void drawGrid();
    //! Draws the fitted circle, if any.
    void drawFittedCircle();
    //! Draws the help line and the status line.
    void drawMessages();

    GridModel _grid;                //!< Selection state of the 400 points.
    GridLayout _layout;             //!< Canvas <-> grid conversion for the current window size.
    CircleFitter _fitter;           //!< Computes the best-fit circle.
    bool _hasFit;                   //!< True while a fitted circle is shown.
    Circle2D _fittedCircle;         //!< The fitted circle, in grid space.
    std::string _status;            //!< Message shown in the status line.
};

#endif // MyCanvas_h
