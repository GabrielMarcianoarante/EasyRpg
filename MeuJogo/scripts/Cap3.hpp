// Cutscenes do capitulo 3: sequencia de "slides" (fundo + sprites grandes + caixa de texto com maquina de escrever).
// Sem acentos (a fonte nao tem). Uso, dentro de um script que herda de Cinema:
//     tocar({Cartao("CAPITULO 3", "O PADRE"), N("Texto de narracao."), S("Mira", "Fala.", "padre.png")}, [this]{ /* ao terminar */ });
//     void onUI(float dt) override { cinemaUI(dt); }
// ENTER (ou ESPACO) completa a fala; de novo, passa para o proximo slide.
#pragma once
#include <EasyRPG.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace cap3
{
struct Slide
{
    std::string quem, texto;
    const char* img  = nullptr; // sprite grande (esquerda, ou centro se for o unico)
    const char* img2 = nullptr; // segundo sprite (direita)
    int         fx = 0;         // 1 flash vermelho, 2 tremer, 3 flash branco
    int         fundo = 0;      // 0 noite, 1 vermelho escuro, 2 preto, 3 sepia (passado)
    bool        cartao = false; // cartao de capitulo: quem = titulo, texto = subtitulo
    std::string video;          // slide de VIDEO: nome-base dos quadros em assets/ (<video>_f0001.jpg ... e <video>.ogg)
    int         quadros = 0;    // quantos quadros o video tem
    float       fps = 12.f;     // quadros por segundo em que foi convertido
};

inline Slide S(std::string quem, std::string texto, const char* img = nullptr, const char* img2 = nullptr, int fx = 0, int fundo = 0)
{
    Slide s; s.quem = std::move(quem); s.texto = std::move(texto); s.img = img; s.img2 = img2; s.fx = fx; s.fundo = fundo;
    return s;
}
inline Slide N(std::string texto, const char* img = nullptr, const char* img2 = nullptr, int fx = 0, int fundo = 0) { return S("", std::move(texto), img, img2, fx, fundo); }
inline Slide Cartao(std::string titulo, std::string sub, int fundo = 2)
{
    Slide s; s.quem = std::move(titulo); s.texto = std::move(sub); s.fundo = fundo; s.cartao = true;
    return s;
}

// Slide de video em tela cheia: Video("cap3_ritual", 888, 12.f). Enter pula depois de 3 s. A musica de antes volta no fim.
inline Slide Video(std::string base, int quadros, float fps = 12.f)
{
    Slide s; s.video = std::move(base); s.quadros = quadros; s.fps = fps; s.fundo = 2;
    return s;
}

// Proporcao (largura/altura) dos sprites usados.
inline float proporcao(const std::string& img)
{
    if (img == "ocultista_rosto.png") return 1.f;
    if (img == "ocultista.png") return 16.f / 24.f;
    if (img.rfind("retrato_", 0) == 0) return 1.f;
    return 16.f / 20.f;
}

class Cinema : public easyrpg::Script
{
protected:
    static constexpr float kCartao = 4.5f;
    std::vector<Slide>    slides_;
    std::function<void()> fim_;
    int                   idx_ = -1;
    float                 t_ = 0.f;

    std::string           vAntes_;
    bool                  vAntesLoop_ = true;
    float                 vAntesVol_ = 100.f;
    int                   vUlt_ = -1;

    static std::string vNome(const std::string& base, int i)
    {
        char b[24];
        std::snprintf(b, sizeof b, "_f%04d.jpg", i + 1);
        return base + b;
    }
    void iniciarVideo(const Slide& s)
    {
        vAntes_ = currentMusic(); vAntesLoop_ = currentMusicLoops(); vAntesVol_ = musicVolume();
        stopMusic();
        playMusic(s.video + ".ogg", false, 100.f);
        vUlt_ = -1;
    }
    void terminarVideo(const Slide& s)
    {
        stopMusic();
        if (vUlt_ >= 0) game().resources().unload(vNome(s.video, vUlt_)); // nao deixa os quadros na memoria
        vUlt_ = -1;
        if (!vAntes_.empty()) playMusic(vAntes_, vAntesLoop_, vAntesVol_); // volta a trilha que tocava antes
        vAntes_.clear();
    }

    bool cinemaAtivo() const { return idx_ >= 0; }

    void tocar(std::vector<Slide> s, std::function<void()> fim = nullptr)
    {
        if (s.empty()) { if (fim) fim(); return; }
        slides_ = std::move(s); fim_ = std::move(fim);
        idx_ = 0; t_ = 0.f;
        hideText("dica");
        pauseGame(true);
        som();
    }

    void som()
    {
        if (!slides_[idx_].video.empty()) { iniciarVideo(slides_[idx_]); return; }
        const int fx = slides_[idx_].fx;
        if (fx == 1 || fx == 3) playSound("blip.wav", 100.f, 0.4f);
    }

    void proximo()
    {
        if (!slides_[idx_].video.empty()) terminarVideo(slides_[idx_]);
        ++idx_; t_ = 0.f;
        if (idx_ >= static_cast<int>(slides_.size()))
        {
            idx_ = -1;
            pauseGame(false);
            auto f = std::move(fim_);
            fim_ = nullptr;
            if (f) f();
            return;
        }
        som();
    }

    // Quebra o texto em linhas que cabem em "largura".
    std::vector<std::string> quebrar(const std::string& txt, float largura, float esc)
    {
        std::vector<std::string> out;
        std::string linha, palavra;
        for (char c : txt + " ")
        {
            if (c != ' ') { palavra += c; continue; }
            if (!linha.empty() && canvas().textWidth(linha + " " + palavra, esc) > largura) { out.push_back(linha); linha = palavra; }
            else linha += (linha.empty() ? "" : " ") + palavra;
            palavra.clear();
        }
        if (!linha.empty()) out.push_back(linha);
        return out;
    }

    // Chame no onUI do script. Desenha o slide atual e trata ENTER.
    void cinemaUI(float dt)
    {
        if (idx_ < 0) return;
        t_ += dt;
        const Slide& s = slides_[idx_];
        const Vec2   sz = screenSize();
        const float  e = std::max(1.f, canvas().textScale());
        const auto   al = [](float v) { return static_cast<std::uint8_t>(std::clamp(v, 0.f, 1.f) * 255.f); };
        static const easyrpg::UiColor fundos[4] = {{8, 8, 18, 255}, {44, 4, 8, 255}, {0, 0, 0, 255}, {30, 22, 14, 255}};
        const bool enter = keyPressed(Key::Enter) || keyPressed(Key::Space);

        drawRect(0, 0, sz.x, sz.y, fundos[std::clamp(s.fundo, 0, 3)]);

        if (!s.video.empty()) // slide de video: quadros JPG em tela cheia, no ritmo do fps
        {
            const int   i = std::clamp(static_cast<int>(t_ * s.fps), 0, std::max(0, s.quadros - 1));
            const float w = std::min(sz.x, sz.y * 16.f / 9.f), h = w * 9.f / 16.f;
            drawImage(vNome(s.video, i), (sz.x - w) / 2.f, (sz.y - h) / 2.f, w, h);
            if (vUlt_ >= 0 && vUlt_ != i) game().resources().unload(vNome(s.video, vUlt_));
            vUlt_ = i;
            if (t_ * s.fps >= static_cast<float>(s.quadros) || (t_ > 3.f && enter)) proximo();
            return;
        }
        const auto centro = [&](const std::string& t, float y, float esc, easyrpg::UiColor c)
        { drawText(t, (sz.x - canvas().textWidth(t, esc)) / 2.f, y, c, esc); };

        if (s.cartao)
        {
            const float f = t_ < 1.f ? t_ : (t_ > kCartao - 1.f ? kCartao - t_ : 1.f);
            centro(s.quem, sz.y * 0.38f, e * 3.f, {205, 205, 210, al(f)});
            centro(s.texto, sz.y * 0.38f + e * 40.f, e * 2.f, {200, 60, 60, al(f - 0.2f)});
            if (t_ >= kCartao || (t_ > 0.8f && enter)) proximo();
            return;
        }

        // sprites
        const float H = sz.y * 0.40f, y0 = sz.y * 0.13f + std::sin(t_ * 2.f) * 3.f;
        const float tremor = s.fx == 2 ? std::sin(t_ * 70.f) * 5.f * std::max(0.f, 1.f - t_ / 0.8f) : 0.f;
        const auto  sprite = [&](const char* img, float cx)
        {
            if (!img) return;
            const float W = H * proporcao(img);
            drawImage(img, cx - W / 2.f + tremor, y0, W, H);
        };
        sprite(s.img, s.img2 ? sz.x * 0.30f : sz.x * 0.5f);
        sprite(s.img2, sz.x * 0.70f);

        // clarao
        if (s.fx == 1) drawRect(0, 0, sz.x, sz.y, {200, 20, 20, al((1.f - t_ / 0.6f) * 0.7f)});
        if (s.fx == 3) drawRect(0, 0, sz.x, sz.y, {255, 255, 255, al(1.f - t_ / 0.8f)});
        if (t_ < 0.2f && s.fx != 1 && s.fx != 3) drawRect(0, 0, sz.x, sz.y, {0, 0, 0, al(1.f - t_ / 0.2f)}); // fade curto

        // faixas de cinema
        drawRect(0, 0, sz.x, sz.y * 0.07f, {0, 0, 0, 255});

        // caixa de texto
        const float bx = sz.x * 0.08f, bw = sz.x * 0.84f, by = sz.y * 0.64f, bh = sz.y * 0.30f;
        drawRect(bx, by, bw, bh, {10, 10, 16, 240}, {200, 190, 170, 255}, 2);
        float esc = e;
        std::vector<std::string> linhas = quebrar(s.texto, bw - 32.f, esc);
        const float topo = s.quem.empty() ? 14.f : 14.f + canvas().textHeight(e) * 1.8f;
        for (int k = 0; k < 4 && static_cast<float>(linhas.size()) * canvas().textHeight(esc) * 1.5f > bh - topo - 14.f; ++k)
        {
            esc *= 0.85f; // texto grande demais: encolhe para nao sair da caixa
            linhas = quebrar(s.texto, bw - 32.f, esc);
        }
        if (!s.quem.empty())
        {
            easyrpg::UiColor c{235, 205, 120, 255};
            if (s.quem == "Aren") c = {110, 170, 255, 255};
            else if (s.quem == "Mira") c = {255, 140, 180, 255};
            else if (s.quem == "???" || s.quem == "Padre") c = {210, 70, 70, 255};
            drawText(s.quem, bx + 16.f, by + 10.f, c, e);
        }
        const size_t total = s.texto.size(), mostrar = std::min(total, static_cast<size_t>(t_ * 45.f));
        size_t       restante = mostrar;
        const float  alt = canvas().textHeight(esc) * 1.5f;
        for (size_t i = 0; i < linhas.size() && restante > 0; ++i)
        {
            const std::string parte = linhas[i].substr(0, std::min(restante, linhas[i].size()));
            drawText(parte, bx + 16.f, by + topo + static_cast<float>(i) * alt, {235, 230, 220, 255}, esc);
            restante -= std::min(restante + 1, linhas[i].size() + 1); // +1 = o espaco da quebra
        }
        const bool completo = mostrar >= total;
        if (completo) drawText("ENTER", bx + bw - 16.f - canvas().textWidth("ENTER", e), by + bh - 12.f - canvas().textHeight(e), {150, 150, 160, al(0.5f + 0.5f * std::sin(t_ * 5.f))}, e);
        if (enter)
        {
            if (!completo) t_ = static_cast<float>(total) / 45.f + 0.01f;
            else proximo();
        }
    }
};
} // namespace cap3
