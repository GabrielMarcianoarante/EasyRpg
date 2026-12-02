// Homem Estranho: ele so observa de longe. Se voce chega perto (ou o encara por alguns segundos), a tela da um
// "bug" preto e ele some. Depois de um tempo reaparece em outro ponto distante. Nao fala nem bloqueia o caminho.
// Pontos de observacao: edite a lista "pontos" abaixo (coordenadas da cena vila_esquerda).
#include <EasyRPG.hpp>

class Estranho : public easyrpg::Script
{
    enum class Estado { Vendo, Glitch, Oculto };

    static constexpr float kPerto = 110.f;   // chegou perto: some
    static constexpr float kVista = 250.f;   // dentro desta distancia ele "te ve" (e voce a ele)
    static constexpr float kEncarar = 3.0f;  // segundos sendo visto antes de sumir
    static constexpr float kGlitch = 0.9f;   // duracao do bug na tela

    const std::vector<Vec2> pontos = {{96.f, 178.f}, {40.f, 56.f}, {60.f, 330.f}, {170.f, 240.f}, {190.f, 370.f}};
    Estado estado = Estado::Vendo;
    float  tg = 0.f, oculto = 0.f, visto = 0.f;
    int    ponto = 0;
    bool   falar = false;

    float distancia() const
    {
        const Sprite p = find("player");
        if (!p) return 9999.f;
        const Vec2 a = p.position(), b = self.position();
        return std::hypot(a.x - b.x, a.y - b.y);
    }

    void aparecer(int i)
    {
        ponto = i;
        value("estranho_ponto") = i;
        self.setPosition(pontos[static_cast<size_t>(i)]);
        self.entity().setVisible(true);
        estado = Estado::Vendo;
        visto = 0.f;
    }

    // Escolhe um ponto longe do jogador; -1 se nao houver.
    int escolher()
    {
        std::vector<int> ok;
        const Sprite p = find("player");
        for (int i = 0; i < static_cast<int>(pontos.size()); ++i)
        {
            if (i == ponto || !p) continue;
            const Vec2 q = p.position(), s = pontos[static_cast<size_t>(i)];
            if (std::hypot(q.x - s.x, q.y - s.y) > kVista + 40.f) ok.push_back(i);
        }
        if (ok.empty()) return -1;
        return ok[static_cast<size_t>(randomInt(0, static_cast<int>(ok.size()) - 1))];
    }

    void onStart() override
    {
        self.setSolid(false);
        const int i = std::clamp(value("estranho_ponto"), 0, static_cast<int>(pontos.size()) - 1);
        aparecer(i);
        if (distancia() < kVista) { self.entity().setVisible(false); estado = Estado::Oculto; oculto = 6.f; }
    }

    void onUpdate(float dt) override
    {
        self.setLayer(10 + static_cast<int>(self.position().y) + 20);
        if (estado == Estado::Vendo)
        {
            const float d = distancia();
            if (d < kVista)
            {
                if (!value("estranho_visto")) { value("estranho_visto") = 1; message("Alguem esta parado la longe, te observando...", 3.5f); }
                visto += dt;
            }
            else visto = std::max(0.f, visto - dt);
            if (d < kPerto || visto > kEncarar) { estado = Estado::Glitch; tg = 0.f; playSound("blip.wav", 100.f, 0.3f); }
        }
        else if (estado == Estado::Glitch)
        {
            tg += dt;
            if (tg >= 0.5f && self.entity().visible()) self.entity().setVisible(false);
            if (tg >= kGlitch)
            {
                estado = Estado::Oculto;
                oculto = 18.f + 14.f * randomFloat();
                value("estranho_vezes") += 1; // a dupla reage a cada aparicao (Momentos)
                if (!value("p_estranho")) { value("p_estranho") = 1; falar = true; }
            }
        }
        else
        {
            if (falar && !dialogueOpen()) { falar = false; say("Ele sumiu. Como se nunca tivesse estado ali."); }
            oculto -= dt;
            if (oculto <= 0.f) { const int i = escolher(); if (i >= 0) aparecer(i); }
        }
    }

    void onUI(float) override
    {
        if (estado != Estado::Glitch) return;
        const Vec2 t = screenSize();
        const float k = std::min(1.f, tg / 0.45f), s = std::max(1.f, canvas().textScale());
        const int barras = 6 + static_cast<int>(26.f * k);
        for (int i = 0; i < barras; ++i) // faixas pretas e rasgos de cor
        {
            const float y = randomFloat() * t.y, h = (2.f + randomFloat() * 14.f) * s, x = (randomFloat() - 0.3f) * t.x * 0.3f;
            drawRect(x, y, t.x, h, {0, 0, 0, 255});
            if (chance(0.35f)) drawRect(x + (randomFloat() - 0.5f) * 40.f * s, y, t.x * (0.2f + randomFloat() * 0.6f), std::max(1.f, h * 0.25f),
                                        chance(0.5f) ? easyrpg::UiColor{255, 30, 30, 170} : easyrpg::UiColor{40, 230, 255, 140});
        }
        if (tg > 0.38f && tg < 0.66f) drawRect(0, 0, t.x, t.y, {0, 0, 0, 255}); // pico: tela preta
        if (tg >= 0.66f) // some o bug
        {
            const float a = 1.f - (tg - 0.66f) / (kGlitch - 0.66f);
            drawRect(0, 0, t.x, t.y, {0, 0, 0, static_cast<std::uint8_t>(std::clamp(a, 0.f, 1.f) * 255.f)});
        }
    }
};

EASYRPG_SCRIPT(Estranho)
