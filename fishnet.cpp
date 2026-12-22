#include "fishnet.h"
#include <math.h>

// Fixed physics step, in milliseconds. Small, because stiff ropes need it.
static const int STEP_MS = 1;
// Longest stretch of time simulated per frame, so that a stalled frame
// (e.g. while the window is being dragged) does not make the net explode.
static const int MAX_FRAME_MS = 100;

// Wind: air moving to the right, in scene units per millisecond. At this
// speed the push on a still node is under a tenth of gravity, enough to
// make the net lean and sway a little.
static const double WIND_SPEED = 0.125;
// Gusts: slow swells that drift across the net, plus a faster flutter.
// Each is a fraction of WIND_SPEED; together they never reverse the wind.
static const double GUST_STRENGTH = 0.4;
static const double FLUTTER_STRENGTH = 0.2;

FishNet::FishNet() : accumulator(0), simTime(0)
{
    for (int row = 0; row < ROWS; row++)
    {
        for (int column = 0; column < COLUMNS; column++)
        {
            bool pinned = (row == 0 && (column == 0 || column == COLUMNS - 1));
            matrix[row][column] = new Node(row, column, pinned);
            if (column > 0)
            {
                LinkingThread* threadHoriz = new LinkingThread;
                threads.append(threadHoriz);

                matrix[row][column]->linkThread(threadHoriz);
                matrix[row][column-1]->linkThread(threadHoriz);
            }
            if (row > 0)
            {
                LinkingThread* threadVert = new LinkingThread;
                threads.append(threadVert);

                matrix[row-1][column]->linkThread(threadVert);
                matrix[row][column]->linkThread(threadVert);
            }
        }
    }
    timer.start();
}

FishNet::~FishNet()
{
    for (int row = 0; row < ROWS; row++)
    {
        for (int column = 0; column < COLUMNS; column++)
        {
            delete matrix[row][column];
        }
    }
    qDeleteAll(threads);
}

void FishNet::advance()
{
    int elapsed = timer.restart();
    if (elapsed > MAX_FRAME_MS) elapsed = MAX_FRAME_MS;

    accumulator += elapsed;
    while (accumulator >= STEP_MS)
    {
        step(STEP_MS);
        accumulator -= STEP_MS;
    }
}

Vector FishNet::windAt(const Point& p) const
{
    double gust = GUST_STRENGTH * sin(simTime * 0.0011 - p.x * 0.01);
    double flutter = FLUTTER_STRENGTH * sin(simTime * 0.0037 + p.y * 0.02);
    return Vector(WIND_SPEED * (1.0 + gust + flutter), 0.0);
}

void FishNet::step(double dt)
{
    simTime += dt;

    // Compute every force from the same snapshot of positions first,
    // then move the nodes, so the update order does not matter.
    for (int row = 0; row < ROWS; row++)
        for (int column = 0; column < COLUMNS; column++)
        {
            Node* node = matrix[row][column];
            node->computeAcceleration(windAt(node->getCoordinates()), dt);
        }

    for (int row = 0; row < ROWS; row++)
        for (int column = 0; column < COLUMNS; column++)
            matrix[row][column]->integrate(dt);
}

void FishNet::paint() const
{
    foreach (LinkingThread* thread, threads)
    {
        thread->draw();
    }

    for (int row = 0; row < ROWS; row++)
    {
        for (int column = 0; column < COLUMNS; column++)
        {
            matrix[row][column]->draw();
        }
    }
}

Node* FishNet::getNodeAtPoint(double x, double y)
{
    for (int row = 0; row < ROWS; row++)
    {
        for (int column = 0; column < COLUMNS; column++)
        {
            Node* node = matrix[row][column];
            if (!node->isPinned() && node->check(x, y))
            {
                return node;
            }
        }
    }
    return NULL;
}
