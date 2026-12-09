#include "app/Input.hpp"

#include <GL/glut.h>

// Captura posição do mouse para rotação orbital
void Input::mouseButton(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        dragging = (state == GLUT_DOWN);
        lastX = x;
        lastY = y;
    }
}

// Calcula deslocamento relativo para cálculo de rotação da câmera
bool Input::drag(int x, int y, int& dx, int& dy) {
    if (!dragging) return false;
    dx = x - lastX;
    dy = y - lastY;
    lastX = x;
    lastY = y;
    return true;
}

// Mapeamento do scroll do mouuse
Input::Wheel Input::wheelEvent(int button, int state) {
    if (state != GLUT_DOWN) return Wheel::None;
    if (button == 3) return Wheel::Up;
    if (button == 4) return Wheel::Down;
    return Wheel::None;
}
