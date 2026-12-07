// CUTSCENE INICIAL EM VIDEO: toca os quadros assets/intro_f0001..jpg (24 fps) com o audio assets/intro_neve.ogg.
// Depois do video, corte seco para a cena "mansao", onde o IntroMansao mostra o cartao do Capitulo 1.
// Esc pula. Para trocar o video: gere de novo os quadros/audio (ver docs/CUTSCENE_VIDEO.md).
#include <EasyRPG.hpp>
#include <cstdio>

class IntroVideo : public easyrpg::Script
{
    static constexpr int   kFrames = 1440;
    static constexpr float kFps = 24.f;
    float t = 0.f;
    int   ultimo = -1;
    bool  saindo = false;

    static std::string nome(int i)
    {
        char b[32];
        std::snprintf(b, sizeof b, "intro_f%04d.jpg", i + 1);
        return b;
    }

    void sair()
    {
        if (saindo) return;
        saindo = true;
        stopMusic();
        game().resources().unload(nome(std::max(0, ultimo)));
        value("intro_neve") = 1;
        changeScene("mansao"); // corte seco
    }

    void onStart() override
    {
        stopMusic();
        playMusic("intro_neve.ogg", false, 100.f);
    }

    void onUI(float dt) override
    {
        if (saindo) return;
        const Vec2 s = screenSize();
        drawRect(0, 0, s.x, s.y, {0, 0, 0, 255});
        t += dt;
        const int i = static_cast<int>(t * kFps);
        if (i >= kFrames || keyPressed(Key::Escape)) { sair(); return; }
        const float w = std::min(s.x, s.y * 16.f / 9.f), h = w * 9.f / 16.f;
        drawImage(nome(i), (s.x - w) / 2.f, (s.y - h) / 2.f, w, h);
        if (ultimo >= 0 && ultimo != i) game().resources().unload(nome(ultimo)); // nao acumula memoria
        ultimo = i;
    }
};

EASYRPG_SCRIPT(IntroVideo)
