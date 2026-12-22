#ifndef FISHNET_H
#define FISHNET_H

#include "node.h"
#include "linkingthread.h"
#include <QList>
#include <QTime>

class FishNet
{
public:
    FishNet();
    ~FishNet();

    // Advances the simulation by the real time passed since the last call,
    // in fixed-size steps so the result does not depend on the frame rate.
    void advance();
    void paint() const;
    Node* getNodeAtPoint(double x, double y);

private:
    FishNet(const FishNet&);
    FishNet& operator=(const FishNet&);

    void step(double dt);
    Vector windAt(const Point& p) const;

    static const int ROWS = 10;
    static const int COLUMNS = 10;

    Node* matrix[ROWS][COLUMNS];
    QList<LinkingThread*> threads;
    QTime timer;
    int accumulator;
    double simTime;
};

#endif // FISHNET_H
