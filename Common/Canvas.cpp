
#include "Canvas.h"
#include <algorithm>
#include <cmath>
#include <initializer_list>

std::unique_ptr<Canvas> Canvas::_instance;

namespace
{
    //! Default diameter of points drawn with the integer drawPoint() overload (pixels).
    constexpr GLfloat kDefaultPointSize = 10.0f;
    //! Default pen width of circles drawn with the integer drawCircle() overload (pixels).
    constexpr GLfloat kDefaultLineWidth = 1.3f;
    //! Offset from a pixel's corner to its center.
    constexpr GLfloat kPixelCenter = 0.5f;
    //! Circles are approximated by polygons with edges no longer than this (pixels)...
    constexpr GLfloat kMaxCircleSegmentLength = 3.0f;
    //! ...using at least this many and at most this many edges.
    constexpr int kMinCircleSegments = 72;
    constexpr int kMaxCircleSegments = 1440;
    //! Pens wider than this are drawn as filled rings; GL_LINE_SMOOTH wide lines are capped at
    //! a small, driver-dependent width on many OpenGL implementations.
    constexpr GLfloat kMaxNativeLineWidth = 1.5f;
    //! Width of the anti-aliasing outline drawn around filled rings (pixels).
    constexpr GLfloat kRingOutlineWidth = 1.0f;
    constexpr double kTwoPi = 6.283185307179586476925;
    //! Font used for drawText().
    void* const kTextFont = GLUT_BITMAP_HELVETICA_12;
    //! Window background color (RGBA).
    constexpr GLfloat kBackgroundColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };

    int circleSegmentCount(GLfloat radius)
    {
        const double circumference = kTwoPi * radius;
        const int segments = static_cast<int>(std::ceil(circumference / kMaxCircleSegmentLength));
        return std::min(std::max(segments, kMinCircleSegments), kMaxCircleSegments);
    }

    //! Emit the vertices of a circle polygon (inside a glBegin/glEnd pair).
    void emitCircleVertices(GLfloat cx, GLfloat glCy, GLfloat radius, int segments)
    {
        for (int i = 0; i < segments; ++i) {
            const double angle = kTwoPi * i / segments;
            glVertex2d(cx + radius * std::cos(angle), glCy + radius * std::sin(angle));
        }
    }

    void DisplayFunc()
    {
        Canvas::GetInstance().display();
    }

    void ReshapeFunc(int width, int height)
    {
        Canvas::GetInstance().reshape(static_cast<GLuint>(std::max(width, 0)),
                                      static_cast<GLuint>(std::max(height, 0)));
    }

    void MouseFunc(int button, int state, int x, int y)
    {
        Canvas::GetInstance().onMouseButton(button, state, x, y);
    }

    void MotionFunc(int x, int y)
    {
        Canvas::GetInstance().onMouseMove(x, y);
    }

    void KeyboardFunc(unsigned char key, int x, int y)
    {
        Canvas::GetInstance().onKeyboard(key, x, y);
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

void Canvas::onMouseMove(int /*x*/, int /*y*/)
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

GLfloat Canvas::toGlY(GLfloat canvasY) const
{
    return static_cast<GLfloat>(_height) - canvasY;
}

void Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)
{
    drawPoint(static_cast<GLfloat>(cx) + kPixelCenter, static_cast<GLfloat>(cy) + kPixelCenter,
              Color{ red, green, blue }, kDefaultPointSize);
}

void Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)
{
    drawCircle(static_cast<GLfloat>(cx) + kPixelCenter, static_cast<GLfloat>(cy) + kPixelCenter,
               static_cast<GLfloat>(radius), Color{ red, green, blue }, kDefaultLineWidth);
}

void Canvas::drawPoint(GLfloat cx, GLfloat cy, const Color& color, GLfloat diameter)
{
    glPointSize(diameter);
    glColor3ub(color.red, color.green, color.blue);
    glBegin(GL_POINTS);
    glVertex2f(cx, toGlY(cy));
    glEnd();
}

void Canvas::drawCircle(GLfloat cx, GLfloat cy, GLfloat radius, const Color& color, GLfloat penWidth)
{
    if (!(radius > 0.0f) || !(penWidth > 0.0f)) {
        return;
    }
    const GLfloat glCy = toGlY(cy);
    glColor3ub(color.red, color.green, color.blue);

    if (penWidth <= kMaxNativeLineWidth) {
        const int segments = circleSegmentCount(radius);
        glLineWidth(penWidth);
        glBegin(GL_LINE_LOOP);
        emitCircleVertices(cx, glCy, radius, segments);
        glEnd();
        return;
    }

    // Wide pen: fill the ring between the inner and outer edge, then outline both edges with
    // smooth lines for anti-aliasing.
    const GLfloat innerRadius = std::max(radius - penWidth / 2.0f, 0.0f);
    const GLfloat outerRadius = radius + penWidth / 2.0f;
    const int segments = circleSegmentCount(outerRadius);
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= segments; ++i) {
        const double angle = kTwoPi * i / segments;
        const double c = std::cos(angle);
        const double s = std::sin(angle);
        glVertex2d(cx + innerRadius * c, glCy + innerRadius * s);
        glVertex2d(cx + outerRadius * c, glCy + outerRadius * s);
    }
    glEnd();
    glLineWidth(kRingOutlineWidth);
    for (GLfloat edgeRadius : { innerRadius, outerRadius }) {
        if (edgeRadius > 0.0f) {
            glBegin(GL_LINE_LOOP);
            emitCircleVertices(cx, glCy, edgeRadius, segments);
            glEnd();
        }
    }
}

void Canvas::drawText(GLfloat x, GLfloat y, const std::string& text, const Color& color)
{
    // The raster color is latched by glRasterPos, so the color must be set first.
    glColor3ub(color.red, color.green, color.blue);
    glRasterPos2f(x, toGlY(y));
    for (char character : text) {
        glutBitmapCharacter(kTextFont, static_cast<unsigned char>(character));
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
    glViewport(0, 0, static_cast<GLsizei>(_width), static_cast<GLsizei>(_height));
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, _width, 0, _height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    _width = width;
    _height = height;
    glutInitWindowSize(static_cast<int>(_width), static_cast<int>(_height));
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(kBackgroundColor[0], kBackgroundColor[1], kBackgroundColor[2], kBackgroundColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glPointSize(kDefaultPointSize);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(kDefaultLineWidth);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc);
    Canvas::SetInstance(this);
}
