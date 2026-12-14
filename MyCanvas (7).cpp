
#include "MyCanvas.h"
#include <cstdio>
#include <cstdlib>
#include <iostream>

namespace
{
    const int kEscapeKey = 27;
    const char* const kHelpText = "Click points to select / deselect.   G = fit circle   C = clear   ESC = quit";
    const char* const kStartStatus = "Select at least 3 points, then press G.";
}

MyCanvas::MyCanvas()
: _grid()
, _layout()
, _fitter()
, _hasFit(false)
, _fittedCircle()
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
    // Draw in a fixed order: grid first, then the fitted circle on top of it.
    drawGrid();
    drawFittedCircle();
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

void MyCanvas::drawFittedCircle()
{
    if (!_hasFit) {
        return;
    }
    const Point2D centre = _layout.gridToCanvas(_fittedCircle.center);
    const RenderStyle::Rgb& color = RenderStyle::kRed;
    drawCircleF(centre.x, centre.y, _fittedCircle.radius * _layout.spacing(), RenderStyle::kThickLine,
                color.red, color.green, color.blue);
}

void MyCanvas::drawMessages()
{
    const RenderStyle::Rgb& color = RenderStyle::kText;
    drawText(RenderStyle::kTextMargin, RenderStyle::kTextBaseline, kHelpText, color.red, color.green, color.blue);
    drawText(RenderStyle::kTextMargin, static_cast<GLint>(_height) - RenderStyle::kTextBaseline / 2, _status,
             color.red, color.green, color.blue);
}

void MyCanvas::togglePointAt(const Point2D& canvasPosition)
{
    GridCell cell;
    if (!_layout.findGridCell(canvasPosition, cell)) {
        return;     // The click was not close enough to any grid point.
    }
    _grid.toggle(cell.column, cell.row);
    // The old circle no longer belongs to the selection, so it is removed until G is pressed again.
    _hasFit = false;
    char message[96];
    std::snprintf(message, sizeof(message), "%d point(s) selected. Press G to fit a circle.", _grid.selectedCount());
    _status = message;
}

void MyCanvas::fitCircle()
{
    const CircleFitResult result = _fitter.fit(_grid.selectedPoints());
    if (!result.ok()) {
        // Show the reason instead of an invalid circle.
        _hasFit = false;
        _status = CircleFitter::describe(result.status);
        std::cout << _status << std::endl;
        return;
    }
    _fittedCircle = result.circle;
    _hasFit = true;
    char message[160];
    std::snprintf(message, sizeof(message),
                  "Best-fit circle: centre (%.2f, %.2f), radius %.2f, rms error %.3f (grid units)",
                  result.circle.center.x, result.circle.center.y, result.circle.radius, result.rmsError);
    _status = message;
    std::cout << _status << std::endl;
}

void MyCanvas::clearAll()
{
    _grid.reset();
    _hasFit = false;
    _status = kStartStatus;
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    updateLayout();
    // Process mouse button events. A point is toggled once per click, when the button goes down.
    switch (button) {
    case GLUT_LEFT_BUTTON:
        if (state == GLUT_DOWN) {
            togglePointAt(mouseToCanvas(x, y));
        }
        break;
    default:
        break;
    }
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key, int, int)
{
    // Process keyboard events. Both letter cases work, so Caps Lock does not matter.
    switch (key) {
    case 'g':
    case 'G':
        fitCircle();
        break;
    case 'c':
    case 'C':
        clearAll();
        break;
    case kEscapeKey:
        std::exit(0);
        break;
    default:
        break;
    }
    refresh();
}
