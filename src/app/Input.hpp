/*
 * Input.hpp - Estado de teclado e mouse.
 *
 * Só guarda e traduz os eventos do GLUT; quem decide o que fazer com eles
 * é a Application.
 *   - mouse: arrastar com o botão esquerdo (órbita) e roda (zoom);
 *   - teclado: quais teclas estão pressionadas agora, para ações contínuas
 *     (setas giram a câmera, +/- dão zoom) independentes da taxa de repetição.
 */
#pragma once

class Input {
public:
    enum class Wheel { None, Up, Down };

    // --- Mouse ---
    void mouseButton(int button, int state, int x, int y);

    // Movimento com o botão pressionado. Retorna true e preenche dx/dy (pixels
    // desde a última posição) se estiver arrastando.
    bool drag(int x, int y, int& dx, int& dy);

    // No freeglut a roda do mouse chega como os botões 3 (para cima) e 4 (para baixo).
    static Wheel wheelEvent(int button, int state);

    // --- Teclado ---
    // Letras são guardadas em minúsculo, '=' conta como '+' e '_' como '-'.
    // Assim soltar o Shift antes da tecla não deixa nada "preso".
    void keyDown(unsigned char key) { keys[normalize(key)] = true; }
    void keyUp(unsigned char key) { keys[normalize(key)] = false; }
    bool isKeyDown(unsigned char key) const { return keys[normalize(key)]; }

    // Teclas especiais (setas): GLUT_KEY_LEFT, GLUT_KEY_UP, ...
    void specialDown(int key) { if (key >= 0 && key < 256) specials[key] = true; }
    void specialUp(int key) { if (key >= 0 && key < 256) specials[key] = false; }
    bool isSpecialDown(int key) const { return key >= 0 && key < 256 && specials[key]; }

private:
    static unsigned char normalize(unsigned char k);

    bool dragging{false};
    int lastX{0}, lastY{0};
    bool keys[256]{};
    bool specials[256]{};
};
