 // Input.hpp - Estado do mouse (arrastar para girar a câmera, roda para zoom).
 // Só guarda e traduz, quem decide o que fazer com eles é a Application.

#pragma once

class Input {
public:
    enum class Wheel { None, Up, Down };

    // Evento de botão do mouse (inicia/termina o arrasto com o botão esquerdo)
    void mouseButton(int button, int state, int x, int y);

    // Movimento com o botão pressionado. 
    // Retorna true e preenche dx/dy (pixels desde a última posição) se estiver arrastando
    bool drag(int x, int y, int& dx, int& dy);

    // A roda do mouse chega como os botões 3 (para cima) e 4 (para baixo)
    static Wheel wheelEvent(int button, int state);

private:
    bool dragging{false};
    int lastX{0}, lastY{0};
};
