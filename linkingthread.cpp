#include "linkingthread.h"
#include "math.h"

// Rest length of a rope: the initial spacing between nodes.
static const double REST_LENGTH = 300 / 9.0;
// Pull per unit of stretch. Ropes stretch roughly 15-20% under the net's
// own weight: elastic, but much firmer than the original springs.
static const double STIFFNESS = 0.015;
// Damps stretching and contracting along the rope, so stiff ropes
// don't keep vibrating. Low enough that they still bounce a little.
static const double DAMPING = 0.06;

LinkingThread::LinkingThread() {
    nodes.first = NULL;
    nodes.second = NULL;
}

void LinkingThread::connectNode(Node *newNode)
{
    if (nodes.first == NULL) nodes.first = newNode;
    else if (nodes.second == NULL) nodes.second = newNode;
}

void LinkingThread::draw() const
{
    Point point1 = nodes.first->getCoordinates();
    Point point2 = nodes.second->getCoordinates();

    glColor3f(1.0f, 1.0f, 1.0f);

    glLineWidth(1.0f);
    glBegin(GL_LINES);
        glVertex2f(point1.x, point1.y);
        glVertex2f(point2.x, point2.y);
    glEnd();
}

Vector LinkingThread::getForce(Node *currentNode)
{
    Node* otherNode = (nodes.first != currentNode) ? nodes.first : nodes.second;

    Point startPoint = currentNode->getCoordinates();
    Point endPoint = otherNode->getCoordinates();
    double x = endPoint.x - startPoint.x;
    double y = endPoint.y - startPoint.y;
    double length = hypot(x, y);

    // A rope only pulls when stretched; it goes slack when compressed.
    if (length <= REST_LENGTH) return Vector(0, 0);

    double dirX = x / length;
    double dirY = y / length;

    // How fast the rope is getting longer.
    Vector relativeSpeed = otherNode->getSpeed() - currentNode->getSpeed();
    double stretchRate = relativeSpeed.getX() * dirX + relativeSpeed.getY() * dirY;

    double force = (length - REST_LENGTH) * STIFFNESS + stretchRate * DAMPING;
    return Vector(dirX, dirY) * force;
}
