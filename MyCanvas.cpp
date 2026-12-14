
#include "MyCanvas.h"
#include "GridConfig.h"
#include <cstdio>
#include <cstdlib>
#include <iostream>

namespace
{
    const int kEscapeKey = 27;
    const char* const kHelpText = "Press the left mouse button, drag to set the radius, release to rasterize.   ESC = quit";
    const char* const kStartStatus = "Draw a circle anywhere on the window.";
}

MyCanvas::MyCanvas()
: _grid()
, _layout()
, _rasterizer(GridConfig::kPointsPerSide)
, _interaction(Idle)
, _hasCircle(false)
, _userCircle()
, _hasResult(false)
, _result()
, _status(kStartStatus)
{
}

MyCanvas::~MyCanvas()
{
}

Point2D MyCanvas::mouseToCanvas(int x, int y)
{
    // Mouse events report the index of a pixel; its centre is half a pixel further.
    return Point2D(x + 0.5, y + 0.5);
}

void MyCanvas::updateLayout()
{
    _layout.fitToCanvas(_width, _height);
}

void MyCanvas::display()
{
    updateLayout();
    // Clear the canvas
    clear();
    // Draw in a fixed order: grid first, then the circles on top of it.
    drawGrid();
    if (_hasCircle) {
        // The user circle: thick and blue, both while dragging and after the points are highlighted.
        drawGridCircle(_userCircle, RenderStyle::kThickLine, RenderStyle::kBlue);
    }
    if (_hasResult && !_result.empty()) {
        // Inner and outer circles of the highlighted points: thin and red, same centre as the user circle.
        drawGridCircle(Circle2D(_userCircle.center, _result.innerRadius), RenderStyle::kThinLine, RenderStyle::kRed);
        drawGridCircle(Circle2D(_userCircle.center, _result.outerRadius), RenderStyle::kThinLine, RenderStyle::kRed);
    }
    drawMessages();
    // Make changes appear on screen
    swapBuffers();
}

void MyCanvas::drawGrid()
{
    for (int row = 0; row < _grid.size(); ++row) {
        for (int column = 0; column < _grid.size(); ++column) {
            const Point2D position = _layout.gridToCanvas(Point2D(column, row));
            const RenderStyle::Rgb& color = _grid.isSelected(column, row) ? RenderStyle::kBlue : RenderStyle::kGray;
            drawPointF(position.x, position.y, color.red, color.green, color.blue);
        }
    }
}

void MyCanvas::drawGridCircle(const Circle2D& circle, float lineWidth, const RenderStyle::Rgb& color)
{
    const Point2D centre = _layout.gridToCanvas(circle.center);
    drawCircleF(centre.x, centre.y, circle.radius * _layout.spacing(), lineWidth,
                color.red, color.green, color.blue);
}

void MyCanvas::drawMessages()
{
    const RenderStyle::Rgb& color = RenderStyle::kText;
    drawText(RenderStyle::kTextMargin, RenderStyle::kTextBaseline, kHelpText, color.red, color.green, color.blue);
    drawText(RenderStyle::kTextMargin, static_cast<GLint>(_height) - RenderStyle::kTextBaseline / 2, _status,
             color.red, color.green, color.blue);
}

void MyCanvas::beginCircle(const Point2D& canvasPosition)
{
    // A new circle starts from the original state: no highlighted points, no circles.
    _grid.reset();
    _result = RasterizedCircle();
    _hasResult = false;
    // The centre is the exact mouse position. It is converted to grid space but never snapped to a grid point.
    _userCircle = Circle2D(_layout.canvasToGrid(canvasPosition), 0.0);
    _hasCircle = true;
    _interaction = Dragging;
    _status = "Drag to set the radius...";
}

void MyCanvas::dragCircle(const Point2D& canvasPosition)
{
    // The radius is the distance between the centre and the mouse, kept as a floating-point number.
    _userCircle.radius = GeometryUtils::distance(_userCircle.center, _layout.canvasToGrid(canvasPosition));
}

void MyCanvas::endCircle(const Point2D& canvasPosition)
{
    dragCircle(canvasPosition);
    _interaction = Idle;

    // Find the grid points that represent the circle and highlight them.
    _result = _rasterizer.rasterize(_userCircle);
    _hasResult = true;
    for (size_t i = 0; i < _result.cells.size(); ++i) {
        _grid.setSelected(_result.cells[i].column, _result.cells[i].row, true);
    }

    char message[160];
    if (_result.empty()) {
        std::snprintf(message, sizeof(message),
                      "No grid point represents this circle (radius %.2f grid units). Draw another circle.",
                      _userCircle.radius);
    } else {
        std::snprintf(message, sizeof(message),
                      "%d points highlighted.  Radius (grid units): original %.2f, inner %.2f, outer %.2f",
                      static_cast<int>(_result.cells.size()), _userCircle.radius,
                      _result.innerRadius, _result.outerRadius);
    }
    _status = message;
    std::cout << _status << std::endl;
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    updateLayout();
    // Process mouse button events.
    switch (button) {
    case GLUT_LEFT_BUTTON:
        if (state == GLUT_DOWN) {
            beginCircle(mouseToCanvas(x, y));
        } else if (state == GLUT_UP && _interaction == Dragging) {
            endCircle(mouseToCanvas(x, y));
        }
        break;
    default:
        break;
    }
    refresh();
}

void MyCanvas::onMouseMotion(int x, int y)
{
    if (_interaction != Dragging) {
        return;
    }
    updateLayout();
    dragCircle(mouseToCanvas(x, y));
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key, int, int)
{
    // Process keyboard events.
    switch (key) {
    case kEscapeKey:
        std::exit(0);
        break;
    default:
        break;
    }
    refresh();
}
