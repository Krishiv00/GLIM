#include "GLIM/System/Input.hpp"

using namespace gl;

bool Keyboard::s_States[Keyboard::KEY_COUNT]{};

bool Mouse::s_States[Mouse::BUTTON_COUNT]{};
Vector2i Mouse::s_LastPosition{};
