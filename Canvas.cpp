
#include "Canvas.h"
#include "RenderStyle.h"
#include "GeometryUtils.h"
#include <algorithm>
#include <cmath>

std::unique_ptr<Canvas> Canvas::_instance;

namespace
{
    //! Number of line segments used by the integer drawCircle() of the starter code.
    const int kStarterCircleSlices = 72;
    //! Fewest and most line segments drawCircleF() uses for one circle.
    const int kMinCircleSlices = 72;
    const int kMaxCircleSlices = 4096;
    //! Largest distance in pixels between the true circle and its polygon approximation.
    const double kMaxCircleDeviation = 0.25;

    //! Number of line segments needed so that the polygon deviates less than kMaxCircleDeviation
    //! from a circle of the given radius. A chord that spans an angle 2*a lies at most
    //! radius * (1 - cos(a)) from the arc, so we solve that for a.
    int circleSlices(double radius)
    {
        if (!(radius > kMaxCircleDeviation)) {
            return kMinCircleSlices;
        }
        const double halfAngle = std::acos(1.0 - kMaxCircleDeviation / radius);
        const double slices = GeometryUtils::kPi / halfAngle;
        if (!(slices < kMaxCircleSlices)) {
            return kMaxCircleSlices;
        }
        return std::max(kMinCircleSlices, static_cast<int>(std::ceil(slices)));
    }
}

Canvas::Canvas()
: _width(0)
, _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)
{
    cy = _height - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2f(cx + 0.5f, cy + 0.5f);
    glEnd();
}

void Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)
{
    static const GLfloat deltaAngle = static_cast<GLfloat>(2.0 * GeometryUtils::kPi / kStarterCircleSlices);
    cy = _height - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    GLfloat angle = 0.0f;
    for (int i = 0; i < kStarterCircleSlices; ++i, angle += deltaAngle) {
        glVertex2f(cx + 0.5f + radius * std::cos(angle), cy + 0.5f + radius * std::sin(angle));
    }
    glEnd();
}

void Canvas::drawPointF(double cx, double cy, GLubyte red, GLubyte green, GLubyte blue)
{
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2d(cx, _height - cy);
    glEnd();
}

void Canvas::drawCircleF(double cx, double cy, double radius, GLfloat lineWidth,
                         GLubyte red, GLubyte green, GLubyte blue)
{
    if (!GeometryUtils::isFinite(cx) || !GeometryUtils::isFinite(cy)
        || !GeometryUtils::isFinite(radius) || radius <= 0.0) {
        return;
    }
    const int slices = circleSlices(radius);
    const double deltaAngle = 2.0 * GeometryUtils::kPi / slices;
    const double flippedY = _height - cy;
    glLineWidth(lineWidth);
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < slices; ++i) {
        const double angle = i * deltaAngle;
        glVertex2d(cx + radius * std::cos(angle), flippedY + radius * std::sin(angle));
    }
    glEnd();
    glLineWidth(RenderStyle::kThinLine);
}

void Canvas::drawText(GLint x, GLint y, const std::string& text, GLubyte red, GLubyte green, GLubyte blue)
{
    glColor3ub(red, green, blue);
    glRasterPos2i(x, static_cast<GLint>(_height) - y);
    for (std::string::const_iterator character = text.begin(); character != text.end(); ++character) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, static_cast<unsigned char>(*character));
    }
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(GLuint width, GLuint height)
{
    _width = width;
    _height = height;
    glViewport(0, 0, _width, _height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, _width, 0, _height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void Canvas::onMouseMotion(int, int)
{
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

void DisplayFunc()
{
    Canvas::GetInstance().display();
}

void ReshapeFunc(int width, int height)
{
    Canvas::GetInstance().reshape(width, height);
}

void MouseFunc(int button, int state, int x, int y)
{
    Canvas::GetInstance().onMouseButton(button, state, x, y);
}

void MotionFunc(int x, int y)
{
    Canvas::GetInstance().onMouseMotion(x, y);
}

void KeyboardFunc(unsigned char key, int x, int y)
{
    Canvas::GetInstance().onKeyboard(key, x, y);
}

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    static const GLfloat pointSize = 10.0f;
    static const GLfloat backColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    _width = width;
    _height = height;
    glutInitWindowSize(_width, _height);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glPointSize(pointSize);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(RenderStyle::kThinLine);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc);
    Canvas::SetInstance(this);
}
