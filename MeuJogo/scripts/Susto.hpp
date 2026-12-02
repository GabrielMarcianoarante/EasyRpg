#pragma once
// Susto (jumpscare) em tela cheia. Herde de ComSusto, chame susto(duracao) e, no onUI, chame desenharSusto(dt).
// Com pausar=true o jogo congela durante o susto e volta sozinho no fim (depois chama aoFimSusto()).
#include <EasyRPG.hpp>

class ComSusto : public easyrpg::Script
{
protected:
    virtual void aoFimSusto() {}
    bool sustoAtivo() const { return susto_ >= 0.f; }

    // Dupla: todo susto aparece nos dois jogos (o parceiro so ve e ouve; o que "acontece depois" fica com quem o causou).
    void susto(float duracao, bool pausar = true, float volume = 100.f, bool espelhar = true)
    {
        iniciar(duracao, pausar, volume);
        espelho_ = false;
        if (espelhar && online()) netSend("susto:" + game().scene().name(), static_cast<int>(duracao * 100.f), pausar ? 1 : 0);
    }

    void desenharSusto(float dt)
    {
        if (online())
        {
            Game::NetMsg m;
            const std::string minha = "susto:" + game().scene().name();
            while (netTake(m, "susto:"))
                if (susto_ < 0.f && m.key == minha) { iniciar(static_cast<float>(m.a) / 100.f, m.b != 0, 100.f); espelho_ = true; }
        }
        if (susto_ < 0.f) return;
        susto_ += dt;
        const Vec2  s = screenSize();
        const float t = susto_, fade = std::clamp((dur_ - t) / 0.35f, 0.f, 1.f);
        auto A = [](float v) { return static_cast<std::uint8_t>(std::clamp(v, 0.f, 1.f) * 255.f); };
        if (t < 0.09f)
            drawRect(0, 0, s.x, s.y, {255, 255, 255, A(1.f - t / 0.09f * 0.3f)}); // clarao
        else
        {
            drawRect(0, 0, s.x, s.y, {0, 0, 0, A(fade)});
            const float z = s.y * (1.05f + 0.35f * std::min(1.f, t / 0.5f));      // o rosto "salta" para cima da camera
            const float jx = (randomFloat() - 0.5f) * s.y * 0.05f, jy = (randomFloat() - 0.5f) * s.y * 0.05f;
            drawImage("ocultista_rosto.png", (s.x - z) / 2.f + jx, (s.y - z) / 2.f + jy, z, z, {255, 255, 255, A(fade)});
            if (chance(0.25f)) drawRect(0, 0, s.x, s.y, {200, 0, 0, A(0.25f * fade)});
            for (int i = 0; i < 4; ++i) // rasgos de bug
                drawRect((randomFloat() - 0.3f) * s.x * 0.2f, randomFloat() * s.y, s.x, 2.f + randomFloat() * 10.f, {0, 0, 0, A(fade)});
        }
        if (susto_ >= dur_)
        {
            susto_ = -1.f;
            if (pausa_) pauseGame(false);
            const bool eco = espelho_;
            espelho_ = false;
            if (!eco) aoFimSusto();
        }
    }

private:
    void iniciar(float duracao, bool pausar, float volume)
    {
        susto_ = 0.f; dur_ = duracao; pausa_ = pausar;
        playSound("susto.wav", volume, 1.f);
        if (pausar) pauseGame(true);
    }
    bool  espelho_ = false;
    float susto_ = -1.f, dur_ = 0.f;
    bool  pausa_ = true;
};
