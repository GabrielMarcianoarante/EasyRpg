// Comeco do jogo: cartao "Capitulo 1 - O inicio", depois voce acorda no quarto e o irmao chama.
#include "Controles.hpp"

class IntroMansao : public ControlesBase
{
    static constexpr float kCartao = 4.5f;
    float t = -1.f; // <0: nao mostrando
    bool  tutorial = false; // tela de "como jogar" (so na 1a vez; Esc pula)

    void falas()
    {
        say("Narrador", "Mais uma noite no quarto da velha mansao. Ela serve de igreja ha muitos anos.");
        say("Irmao", "Acorde! O padre quer falar com voce. Ele espera no altar, na nave principal.");
        say("Irmao", "Pode explorar a mansao se quiser. Os quartos guardam coisas interessantes.");
        showText("objetivo", "Objetivo: fale com o padre no altar", 8.f, 8.f);
    }

    void onStart() override
    {
        carregarControles();
        if (inventory().has("Bencao"))
            return;
        if (value("cap1_visto") == 0)
        {
            value("cap1_visto") = 1;
            t = 0.f;
            pauseGame(true);
        }
        else
            falas();
    }

    void onUI(float dt) override
    {
        if (tutorial)
        {
            if (telaControles(true)) { tutorial = false; pauseGame(false); falas(); }
            return;
        }
        if (t < 0.f)
            return;
        t += dt;
        const Vec2  s = screenSize();
        const float f = t < 0.8f ? t / 0.8f : (t > kCartao - 0.8f ? (kCartao - t) / 0.8f : 1.f);
        const auto  a = static_cast<std::uint8_t>(std::clamp(f, 0.f, 1.f) * 255);
        drawRect(0, 0, s.x, s.y, {0, 0, 0, 255});
        const float e = canvas().textScale(); // centralizado de verdade, em qualquer tela
        drawText("CAPITULO 1", (s.x - canvas().textWidth("CAPITULO 1", e * 3.f)) / 2.f, s.y / 2.f - 16.f * e * 3.f, {200, 60, 60, a}, e * 3.f);
        drawText("O INICIO", (s.x - canvas().textWidth("O INICIO", e * 2.f)) / 2.f, s.y / 2.f + 4.f * e, {230, 230, 230, a}, e * 2.f);
        if (t >= kCartao || keyPressed(Key::Enter) || keyPressed(Key::Space))
        {
            t = -1.f;
            if (!tutorialVisto()) { tutorial = true; return; } // continua pausado ate fechar o tutorial
            pauseGame(false);
            falas();
        }
    }
};

EASYRPG_SCRIPT(IntroMansao)
