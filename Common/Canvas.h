#ifndef Canvas_h
#define Canvas_h

#include <string>
#include <memory>
// <cstdlib> must precede glut.h: glut.h re-declares exit(), which modern MSVC rejects (C2381)
// if the C runtime's noreturn declaration is seen afterwards.
#include <cstdlib>
#include "glut.h"

//! An RGB color with 8-bit components.
struct Color
{
    GLubyte red;
    GLubyte green;
    GLubyte blue;
};

//! Canvas represents a 2D window with built-in support for drawing points and circles, as well as
//! receiving and processing window refresh, window resize, mouse input, and keyboard input events.
//! The canvas coordinate system origin is located in the upper left hand corner with the X axis
//! pointing right and the Y axis pointing down.
//!
//! Extensions to the original starter class:
//! - Mouse motion (drag) events via onMouseMove().
//! - Floating-point drawing primitives with configurable point size and pen width, so geometry
//!   is never forced onto integer pixels.
//! - Text rendering for status messages.
//! - The integer primitives address pixel centers exactly (the starter version drew one pixel
//!   off vertically). In the floating-point API the center of pixel (px, py) is (px+0.5, py+0.5).
class Canvas
{
public:
    //! Default destructor.
    virtual ~Canvas();
    //! Create a canvas of a specific initial size displaying the given text string in the title bar.
    //! The canvas takes ownership of itself as the singleton instance (it must be heap allocated).
    //! \param width    Initial canvas width in pixels.
    //! \param height   Initial canvas height in pixels.
    //! \param title    Canvas title string.
    void create(GLuint width, GLuint height, const std::string& title);
    //! Receive window resize events.
    //! \param width    New window width in pixels.
    //! \param height   New window height in pixels.
    void reshape(GLuint width, GLuint height);
    //! Receive a window refresh event and redraw the entire canvas.
    virtual void display() = 0;
    //! Receive and process keyboard input events.
    //! \param key      Keyboard character.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onKeyboard(unsigned char key, int x, int y) = 0;
    //! Receive and process mouse input events.
    //! \param button   Which mouse button the event is generated for,
    //!                 one of GLUT_LEFT_BUTTON, GLUT_MIDDLE_BUTTON, or GLUT_RIGHT_BUTTON.
    //! \param state    Mouse button state, one of GLUT_UP or GLUT_DOWN.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseButton(int button, int state, int x, int y) = 0;
    //! Receive mouse motion events while a mouse button is held down (dragging).
    //! The default implementation ignores them.
    //! \param x        Mouse X coordinate in pixels (may lie outside the window while dragging).
    //! \param y        Mouse Y coordinate in pixels (may lie outside the window while dragging).
    virtual void onMouseMove(int x, int y);
    //! Access the singleton canvas instance.
    static Canvas& GetInstance();
protected:
    //! Default constructor, protected for singleton object.
    Canvas();
    //! Disable copy constructor for singleton object.
    Canvas(const Canvas&) = delete;
    //! Disable assignment operator for singleton object.
    Canvas& operator=(const Canvas&) = delete;
    //! Trigger a window refresh event to redraw the canvas.
    void refresh();
    //! Clear the canvas to the background color.
    void clear();
    //! Show the canvas on the screen.
    void swapBuffers();
    //! Draw a point on the canvas at the specified location using the given RGB color.
    //! \param cx       Point center X coordinate in pixels.
    //! \param cy       Point center Y coordinate in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a circle on the canvas at the specified location with the given radius and RGB color.
    //! \param cx       Circle center X coordinate in pixels.
    //! \param cy       Circle center Y coordinate in pixels.
    //! \param radius   Circle radius in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a round point at a continuous canvas position.
    //! \param cx       Point center X coordinate in canvas space.
    //! \param cy       Point center Y coordinate in canvas space.
    //! \param color    Point color.
    //! \param diameter Point diameter in pixels.
    void drawPoint(GLfloat cx, GLfloat cy, const Color& color, GLfloat diameter);
    //! Draw a circle outline at a continuous canvas position.
    //! \param cx       Circle center X coordinate in canvas space.
    //! \param cy       Circle center Y coordinate in canvas space.
    //! \param radius   Circle radius in pixels.
    //! \param color    Pen color.
    //! \param penWidth Pen width in pixels.
    void drawCircle(GLfloat cx, GLfloat cy, GLfloat radius, const Color& color, GLfloat penWidth);
    //! Draw a single line of text with its baseline starting at the given canvas position.
    //! \param x        Baseline start X coordinate in canvas space.
    //! \param y        Baseline Y coordinate in canvas space.
    //! \param text     Text to draw (ASCII).
    //! \param color    Text color.
    void drawText(GLfloat x, GLfloat y, const std::string& text, const Color& color);
    //! Set the singleton canvas instance.
    static void SetInstance(Canvas* instance);
protected:
    GLuint _width;
    GLuint _height;
    static std::unique_ptr<Canvas> _instance;
private:
    //! Convert a canvas-space Y coordinate (down) to an OpenGL Y coordinate (up).
    GLfloat toGlY(GLfloat canvasY) const;
};

#endif // Canvas_h
