#include "node.h"

// Scene scale: 1 unit = 1 cm, time in milliseconds. The net is 3 m wide.
// Earth gravity, 9.81 m/s^2, in cm/ms^2.
static const double GRAVITY = 0.000981;
// Air resistance per (speed relative to the air)^2. With Earth gravity it
// limits a falling node to about 4.4 m/s, a little slower than a free fall
// over the 4 m window, as for a light net.
static const double AIR_DRAG = 0.000005;

Node::Node(int row, int column, bool pinned) : speed(0, 0),
    pinned(pinned), hooked(false), halfSize(3.0)
{
    x = -150 + column * 300 / 9.0f;
    y = 190 - row * 300 / 9.0f;
}

void Node::linkThread(LinkingThread *newThread)
{
    threads.append(newThread);
    newThread->connectNode(this);
}

void Node::draw() const
{
    if (pinned) return;

    glColor3f(1.0, 1.0, 1.0);
    glRectf(x-halfSize, y-halfSize, x+halfSize, y+halfSize);
}

bool Node::check(double x, double y) const
{
    return (x >= (this->x - halfSize) && x <= (this->x + halfSize)) &&
           (y >= (this->y - halfSize) && y <= (this->y + halfSize));
}

void Node::computeAcceleration(const Vector& wind, double dt)
{
    acceleration = (pinned || hooked) ? Vector() : calculateAcceleration(wind, dt);
}

void Node::integrate(double dt)
{
    if (pinned || hooked) return;

    // Semi-implicit Euler: update the speed first, then move with the new
    // speed. Unlike the plain version it stays stable with stiff ropes.
    speed += acceleration * dt;
    Vector movement = speed * dt;
    // Only bring the node to rest once it has settled: slow *and* with
    // (almost) no net force left. Checking speed alone would also cancel
    // the small per-step speed gained from gravity, freezing the net.
    if (speed.getLength() < 0.001 && acceleration.getLength() < 1e-6)
        speed.set(0.0, 0.0);

    x += movement.getX();
    y += movement.getY();
}

Vector Node::calculateAcceleration(const Vector& wind, double dt)
{
    Vector linkForce;

    foreach (LinkingThread* thread, threads) {
        linkForce += thread->getForce(this);
    }

    // Air resistance acts on the node's speed relative to the moving air,
    // so a still node is pushed along by the wind.
    Vector relativeSpeed = speed - wind;
    Vector airResistenceForce;
    if (relativeSpeed.getLength() != 0)
    {
        double relative = relativeSpeed.getLength();
        double resistenceModule = relative * relative * AIR_DRAG;
        // Within one step, drag may at most stop the node relative to the
        // air, never reverse it; otherwise fast nodes oscillate and blow up.
        if (resistenceModule * dt > relative) resistenceModule = relative / dt;
        airResistenceForce = -relativeSpeed.normalized() * resistenceModule;
    }

    Vector gravity(0, -GRAVITY);
    Vector acc = linkForce + airResistenceForce + gravity;

    return acc;
}

void Node::release(Vector newSpeed)
{
    speed = newSpeed;
    hooked = false;
}

void Node::setXY(double x, double y)
{
    hooked = true;
    if (x <= LIMIT_FRAME && x >= -LIMIT_FRAME) this->x = x;
    if (y <= LIMIT_FRAME && y >= -LIMIT_FRAME) this->y = y;
}

Point Node::getCoordinates() const
{
    return Point(x, y);
}

Point::Point(double x, double y) : x(x), y(y) {}
