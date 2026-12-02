// Tela de inicio estilo jogo profissional. Fica na cena "titulo" (scenes/titulo.json), a primeira do jogo.
// O fundo do menu e o proprio mapa da praca (tilemaps da cena titulo), escurecido por aqui; o Estranho e a entidade "strange".
// Sequencia: 1) logo do estudio  2) aviso e creditos  3) carregando (com dicas)  4) menu principal.
// Enter/Espaco pula a etapa atual. Musica: assets/titulo.wav (ou .ogg; se nao existir, so aparece um aviso).
// >>> Troque os nomes nas constantes abaixo. <<<
#include <EasyRPG.hpp>

#include <vector>

class TelaInicio : public easyrpg::Script
{
    static constexpr const char* kPrimeiraCena = "mansao";
    static constexpr const char* kEstudio1 = "BROTHERS BROS";
    static constexpr const char* kEstudio2 = "STUDIO";
    static constexpr const char* kSigla = "BB";
    static constexpr const char* kJogo1 = "O SINO";   // titulo em duas linhas
    static constexpr const char* kJogo2 = "CALADO";
    static constexpr const char* kSubtitulo = "NINGUEM FICA SOZINHO";
    static constexpr const char* kRodape = "(c) Brothers Bros Studio. Todos os direitos reservados.";
    static constexpr const char* kVersao = "Capitulo 1  -  v0.5";
    static constexpr const char* kMusica = "titulo.wav";
    static constexpr float kDurEstudio = 4.2f; // segundos de cada etapa da abertura
    static constexpr float kDurAviso = 6.0f;
    static constexpr float kDurCarga = 5.0f;

    using Cor = easyrpg::UiColor;
    float tempo = 0.f, fade = 0.f, entrada = 0.f, raio = 0.f, figura = 0.f, lampada = 1.f, glitch = 0.f;
    int   cursor = 0, cursorAntes = -1, destino = -1;
    float selecao = 0.f;
    bool  musica = false;
    Vec2  mouseAntes;

    static std::uint8_t a8(float v) { return static_cast<std::uint8_t>(std::clamp(v, 0.f, 1.f) * 255.f); }
    static float        hash(int i, int k)
    {
        const float v = std::sin(static_cast<float>(i) * 12.9898f + static_cast<float>(k) * 78.233f) * 43758.5453f;
        return v - std::floor(v);
    }
    static float suave(float p) { p = std::clamp(p, 0.f, 1.f); return p * p * (3.f - 2.f * p); }
    // Opacidade de uma etapa: sobe em 'ent' s, fica, desce em 'sai' s.
    static float alfaEtapa(float u, float dur, float ent, float sai) { return std::clamp(std::min(u / ent, (dur - u) / sai), 0.f, 1.f); }

    float larg(const std::string& s, float esc) { return canvas().textWidth(s, esc); }
    float larguraEsp(const std::string& s, float esc, float tr)
    {
        float w = 0.f;
        for (char ch : s) w += larg(std::string(1, ch), esc) + tr;
        return w - tr;
    }
    void textoEsp(const std::string& s, float x, float y, float esc, float tr, Cor c)
    {
        for (char ch : s) { drawText(std::string(1, ch), x, y, c, esc); x += larg(std::string(1, ch), esc) + tr; }
    }
    void centroEsp(const std::string& s, float y, float esc, float tr, Cor c) { textoEsp(s, (screenSize().x - larguraEsp(s, esc, tr)) / 2.f, y, esc, tr, c); }
    void centro(const std::string& s, float y, float esc, Cor c) { drawText(s, (screenSize().x - larg(s, esc)) / 2.f, y, c, esc); }
    // Texto centralizado que encolhe se nao couber na tela.
    void centroAjustado(const std::string& s, float y, float esc, Cor c)
    {
        const float maxW = screenSize().x * 0.88f;
        while (esc > 1.f && larg(s, esc) > maxW) esc -= 0.25f;
        centro(s, y, esc, c);
    }

    void onStart() override
    {
        self.setSolid(false);
        hideText("dica");
        cameraZoom(kZoom);
        if (Sprite e = find("strange")) e.entity().setVisible(false);
        tempo = 0.f; fade = 0.f; entrada = 0.f; figura = 0.f; destino = -1; musica = false;
        cursor = hasSave(1) ? 1 : 0;
    }

    // ---------- primitivas ----------
    void disco(float cx, float cy, float r, Cor c) { elipse(cx, cy, r, r, c); }
    void elipse(float cx, float cy, float rx, float ry, Cor c)
    {
        const int n = 20;
        for (int i = 0; i < n; ++i)
        {
            const float k = (static_cast<float>(i) + 0.5f) / static_cast<float>(n) * 2.f - 1.f;
            const float w = rx * std::sqrt(std::max(0.f, 1.f - k * k));
            drawRect(cx - w, cy + k * ry, 2.f * w, 2.f * ry / static_cast<float>(n) + 1.f, c);
        }
    }
    // ---------- efeitos de filme (valem em todas as etapas) ----------
    void filme(const Vec2 t, float forca, bool linhas = true)
    {
        const float u = std::max(1.f, std::round(t.y / 320.f));
        const int   q = static_cast<int>(tempo * 24.f);
        for (int i = 0; i < 140; ++i) // granulacao
            drawRect(hash(i, q) * t.x, hash(i, q + 500) * t.y, u, u, {255, 255, 255, a8(0.05f * forca * hash(i, q + 900))});
        for (float y = 0.f; linhas && y < t.y; y += u * 3.f) // linhas de varredura
            drawRect(0, y, t.x, u, {0, 0, 0, a8(0.10f * forca)});
        const int borda = 18; // vinheta
        for (int i = 0; i < borda; ++i)
        {
            const float al = 0.85f * (1.f - static_cast<float>(i) / borda), w = t.x * 0.10f / borda, h = t.y * 0.10f / borda;
            drawRect(w * static_cast<float>(i), 0, w + 1.f, t.y, {0, 0, 0, a8(al * forca)});
            drawRect(t.x - w * static_cast<float>(i + 1), 0, w + 1.f, t.y, {0, 0, 0, a8(al * forca)});
            drawRect(0, h * static_cast<float>(i), t.x, h + 1.f, {0, 0, 0, a8(al * 0.7f * forca)});
            drawRect(0, t.y - h * static_cast<float>(i + 1), t.x, h + 1.f, {0, 0, 0, a8(al * 0.7f * forca)});
        }
    }

    // ---------- etapa 1: logo do estudio ----------
    void etapaEstudio(const Vec2 t, float u)
    {
        drawRect(0, 0, t.x, t.y, {0, 0, 0, 255});
        const float s = std::max(1.f, canvas().textScale());
        const float piscar = 0.93f + 0.07f * std::sin(tempo * 40.f);
        const float al = alfaEtapa(u, kDurEstudio, 1.0f, 0.9f) * piscar;
        const float cx = t.x / 2.f, cy = t.y * 0.36f, q = s * 44.f;
        // emblema: moldura com cantos vazados e sigla
        const Cor verm{200, 40, 48, a8(al)};
        drawRect(cx - q / 2.f, cy - q / 2.f, q, q, {0, 0, 0, 0}, verm, s * 1.5f);
        drawRect(cx - q * 0.2f, cy - q / 2.f - s, q * 0.4f, s * 3.f, {0, 0, 0, a8(al)});       // abre a moldura no topo e na base
        drawRect(cx - q * 0.2f, cy + q / 2.f - s * 2.f, q * 0.4f, s * 3.f, {0, 0, 0, a8(al)});
        const float es = s * 3.f, tr = es * 0.5f, sw = larguraEsp(kSigla, es, tr);
        textoEsp(kSigla, cx - sw / 2.f, cy - canvas().textHeight(es) / 2.f, es, tr, {240, 240, 245, a8(al)});
        // nome
        float e1 = s * 4.f;
        while (e1 > s && larguraEsp(kEstudio1, e1, e1 * 0.45f) > t.x * 0.8f) e1 -= 0.5f;
        const float ny = cy + q / 2.f + s * 16.f, nw = larguraEsp(kEstudio1, e1, e1 * 0.45f);
        centroEsp(kEstudio1, ny, e1, e1 * 0.45f, {238, 238, 244, a8(al)});
        const float linhaK = suave(u / 1.6f);
        drawRect(cx - nw / 2.f * linhaK, ny + e1 * 10.f, nw * linhaK, s * 1.5f, {200, 40, 48, a8(al)});
        const float e2 = e1 * 0.55f;
        centroEsp(kEstudio2, ny + e1 * 12.f, e2, e2 * 1.6f, {200, 40, 48, a8(al)});
        centroEsp("APRESENTA", t.y * 0.80f, s, s * 4.f, {140, 142, 156, a8(al * 0.9f)});
        filme(t, 1.f);
    }

    // ---------- etapa 2: aviso e creditos ----------
    void etapaAviso(const Vec2 t, float u)
    {
        drawRect(0, 0, t.x, t.y, {0, 0, 0, 255});
        const float s = std::max(1.f, canvas().textScale());
        const float al = alfaEtapa(u, kDurAviso, 0.9f, 0.9f);
        const Cor   verm{200, 40, 48, a8(al)}, txt{196, 198, 210, a8(al)};
        float y = t.y * 0.15f;
        centroEsp("AVISO", y, s * 3.f, s * 6.f, verm);
        y += s * 3.f * 8.f + s * 8.f;
        drawRect(t.x / 2.f - s * 40.f, y, s * 80.f, s, verm);
        y += s * 16.f;
        const std::string linhas[4] = {"Este jogo e uma obra de ficcao. Nomes, personagens, lugares e",
                                       "acontecimentos sao imaginarios; qualquer semelhanca e coincidencia.",
                                       "Contem cenas de terror, tensao psicologica e imagens perturbadoras.",
                                       "Pode conter luzes piscantes. Jogue em um ambiente confortavel e faca pausas."};
        float esc = s * 1.5f; // mesma escala nas 4 linhas
        for (const auto& l : linhas)
            while (esc > 1.f && larg(l, esc) > t.x * 0.88f) esc -= 0.25f;
        const float lh = esc * 8.f * 1.9f;
        centro(linhas[0], y, esc, txt);
        centro(linhas[1], y + lh, esc, txt);
        centro(linhas[2], y + lh * 2.5f, esc, txt);
        centro(linhas[3], y + lh * 3.5f, esc, txt);
        const float a2 = suave((u - 1.4f) / 1.0f) * al; // creditos entram depois
        const float by = t.y * 0.70f;
        drawRect(t.x / 2.f - s * 40.f, by - s * 12.f, s * 80.f, s, {70, 72, 86, a8(a2)});
        centroEsp("DESENVOLVIDO POR", by, s, s * 4.f, {120, 122, 138, a8(a2)});
        centroEsp(std::string(kEstudio1) + " " + kEstudio2, by + s * 14.f, s * 2.f, s * 5.f, {236, 236, 242, a8(a2)});
        centro("Feito com a EasyRPG Engine  -  C++ / SFML", by + s * 14.f + s * 2.f * 8.f + s * 12.f, s, {120, 122, 138, a8(a2)});
        centro("Jogo em desenvolvimento  -  o conteudo pode mudar", by + s * 14.f + s * 2.f * 8.f + s * 12.f + s * 8.f + s * 6.f, s, {90, 92, 108, a8(a2)});
        filme(t, 1.f);
    }

    // ---------- etapa 3: carregando ----------
    void etapaCarga(const Vec2 t, float u)
    {
        static const char* dicas[5] = {
            "Examine tudo que puder (E). Nem toda pista esta a vista.",
            "Aperte TAB para rever as pistas e os papeis que voce ja leu.",
            "Aperte C para combinar itens da mochila. Aperte I para abri-la.",
            "Anote os codigos. Quase tudo nesta vila esta ligado a alguma coisa.",
            "Nem tudo que se move e real. Nem tudo que fica parado e seguro."};
        drawRect(0, 0, t.x, t.y, {3, 4, 6, 255});
        const float s = std::max(1.f, canvas().textScale());
        const float al = alfaEtapa(u, kDurCarga, 0.6f, 0.7f);
        {
            const float q = s * 30.f, cx = t.x / 2.f, cy = t.y * 0.24f, pu = 0.55f + 0.45f * std::sin(tempo * 2.4f);
            drawRect(cx - q / 2.f, cy - q / 2.f, q, q, {0, 0, 0, 0}, {200, 40, 48, a8(al * 0.5f * pu)}, s);
            const float es = s * 2.f, tr = es * 0.5f, sw = larguraEsp(kSigla, es, tr);
            textoEsp(kSigla, cx - sw / 2.f, cy - canvas().textHeight(es) / 2.f, es, tr, {220, 222, 232, a8(al * 0.6f)});
        }
        const float p = suave(u / kDurCarga);
        const int   n = std::min(4, static_cast<int>(u / (kDurCarga / 5.f)));
        const float ta = suave(std::fmod(u, kDurCarga / 5.f) / 0.5f) * std::min(1.f, (kDurCarga / 5.f - std::fmod(u, kDurCarga / 5.f)) / 0.5f + 0.4f);
        { // vultos do jogo piscam por um instante no escuro (susto subliminar)
            static const char* vultos[6] = {"strange.png", "fantasma.png", "cultista.png", "esqueleto.png", "corvo.png", "viuva.png"};
            static const float alt[6] = {1.250f, 1.250f, 1.250f, 1.250f, 1.000f, 1.250f};
            const float per = 1.25f, ph = std::fmod(u, per);
            const int   k = static_cast<int>(u / per);
            if (u > 0.9f && ph < 0.12f && k > 0)
            {
                const int   i = (k * 5 + 1) % 6;
                const float e = s * 10.f, w = 16.f * e, x = t.x * (0.14f + 0.62f * hash(k, 91)), y = t.y * 0.12f + t.y * 0.22f * hash(k, 92);
                const float a = 1.f - ph / 0.12f;
                drawImage(vultos[i], x, y, w, w * alt[i], {255, 255, 255, a8(0.55f * a * al)});
                drawRect(0, y + w * alt[i] * hash(k, 93), t.x, s * 2.f, {200, 40, 48, a8(0.35f * a * al)});
            }
        }
        centroEsp("DICA", t.y * 0.43f, s, s * 5.f, {200, 40, 48, a8(al * 0.9f)});
        centroAjustado(dicas[n], t.y * 0.43f + s * 8.f + s * 10.f, s * 1.5f, {190, 192, 206, a8(al * std::min(1.f, ta))});
        // barra
        const float x0 = t.x * 0.09f, x1 = t.x * 0.91f, y = t.y * 0.855f, w = x1 - x0;
        drawRect(x0, y, w, s * 2.f, {40, 42, 52, a8(al)});
        drawRect(x0, y, w * p, s * 2.f, {200, 40, 48, a8(al)});
        drawRect(x0 + w * p - s * 6.f, y - s * 0.5f, s * 6.f, s * 3.f, {255, 120, 120, a8(al * 0.8f)});
        std::string pts(static_cast<std::size_t>(static_cast<int>(tempo * 2.5f) % 4), '.');
        drawText("CARREGANDO" + pts, x0, y - s * 8.f - s * 8.f, {170, 172, 186, a8(al)}, s * 1.5f);
        const std::string pc = std::to_string(static_cast<int>(p * 100.f)) + "%";
        drawText(pc, x1 - larg(pc, s * 1.5f), y - s * 8.f - s * 8.f, {170, 172, 186, a8(al)}, s * 1.5f);
        filme(t, 1.f);
    }

    // ---------- fundo do menu: o proprio mapa do jogo (cena "titulo"), escurecido, com luzes e o Estranho ----------
    static constexpr float kZoom = 3.f;
    const std::vector<Vec2> luzes = {{384.f, 310.f}, {224.f, 294.f}, {160.f, 326.f}};           // lampioes (coordenadas do mapa)
    const std::vector<Vec2> janelas = {{448.f, 334.f}, {496.f, 334.f}, {80.f, 334.f}, {128.f, 334.f}};
    const std::vector<Vec2> esconderijos = {{398.f, 304.f}, {452.f, 372.f}, {214.f, 348.f}};   // onde o Estranho espia

    Vec2 aParaTela(Vec2 w, const Vec2 t)
    {
        const auto& c = game().camera();
        return {(w.x - c.center.x) * c.zoom + t.x / 2.f, (w.y - c.center.y) * c.zoom + t.y / 2.f};
    }
    void brilho(const Vec2 t, Vec2 mundo, float raioMundo, float forca, Cor cor)
    {
        const Vec2  p = aParaTela(mundo, t);
        const float r = raioMundo * game().camera().zoom;
        for (int g = 6; g >= 1; --g)
            elipse(p.x, p.y, r * static_cast<float>(g) / 6.f, r * static_cast<float>(g) / 6.f, {cor.r, cor.g, cor.b, a8(0.045f * forca * entrada)});
    }

    void ambiente(const Vec2 t)
    {
        const float u = std::max(1.f, std::round(t.y / 320.f));
        cameraLookAt(334.f + 14.f * std::sin(tempo * 0.08f), 392.f); // deriva lenta da camera
        drawRect(0, 0, t.x, t.y, {3, 5, 15, 150});                      // noite sobre o mapa
        for (std::size_t i = 0; i < luzes.size(); ++i)
        {
            const float f = i == 0 ? lampada : 0.88f + 0.12f * std::sin(tempo * 2.1f + static_cast<float>(i) * 2.f);
            brilho(t, luzes[i], 22.f, f, {255, 190, 110});
        }
        for (std::size_t i = 0; i < janelas.size(); ++i)
        {
            const float f = 0.7f + 0.3f * std::sin(tempo * (1.4f + static_cast<float>(i) * 0.5f) + static_cast<float>(i));
            brilho(t, janelas[i], 9.f, f, {255, 170, 70});
        }
        // o Estranho: a cada 14 s a luz do poste falha e ele aparece, bem perto, e some
        if (Sprite e = find("strange"))
        {
            const int idx = static_cast<int>(tempo / 14.f) % static_cast<int>(esconderijos.size());
            e.setPosition(esconderijos[static_cast<std::size_t>(idx)]);
            e.entity().setVisible(figura > 0.5f);
        }
        if (raio > 0.f) drawRect(0, 0, t.x, t.y, {200, 220, 240, a8(raio * 0.30f)});
        if (glitch > 0.f) // falha de imagem
            for (int i = 0; i < 6; ++i)
            {
                const float gy = hash(i, static_cast<int>(tempo * 30.f)) * t.y, gh = u * (2.f + 6.f * hash(i, 77));
                drawRect(0, gy, t.x, gh, i % 2 ? Cor{0, 0, 0, a8(0.85f * glitch)} : Cor{200, 40, 48, a8(0.25f * glitch)});
            }
        for (int i = 0; i < 24; ++i) // sombra a esquerda: o texto precisa ler bem
            drawRect(t.x * 0.60f * static_cast<float>(i) / 24.f, 0, t.x * 0.60f / 24.f + 1.f, t.y, {0, 0, 0, a8(0.80f * std::pow(1.f - static_cast<float>(i) / 24.f, 1.6f) * entrada)});
        drawRect(0, 0, t.x, t.y, {0, 0, 0, a8(1.f - entrada)}); // entra vindo do preto
        filme(t, 0.55f, false);
        drawRect(0, 0, t.x, t.y * 0.09f, {0, 0, 0, 255}); // faixas de cinema
        drawRect(0, t.y * 0.91f, t.x, t.y * 0.09f + 1.f, {0, 0, 0, 255});
    }

    // Sino em pixel art (12x12). O "sino calado" nao tem badalo e tem uma rachadura.
    // O=contorno G=ouro H=brilho S=sombra K=rachadura
    void sino(float x, float y, float p, float al)
    {
        static const char* m[12] = {"....OOOO....", "....OGGO....", "...OGGGGO...", "..OGHGGGSO..", "..OGHGKGSO..", "..OGHGKGSO..",
                                    ".OGGHGGKGSSO", ".OGGHGGKGSSO", ".OGGGGKGGSSO", "OGGGGGGGGGSO", "OOOOOOOOOOOO", ".OSSSSSSSSO."};
        for (int r = 0; r < 12; ++r)
            for (int c = 0; c < 12; ++c)
            {
                const char ch = m[r][c];
                Cor        k{0, 0, 0, 255};
                if (ch == 'O') k = {38, 26, 14, 255};
                else if (ch == 'G') k = {226, 170, 66, 255};
                else if (ch == 'H') k = {255, 232, 160, 255};
                else if (ch == 'S') k = {150, 100, 38, 255};
                else if (ch == 'K') k = {22, 14, 8, 255};
                else continue;
                drawRect(x + static_cast<float>(c) * p, y + static_cast<float>(r) * p, p, p, {k.r, k.g, k.b, a8(al)});
            }
    }

    void logo(const Vec2 t)
    {
        const float s = std::max(1.f, canvas().textScale());
        float       esc = s * 9.f;
        const float maxW = t.x * 0.30f;
        while (esc > s && std::max(larguraEsp(kJogo1, esc, esc * 0.3f), larguraEsp(kJogo2, esc, esc * 0.3f)) > maxW) esc -= 0.5f;
        const float tr = esc * 0.3f, x = t.x * 0.09f, y = t.y * 0.17f + (1.f - entrada) * -14.f;
        const float linha = esc * 9.5f, w = std::max(larguraEsp(kJogo1, esc, tr), larguraEsp(kJogo2, esc, tr));
        const float degrau = std::max(1.f, std::round(esc * 0.4f)); // sombra "dura", de pixel
        const bool  falha = raio > 0.3f || glitch > 0.f;
        for (int k = 0; k < 2; ++k)
        {
            const char* txt = k == 0 ? kJogo1 : kJogo2;
            const float yy = y + linha * static_cast<float>(k);
            if (falha)
            {
                textoEsp(txt, x - esc * 0.5f, yy, esc, tr, {255, 60, 70, a8(entrada * 0.6f)});
                textoEsp(txt, x + esc * 0.5f, yy, esc, tr, {60, 220, 255, a8(entrada * 0.5f)});
            }
            textoEsp(txt, x + degrau, yy + degrau, esc, tr, {8, 8, 24, a8(entrada)});
            textoEsp(txt, x, yy, esc, tr, {236, 236, 248, a8(entrada)});
        }
        // sino ao lado do titulo, balancando em degraus (como num jogo de 8 bits)
        const float p = std::max(2.f, std::round(esc * 1.15f));
        const float bob = static_cast<float>(static_cast<int>(tempo * 1.2f) % 2) * std::max(1.f, std::floor(p * 0.5f));
        sino(x + w + esc * 2.5f, y + (linha * 2.f - esc * 1.5f - 12.f * p) / 2.f + bob, p, entrada);
        const float ly = y + linha * 2.f - esc * 0.6f;
        drawRect(x, ly, w, std::max(2.f, degrau * 0.6f), {226, 170, 66, a8(entrada)});
        float trs = s * 4.f;
        while (trs > s && larguraEsp(kSubtitulo, s * 1.5f, trs) > w) trs -= 0.25f;
        textoEsp(kSubtitulo, x, ly + s * 8.f, s * 1.5f, trs, {170, 176, 200, a8(entrada)});
    }

    // Triangulo de pixel apontando para a direita (cursor do menu).
    void seta(float x, float y, float p, Cor c)
    {
        for (int r = 0; r < 5; ++r) drawRect(x, y + static_cast<float>(r) * p, static_cast<float>(r < 3 ? r + 1 : 5 - r) * p, p, c);
    }

    // Retorna 0/1/2 quando escolhido.
    int menu(const Vec2 t)
    {
        static const char* nomes[3] = {"NOVO JOGO", "CONTINUAR", "SAIR"};
        const float s = std::max(1.f, canvas().textScale());
        const float esc = s * 2.f, rowH = esc * 11.f, pad = esc * 5.f, x = t.x * 0.09f, y0 = t.y * 0.52f;
        const float w = std::min(t.x * 0.30f, 330.f), h = rowH * 3.f + pad * 2.f, p = std::max(2.f, std::round(esc * 0.9f));
        const bool  ativo[3] = {true, hasSave(1), true};
        const Vec2  m = uiMouse();
        const bool  moveu = m.x != mouseAntes.x || m.y != mouseAntes.y;
        mouseAntes = m;
        int clicado = -1;
        if (destino < 0 && entrada > 0.8f)
        {
            if (keyPressed(Key::W) || keyPressed(Key::Up)) { do cursor = (cursor + 2) % 3; while (!ativo[cursor]); }
            if (keyPressed(Key::S) || keyPressed(Key::Down)) { do cursor = (cursor + 1) % 3; while (!ativo[cursor]); }
            for (int i = 0; i < 3; ++i)
            {
                const float top = y0 + pad + rowH * static_cast<float>(i);
                if (m.x >= x && m.x <= x + w && m.y >= top && m.y < top + rowH && ativo[i])
                {
                    if (moveu && cursor != i) { cursor = i; }
                    if (game().input().wasMousePressed(MouseButton::Left)) clicado = i;
                }
            }
            if (keyPressed(Key::Enter) || keyPressed(Key::Space) || keyPressed(Key::Z)) clicado = cursor;
        }
        // painel no mesmo estilo da caixa de dialogo do jogo
        drawRect(x, y0, w, h, {12, 14, 32, a8(0.92f * entrada)}, {225, 225, 250, a8(entrada)}, 2.f);
        for (int i = 0; i < 3; ++i)
        {
            const float top = y0 + pad + rowH * static_cast<float>(i), al = entrada;
            const bool  on = i == cursor;
            const float ty = top + (rowH - canvas().textHeight(esc)) / 2.f;
            if (on)
            {
                drawRect(x + 4.f, top, w - 8.f, rowH, {255, 214, 120, a8(0.10f * al)});
                const float dx = static_cast<float>(static_cast<int>(tempo * 4.f) % 2) * p;
                seta(x + pad * 0.7f + dx, top + (rowH - 5.f * p) / 2.f, p, {255, 218, 128, a8(al)});
            }
            const Cor c = !ativo[i] ? Cor{72, 76, 98, a8(al)} : on ? Cor{255, 218, 128, a8(al)} : Cor{150, 156, 186, a8(al)};
            textoEsp(nomes[i], x + pad + p * 4.f, ty, esc, esc * 0.6f, c);
        }
        if (!hasSave(1)) drawText("(nenhum jogo salvo)", x, y0 + h + 8.f, {96, 100, 124, a8(entrada)}, s);
        drawText("W/S ou mouse: escolher     Enter: confirmar", x, t.y * 0.91f - canvas().textHeight() - 10.f, {110, 114, 134, a8(entrada)}, s);
        return clicado;
    }

    void rodape(const Vec2 t)
    {
        const float al = entrada, s = std::max(1.f, canvas().textScale());
        const float y = t.y * 0.91f + (t.y * 0.09f - canvas().textHeight(s)) / 2.f;
        drawText(kRodape, 18.f, y, {120, 126, 146, a8(al)}, s);
        drawText(kVersao, t.x - canvas().textWidth(kVersao, s) - 18.f, y, {100, 104, 124, a8(al)}, s);
    }

    void onUI(float dt) override
    {
        tempo += dt;
        const Vec2  t = screenSize();
        const float fim0 = kDurEstudio, fim1 = fim0 + kDurAviso, fim2 = fim1 + kDurCarga;
        if (tempo < fim2 && (keyPressed(Key::Enter) || keyPressed(Key::Space))) tempo = tempo < fim0 ? fim0 : tempo < fim1 ? fim1 : fim2; // pula a etapa
        if (tempo < fim0) { etapaEstudio(t, tempo); return; }
        if (tempo < fim1) { etapaAviso(t, tempo - fim0); return; }
        if (tempo < fim2) { etapaCarga(t, tempo - fim1); return; }

        if (!musica) { musica = true; playMusicFadeIn(kMusica, 3.f, true, 80.f); }
        entrada = std::min(1.f, entrada + dt / 1.8f);
        const float ciclo = std::fmod(tempo, 12.f); // relampago: dois claroes a cada 12 s
        raio = (ciclo > 9.f && ciclo < 9.12f) ? 1.f : (ciclo > 9.28f && ciclo < 9.5f) ? 0.6f * (1.f - (ciclo - 9.28f) / 0.22f) : 0.f;
        // poste e vulto: a cada 14 s a luz falha e o vulto aparece no fim da rua
        const float c2 = std::fmod(tempo, 14.f);
        const int   q = static_cast<int>(tempo * 28.f);
        lampada = 1.f;
        if (c2 > 6.f && c2 < 6.1f) lampada = 0.1f;
        else if (c2 > 6.2f && c2 < 6.28f) lampada = 0.35f;
        else if (c2 > 6.6f && c2 < 8.6f) lampada = 0.12f + 0.3f * hash(q, 3);
        else if (c2 >= 8.6f && c2 < 8.7f) lampada = 0.05f;
        figura = (c2 > 6.8f && c2 < 8.4f) ? 1.f : 0.f;
        glitch = ((c2 > 6.75f && c2 < 6.95f) || (c2 > 8.4f && c2 < 8.5f)) ? 1.f : 0.f;
        selecao = (cursor == cursorAntes) ? selecao + dt : 0.f;
        cursorAntes = cursor;

        ambiente(t);
        logo(t);
        const int r = menu(t);
        rodape(t);

        if (destino < 0 && r >= 0)
        {
            if (r == 2) { quitGame(); return; }
            destino = r;
            fadeOutMusic(1.f);
        }
        if (destino >= 0)
        {
            fade = std::min(1.f, fade + dt);
            drawRect(0, 0, t.x, t.y, {0, 0, 0, a8(fade)});
            if (fade >= 1.f)
            {
                if (destino == 1 && hasSave(1)) loadGame(1);
                else changeScene(kPrimeiraCena);
                destino = -1; fade = 0.f;
            }
        }
    }
};

EASYRPG_SCRIPT(TelaInicio)
