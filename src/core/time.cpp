#include "time.hpp"

#include "utils.hpp"

Time::Time()
{
    initialTime = getClockTime();
}

void Time::beginTick()
{
    currentTime = getClockTime() - initialTime;
    renderTime = currentTime - previousTime;
    previousTime = currentTime;
}

void Time::endTick()
{
    currentTime = getClockTime() - initialTime;
    updateTime = currentTime - previousTime;
    previousTime = currentTime;

    deltaTime = updateTime + renderTime;

    if (deltaTime < targetFrameTime) {
        previousTime = getClockTime() - initialTime;
        waitTime(targetFrameTime - deltaTime);
        currentTime = getClockTime() - initialTime;
        deltaTime += currentTime - previousTime;
    }
    previousTime = currentTime;
    frameCount++;
}

void Time::setTargetFPS(unsigned int fps)
{
    if (fps <= 0) {
        return;
    }

    targetFrameTime = 1.0 / (double)fps;
}
