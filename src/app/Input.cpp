#include "app/Input.hpp"

#include <GL/glut.h>

#include <cctype>

void Input::mouseButton(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        dragging = (state == GLUT_DOWN);
        lastX = x;
        lastY = y;
    }
}

bool Input::drag(int x, int y, int& dx, int& dy) {
    if (!dragging) return false;
    dx = x - lastX;
    dy = y - lastY;
    lastX = x;
    lastY = y;
    return true;
}

Input::Wheel Input::wheelEvent(int button, int state) {
    if (state != GLUT_DOWN) return Wheel::None;
    if (button == 3) return Wheel::Up;
    if (button == 4) return Wheel::Down;
    return Wheel::None;
}

unsigned char Input::normalize(unsigned char k) {
    if (std::isalpha(k)) return static_cast<unsigned char>(std::tolower(k));
    if (k == '=') return '+';
    if (k == '_') return '-';
    return k;
}
