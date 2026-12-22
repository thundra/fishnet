#include "widget.h"

// If the mouse rests longer than this before release, the node is dropped
// rather than thrown.
static const int THROW_WINDOW_MS = 50;
// Fastest a node can be thrown, in scene units per millisecond.
static const double MAX_THROW_SPEED = 1.0;

Widget::Widget(QGLWidget *parent)
    : QGLWidget(parent),
      activeNode(NULL), aspect(1), scale(1), rate(0)
{
    setWindowTitle(QString("Fishnet"));
    setGeometry(100, 100, 800, 600);
}

void Widget::initializeGL()
{
    glClearColor(0,0,0,1);
    glEnable(GL_LINE_SMOOTH);

    connect(&timeUpdate, SIGNAL(timeout()), SLOT(update()));
    connect(&rateTimer, SIGNAL(timeout()), SLOT(logoutRefreshRate()));
    timeUpdate.setInterval(10);
    timeUpdate.start();
    rateTimer.setInterval(1000);
    rateTimer.start();
}

void Widget::paintGL()
{
    rate += 1;
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

    glLoadIdentity();
    net.advance();
    net.paint();
    glLoadIdentity();

    glFlush();
}

void Widget::resizeGL(int w, int h)
{
    aspect = w / (double)h;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    // w and h are in physical pixels (twice the logical size on Retina
    // displays), but mouse events use logical pixels, so the mouse scale
    // must come from the widget's logical size.
    if ( aspect <= 1 ) {
        glOrtho(-200.0, 200.0, -200/aspect, 200/aspect, 1.0, -1.0);
        scale = 400.0 / width();
    } else {
        glOrtho(-200*aspect, 200*aspect, -200.0, 200.0, 1.0, -1.0);
        scale = 400.0 / height();
    }

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void Widget::mousePressEvent(QMouseEvent* event)
{
    lastPoint = convertWidgetCoordinates(event->x(), event->y());
    activeNode = net.getNodeAtPoint(lastPoint.x, lastPoint.y);
    dragSpeed = Vector();
    timer.start();
    if (activeNode != NULL) activeNode->setXY(lastPoint.x, lastPoint.y);
}

void Widget::mouseMoveEvent(QMouseEvent *event)
{
    if (activeNode == NULL) return;

    Point point = convertWidgetCoordinates(event->x(), event->y());

    // Track the drag velocity in scene units per millisecond, the same units
    // the simulation uses.
    int timeElapsed = timer.elapsed();
    if (timeElapsed > 0)
    {
        dragSpeed = Vector(point.x - lastPoint.x, point.y - lastPoint.y) / timeElapsed;
        lastPoint = point;
        timer.restart();
    }

    activeNode->setXY(point.x, point.y);
    updateGL();
}

void Widget::mouseReleaseEvent(QMouseEvent *)
{
    if (activeNode == NULL) return;

    Vector speed;
    if (timer.elapsed() <= THROW_WINDOW_MS)
    {
        speed = dragSpeed;
        if (speed.getLength() > MAX_THROW_SPEED)
            speed = speed.normalized() * MAX_THROW_SPEED;
    }

    activeNode->release(speed);
    activeNode = NULL;
}

Point Widget::convertWidgetCoordinates(double x, double y)
{
    Point point;

    if (aspect > 1) {
        point.x = x * scale - 200 * aspect;
        point.y = 200 - y * scale;
    } else {
        point.x = x * scale - 200;
        point.y = 200 / aspect - y * scale;
    }

    return point;
}

void Widget::logoutRefreshRate()
{
    rateTimer.stop();
    qDebug() << rate;
    rate = 0;
    rateTimer.start();
}

