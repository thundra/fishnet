#ifndef NODE_H
#define NODE_H

#include "vector.h"
#include "QList"
#include "linkingthread.h"
#include <QtOpenGL>
#include <QDebug>

#define LIMIT_FRAME 190

class LinkingThread;

struct Point {
    Point(double x = 0, double y = 0);

    double x;
    double y;
};

class Node
{
public:
    Node(int row, int column, bool pinned = false);
    void linkThread(LinkingThread*);
    void computeAcceleration(const Vector& wind, double dt);
    void integrate(double dt);
    void draw() const;
    void release(Vector newSpeed);
    bool check(double x, double y) const;
    void setXY(double x, double y);
    Point getCoordinates() const;
    Vector getSpeed() const { return speed; }
    bool isPinned() const { return pinned; }

private:
    Vector calculateAcceleration(const Vector& wind, double dt);

    Vector speed;
    Vector acceleration;
    QList<LinkingThread*> threads;

    double x;
    double y;
    bool pinned;
    bool hooked;

    const double halfSize;
};

#endif // NODE_H
