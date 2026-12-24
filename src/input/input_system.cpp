#include "input_system.hpp"

#include "core/profiling/profile_method.hpp"

Input::Input() = default;
Input::~Input() = default;

void Input::beginTick()
{
    CREMA_PROFILE_METHOD();
    keyboard.beginTick();
    mouse.beginTick();
}

void Input::endTick()
{
    CREMA_PROFILE_METHOD();
    mouse.endTick();
}

void Input::setExitKey(KeyboardKey key)
{
    keyboard.setExitKey(key);
}

KeyboardKey Input::getExitKey() const
{
    return keyboard.getExitKey();
}

void Input::setKeyDown(KeyboardKey key)
{
    keyboard.setKeyDown(key);
}

void Input::setKeyUp(KeyboardKey key)
{
    keyboard.setKeyUp(key);
}

bool Input::isKeyDown(KeyboardKey key) const
{
    return keyboard.isKeyDown(key);
}

bool Input::isKeyPressed(KeyboardKey key) const
{
    return keyboard.isKeyPressed(key);
}

void Input::setMouseButtonDown(MouseButton button)
{
    mouse.setButtonDown(button);
}

void Input::setMouseButtonUp(MouseButton button)
{
    mouse.setButtonUp(button);
}

bool Input::isMouseButtonDown(MouseButton button) const
{
    return mouse.isButtonDown(button);
}

bool Input::isMouseButtonPressed(MouseButton button) const
{
    return mouse.isButtonPressed(button);
}

bool Input::isMouseButtonUp(MouseButton button) const
{
    return mouse.isButtonUp(button);
}

glm::vec2 Input::getMousePosition() const
{
    return mouse.getMousePosition();
}

void Input::setMousePosition(const glm::vec2& position)
{
    mouse.setMousePosition(position);
}

glm::vec2 Input::getPreviousMousePosition() const
{
    return mouse.getPreviousMousePosition();
}

void Input::setMouseScrollOffset(const glm::vec2& offset)
{
    mouse.setScrollOffset(offset);
}

glm::vec2 Input::getMouseScrollOffset() const
{
    return mouse.getScrollOffset();
}

bool Input::isMouseInsideWindow() const
{
    return mouse.getIsInsideWindow();
}

void Input::setMouseInsideWindow(bool inside)
{
    mouse.setIsInsideWindow(inside);
}

void Input::setMouseVisibility(bool visible)
{
    mouse.setMouseVisibility(visible);
}

bool Input::getMouseVisibility() const
{
    return mouse.getMouseVisibility();
}
