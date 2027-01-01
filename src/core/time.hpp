#pragma once

class Time
{
public:
    Time();
    ~Time() = default;

    void beginTick();

    void endTick();

    void setTargetFPS(unsigned int fps);

    double currentTime = 0.0;               // Current time in seconds
    double previousTime = 0.0;              // Time at the previous frame in seconds
    double updateTime = 0.0;                // Time spent updating the scene in seconds
    double renderTime = 0.0;                // Time spent rendering the scene in seconds
    double deltaTime = 0.0;                 // Time elapsed since last frame in seconds
    double targetFrameTime = 1.0 / 60.0;    // Target frame time for 60 FPS
    unsigned int frameCount = 0;            // Total number of frames rendered

private:
    double initialTime;
};
