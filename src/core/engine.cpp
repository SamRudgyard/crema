#include "engine.hpp"

void Engine::beginTick()
{
    time.beginTick();
    input.beginTick();
}

void Engine::endTick()
{
    input.endTick();
    time.endTick();
}