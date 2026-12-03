#include "gfx/Camera.hpp"

#include <GL/glut.h>

#include <algorithm>
#include <cmath>

void Camera::reshape(int w, int h) {
    if (h < 1) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(40.0, static_cast<double>(w) / h, 0.1, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

void Camera::apply() const {
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    float radPitch = pitch * 3.14159265f / 180.0f;
    float radYaw = yaw * 3.14159265f / 180.0f;

    // Posição do olho em coordenadas esféricas ao redor do alvo
    gluLookAt(target.x + distance * std::cos(radPitch) * std::sin(radYaw),
              target.y + distance * std::sin(radPitch),
              target.z + distance * std::cos(radPitch) * std::cos(radYaw),
              target.x, target.y, target.z,
              0.0f, 1.0f, 0.0f);
}

void Camera::rotate(float dYaw, float dPitch) {
    yaw += dYaw;
    pitch = std::clamp(pitch + dPitch, -5.0f, 85.0f);
}

void Camera::orbit(int dx, int dy) {
    rotate(-dx * 0.4f, dy * 0.4f);
}

void Camera::zoom(float factor) {
    distance = std::clamp(distance * factor, 2.0f, 40.0f);
}
