// Motor de CUTSCENES NO MAPA: personagens (sprites) andam, falam, a camera acompanha, com clarao, tremor e fade.
// Uso: classe herda de CenaMapa; monte uma lista de passos e chame roteiro({...}, [this]{ ao terminar });
//   no onUpdate chame tick(dt); no onUI chame ui(dt). Passos: esperar(s) faz([]{}) anda(&spr,x,y,vel) junto({..}) fala("Quem","texto")
//   falas("Mira: oi^Aren: oi") camera(x,y) anim(&fade_,1,1.2f) cartao("TITULO","sub",4.5f). Sem acentos (a fonte nao tem).
#pragma once
#include <EasyRPG.hpp>
#include "Dupla.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace roteiro
{
using Passo = std::function<bool(float)>; // true = passo terminou

class CenaMapa : public easyrpg::Script
{
protected:
    std::vector<Passo>    passos_;
    std::vector<Sprite*>  atores_; // ordenados por Y (quem esta mais embaixo desenha na frente)
    std::function<void()> fim_;
    size_t                k_ = 0;
    bool                  rodando_ = false;
    Sprite                cam_;
    Vec2                  camAlvo_{}, camPos_{};
    float                 fade_ = 0.f, flashR_ = 0.f, flashB_ = 0.f, tremor_ = 0.f, cartaoA_ = 0.f, tempo_ = 0.f;
    bool                  barras_ = false;
    std::string           cartaoT_, cartaoS_;
    // video (passo video(): quadros "<base>_f0001.jpg"... + audio "<base>.ogg" em assets/)
    std::string           vBase_, vAntes_;
    int                   vQuadros_ = 0, vUlt_ = -1;
    float                 vFps_ = 12.f, vT_ = 0.f, vAntesVol_ = 100.f;
    bool                  vOn_ = false, vAntesLoop_ = true;

    static std::string vNome(const std::string& base, int i)
    {
        char b[24];
        std::snprintf(b, sizeof b, "_f%04d.jpg", i + 1);
        return base + b;
    }

    void fimVideo()
    {
        if (!vOn_) return;
        vOn_ = false;
        stopMusic();
        if (vUlt_ >= 0) game().resources().unload(vNome(vBase_, vUlt_)); // nao deixa os quadros na memoria
        vUlt_ = -1;
        if (!vAntes_.empty()) playMusic(vAntes_, vAntesLoop_, vAntesVol_); // volta a trilha que tocava antes
        vAntes_.clear();
    }

    void desenharVideo()
    {
        const Vec2 s = screenSize();
        drawRect(0, 0, s.x, s.y, {0, 0, 0, 255});
        const int i = std::clamp(static_cast<int>(vT_ * vFps_), 0, std::max(0, vQuadros_ - 1));
        const float w = std::min(s.x, s.y * 16.f / 9.f), h = w * 9.f / 16.f;
        drawImage(vNome(vBase_, i), (s.x - w) / 2.f, (s.y - h) / 2.f, w, h);
        if (vUlt_ >= 0 && vUlt_ != i) game().resources().unload(vNome(vBase_, vUlt_));
        vUlt_ = i;
    }

    bool cenaRodando() const { return rodando_; }

    void roteiro(std::vector<Passo> p, std::function<void()> fim)
    {
        passos_ = std::move(p); fim_ = std::move(fim); k_ = 0; rodando_ = true; barras_ = true;
        value("cutscene") = 1; // o Jogador fica parado
        dupla::fila().clear();
        hideText("dica");
        const Sprite pl = find("player");
        camPos_ = camAlvo_ = pl ? pl.position() : Vec2{0.f, 0.f};
        cam_ = spawn("cam_cena", "papel.png", camPos_.x, camPos_.y);
        cam_.setVisible(false);
        cameraFollow(cam_);
    }

    void tick(float dt)
    {
        if (!rodando_) return;
        tempo_ += dt;
        for (Sprite* s : atores_) if (s && *s) s->setLayer(10 + static_cast<int>(s->position().y) + 22);
        const float k = std::min(1.f, dt * 2.5f);
        camPos_ = {camPos_.x + (camAlvo_.x - camPos_.x) * k, camPos_.y + (camAlvo_.y - camPos_.y) * k};
        tremor_ = std::max(0.f, tremor_ - dt * 8.f);
        cam_.setPosition(camPos_.x + std::sin(tempo_ * 90.f) * tremor_, camPos_.y + std::cos(tempo_ * 77.f) * tremor_);
        while (k_ < passos_.size() && passos_[k_](dt)) ++k_;
        if (k_ >= passos_.size())
        {
            rodando_ = false;
            const Sprite pl = find("player");
            if (pl) cameraFollow(pl);
            cam_.destroy();
            auto f = std::move(fim_); fim_ = nullptr;
            if (f) f();
        }
    }

    void ui(float dt)
    {
        if (!rodando_ && fade_ <= 0.f && flashR_ <= 0.f && flashB_ <= 0.f) return;
        const Vec2 s = screenSize();
        const auto a = [](float v) { return static_cast<std::uint8_t>(std::clamp(v, 0.f, 1.f) * 255.f); };
        if (flashR_ > 0.f) { drawRect(0, 0, s.x, s.y, {200, 10, 10, a(flashR_ * 0.7f)}); flashR_ = std::max(0.f, flashR_ - dt * 1.6f); }
        if (flashB_ > 0.f) drawRect(0, 0, s.x, s.y, {200, 225, 255, a(flashB_)});
        if (fade_ > 0.f) drawRect(0, 0, s.x, s.y, {0, 0, 0, a(fade_)});
        if (barras_) { drawRect(0, 0, s.x, s.y * 0.07f, {0, 0, 0, 255}); drawRect(0, s.y * 0.93f, s.x, s.y * 0.07f, {0, 0, 0, 255}); }
        if (cartaoA_ > 0.f)
        {
            const float e = std::max(1.f, canvas().textScale());
            drawText(cartaoT_, (s.x - canvas().textWidth(cartaoT_, e * 3.f)) / 2.f, s.y * 0.38f, {205, 205, 210, a(cartaoA_)}, e * 3.f);
            drawText(cartaoS_, (s.x - canvas().textWidth(cartaoS_, e * 2.f)) / 2.f, s.y * 0.38f + e * 40.f, {200, 60, 60, a(cartaoA_)}, e * 2.f);
        }
        if (vOn_) desenharVideo(); // por cima de tudo
    }

    // ---- passos
    Passo esperar(float s) { return [s, t = 0.f](float dt) mutable { t += dt; return t >= s; }; }
    Passo faz(std::function<void()> f) { return [f](float) { f(); return true; }; }
    Passo camera(float x, float y) { return faz([this, x, y] { camAlvo_ = {x, y}; }); }
    Passo anda(Sprite* s, float x, float y, float vel)
    {
        return [s, x, y, vel](float dt)
        {
            const Vec2 a = s->position();
            const float dx = x - a.x, dy = y - a.y, d = std::sqrt(dx * dx + dy * dy);
            if (d <= vel * dt + 0.01f) { s->setPosition(x, y); return true; }
            s->setPosition(a.x + dx / d * vel * dt, a.y + dy / d * vel * dt);
            return false;
        };
    }
    Passo junto(std::vector<Passo> v)
    {
        return [v, feito = std::vector<bool>(v.size(), false)](float dt) mutable
        {
            bool tudo = true;
            for (size_t i = 0; i < v.size(); ++i) if (!feito[i]) { if (v[i](dt)) feito[i] = true; else tudo = false; }
            return tudo;
        };
    }
    Passo fala(std::string quem, std::string txt)
    {
        return [this, quem, txt, f = 0](float) mutable { if (f == 0) { if (quem.empty()) say(txt); else say(quem, txt); } return ++f > 2 && !dialogueOpen(); };
    }
    Passo falas(std::string dupla)
    {
        return [this, v = dupla::dividir(dupla), f = 0](float) mutable { if (f == 0) for (const auto& x : v) say(x.quem, x.texto); return ++f > 2 && !dialogueOpen(); };
    }
    Passo anim(float* v, float para, float dur)
    {
        return [v, para, dur, t = 0.f, de = 0.f, ini = false](float dt) mutable
        {
            if (!ini) { de = *v; ini = true; }
            t += dt;
            const float k = std::min(1.f, t / std::max(dur, 0.01f));
            *v = de + (para - de) * k;
            return k >= 1.f;
        };
    }
    Passo cartao(std::string t, std::string sub, float dur)
    {
        return [this, t, sub, dur, tt = 0.f](float dt) mutable
        {
            cartaoT_ = t; cartaoS_ = sub; tt += dt;
            cartaoA_ = std::clamp(std::min(tt, dur - tt), 0.f, 1.f);
            if (tt >= dur) { cartaoA_ = 0.f; return true; }
            return false;
        };
    }
    // Toca um video em tela cheia e so segue quando acabar; o jogo fica parado (o roteiro ja trava o jogador).
    // Arquivos em assets/: <base>_f0001.jpg, <base>_f0002.jpg ... (quadros) e <base>.ogg (audio). Enter pula (depois de 3 s).
    // A musica que tocava volta sozinha no fim. Dica: antes e depois, use anim(&fade_, ...) para o corte nao ser seco.
    Passo video(std::string base, int quadros, float fps)
    {
        return [this, base, quadros, fps, ini = false](float dt) mutable
        {
            if (!ini)
            {
                ini = true;
                vAntes_ = currentMusic(); vAntesLoop_ = currentMusicLoops(); vAntesVol_ = musicVolume();
                stopMusic();
                playMusic(base + ".ogg", false, 100.f);
                vBase_ = base; vQuadros_ = quadros; vFps_ = fps; vT_ = 0.f; vUlt_ = -1; vOn_ = true;
                return false;
            }
            vT_ += dt;
            if (vT_ * vFps_ < static_cast<float>(quadros) && !(vT_ > 3.f && keyPressed(Key::Enter))) return false;
            fimVideo();
            return true;
        };
    }
    void som(float vol = 100.f, float pitch = 1.f) { playSound("blip.wav", vol, pitch); }
};
} // namespace roteiro
