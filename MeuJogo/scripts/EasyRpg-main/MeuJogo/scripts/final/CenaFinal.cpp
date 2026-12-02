// PRIVADO (so a cena "final"): cena final, sem boss. Fica na entidade "camera".
// Etapas: Strange Man e as 2 lapides -> camera passeia pelos lugares -> ENTER -> nota -> preto -> creditos -> titulo.
// Edite so os textos (kNota, kCreditos, kNomeDoJogo) e a musica (assets/final.ogg).
#include <EasyRPG.hpp>
#include <algorithm>
#include <cmath>

// [privado] classe isolada: pode ter o mesmo nome em outra cena.
namespace
{

class CenaFinal : public easyrpg::Script
{
    // ---- TEXTOS (sem acento: a fonte da engine nao tem) ----
    static constexpr const char* kNomeDoJogo = "AURORA"; // troque pelo nome do jogo
    static constexpr const char* kMusica = "final.ogg";  // coloque em assets/
    const std::vector<std::string> kNota = {
        "Para quem chegou ate aqui,",
        "",
        "Eu sei de tudo. Do que aconteceu na mansao,",
        "do que o padre fez na igreja e do que",
        "ficou enterrado sob esta terra.",
        "",
        "[ESCREVA A HISTORIA AQUI. Cada linha vira uma linha",
        "da nota. Quanto mais texto, mais ela sobe.]",
        "",
        "Voces dois voltarao. Sempre voltam.",
        "",
        "- O Homem Estranho"};
    const std::vector<std::string> kCreditos = {
        "Um jogo de", "SEU NOME", "", "Programacao", "SEU NOME", "", "Arte", "SEU NOME", "",
        "Musica", "NOME DA MUSICA", "", "Feito com a EasyRPG Engine", "", "Obrigado por jogar"};

    struct Parada { const char* nome; float x0, y0, x1, y1; };
    const std::vector<Parada> paradas = {
        {"A Mansao", 1164.f, 185.f, 1164.f, 215.f},
        {"A Igreja", 2096.f, 128.f, 2096.f, 128.f},
        {"A Vila", 3084.f, 185.f, 3084.f, 215.f},
        {"O Cemiterio", 4234.f, 185.f, 4534.f, 535.f},
        {"A Cripta", 5556.f, 144.f, 5556.f, 144.f}};
    static constexpr float kSegundosPorParada = 5.f;

    enum Fase { Intro, Passeio, Pedir, Nota, Preto, Creditos, Titulo };
    Fase  fase = Intro;
    float t = 0.f;        // tempo na fase
    bool  falou = false;
    float notaY = 0.f, pausaManual = 0.f, creditosY = 0.f;
    Vec2  centro{200.f, 128.f};

    void irPara(Fase f) { fase = f; t = 0.f; }

    void onStart() override
    {
        centro = self.position();
        cameraTarget("camera", 0.f);
        cameraZoom(3.f);
        if (find("strange").isValid())
            find("strange").setVisible(false);
        playMusicFadeIn(kMusica, 3.f, true, 80.f); // se o arquivo nao existir, so avisa no Console
    }

    void onUpdate(float dt) override
    {
        t += dt;
        if (fase == Intro)
        {
            if (!falou && t > 3.f)
            {
                falou = true;
                find("strange").setVisible(true);
                playSound("blip.wav");
                say("???", "Duas covas. Dois nomes. Veja o caminho que voces fizeram ate aqui.");
            }
            else if (falou && t > 3.5f)
                irPara(Passeio);
        }
        else if (fase == Passeio)
        {
            const int i = std::min(static_cast<int>(t / kSegundosPorParada), static_cast<int>(paradas.size()) - 1);
            const Parada& p = paradas[i];
            const float k = std::clamp((t - i * kSegundosPorParada) / kSegundosPorParada, 0.f, 1.f);
            cameraZoom(2.f);
            self.setPosition(p.x0 + (p.x1 - p.x0) * k, p.y0 + (p.y1 - p.y0) * k);
            if (t >= kSegundosPorParada * paradas.size())
            {
                self.setPosition(centro);
                cameraZoom(3.f);
                irPara(Pedir);
            }
        }
        else if (fase == Pedir && keyPressed(Key::Enter))
        {
            playSound("blip.wav");
            notaY = 0.f;
            irPara(Nota);
        }
    }

    // Quebra as linhas da nota para caberem na largura.
    std::vector<std::string> quebrar(float largura, float escala)
    {
        std::vector<std::string> out;
        for (const auto& par : kNota)
        {
            if (par.empty()) { out.push_back(""); continue; }
            std::string linha, palavra;
            std::string texto = par + " ";
            for (char c : texto)
            {
                if (c != ' ') { palavra += c; continue; }
                if (!linha.empty() && canvas().textWidth(linha + " " + palavra, escala) > largura)
                {
                    out.push_back(linha);
                    linha = palavra;
                }
                else
                    linha += (linha.empty() ? "" : " ") + palavra;
                palavra.clear();
            }
            out.push_back(linha);
        }
        return out;
    }

    void onUI(float dt) override
    {
        const Vec2 s = screenSize();
        const float esc = canvas().textScale();
        const auto a = [](float v) { return static_cast<std::uint8_t>(std::clamp(v, 0.f, 1.f) * 255); };

        if (fase == Intro)
            drawRect(0, 0, s.x, s.y, {0, 0, 0, a(1.f - t / 2.f)}); // fade-in de 2 s
        else if (fase == Passeio)
        {
            const int i = std::min(static_cast<int>(t / kSegundosPorParada), static_cast<int>(paradas.size()) - 1);
            const float k = (t - i * kSegundosPorParada) / kSegundosPorParada;
            const float brilho = std::min({k * 4.f, (1.f - k) * 4.f, 1.f}); // fade nas pontas de cada lugar
            drawRect(0, 0, s.x, s.y, {0, 0, 0, a(1.f - brilho)});
            const std::string nome = paradas[i].nome;
            drawText(nome, (s.x - canvas().textWidth(nome, esc * 2)) / 2, s.y * 0.88f, {230, 220, 200, a(brilho)}, esc * 2);
        }
        else if (fase == Pedir)
        {
            const std::string txt = "Pressione ENTER";
            const float pisca = 0.5f + 0.5f * std::sin(t * 3.f);
            drawText(txt, (s.x - canvas().textWidth(txt, esc * 2)) / 2, s.y * 0.88f, {230, 220, 200, a(0.3f + 0.7f * pisca)}, esc * 2);
        }
        else if (fase == Nota)
        {
            drawRect(0, 0, s.x, s.y, {0, 0, 0, a(std::min(1.f, t) * 0.85f)});
            const float painelW = s.x * 0.55f, painelH = s.y * 0.7f;
            const float px = s.x * 0.36f, py = (s.y - painelH) / 2;
            // Retrato do Homem Estranho ao lado da nota.
            drawImage("strange.png", s.x * 0.08f, s.y * 0.3f, 16 * esc * 6, 20 * esc * 6);
            drawText("O Homem Estranho", s.x * 0.08f, s.y * 0.3f + 20 * esc * 6 + 12, {200, 190, 180, 255});
            drawRect(px, py, painelW, painelH, {225, 210, 170, 235}, {90, 60, 30, 255}, 3);

            const float altLinha = canvas().textHeight(esc) * 1.8f;
            const auto linhas = quebrar(painelW - 60, esc);
            // Rolagem: automatica; Cima/Baixo (ou W/S) assume por 2 s.
            float v = 24.f * esc;
            if (keyDown(Key::Down) || keyDown(Key::S)) { v = 160.f * esc; pausaManual = 2.f; }
            else if (keyDown(Key::Up) || keyDown(Key::W)) { v = -160.f * esc; pausaManual = 2.f; }
            else if (pausaManual > 0.f) { v = 0.f; pausaManual -= dt; }
            notaY = std::max(0.f, notaY + v * dt);

            const float topo = py + 24, base = py + painelH - 24;
            for (size_t i = 0; i < linhas.size(); ++i)
            {
                // O texto comeca embaixo do painel e sobe.
                const float y = base - 10 + i * altLinha - notaY;
                if (y < topo || y > base - altLinha * 0.5f || linhas[i].empty())
                    continue;
                const float borda = std::min({(y - topo) / 40.f, (base - y) / 40.f, 1.f});
                drawText(linhas[i], px + 30, y, {40, 25, 15, a(borda)});
            }
            const float fimY = base - 10 + linhas.size() * altLinha - notaY;
            if (fimY < topo)
                irPara(Preto);
            drawText("Cima/Baixo: rolar", s.x * 0.36f, py + painelH + 8, {150, 150, 150, 255});
        }
        else if (fase == Preto)
        {
            drawRect(0, 0, s.x, s.y, {0, 0, 0, a(t / 1.5f)});
            if (t > 2.5f) { creditosY = s.y; irPara(Creditos); }
        }
        else if (fase == Creditos)
        {
            drawRect(0, 0, s.x, s.y, {0, 0, 0, 255});
            creditosY -= 40.f * esc * dt;
            const float alt = canvas().textHeight(esc) * 2.5f;
            for (size_t i = 0; i < kCreditos.size(); ++i)
            {
                const float y = creditosY + i * alt;
                if (y < -alt || y > s.y) continue;
                const bool titulo = !kCreditos[i].empty() && i % 3 == 0;
                drawText(kCreditos[i], (s.x - canvas().textWidth(kCreditos[i], esc)) / 2, y,
                         titulo ? easyrpg::UiColor{170, 170, 190, 255} : easyrpg::UiColor{235, 235, 235, 255});
            }
            if (creditosY + kCreditos.size() * alt < 0.f) irPara(Titulo);
        }
        else if (fase == Titulo)
        {
            drawRect(0, 0, s.x, s.y, {0, 0, 0, 255});
            const float fa = std::min(1.f, t / 3.f);
            const float e = esc * 4.f;
            const std::string nome = kNomeDoJogo;
            drawText(nome, (s.x - canvas().textWidth(nome, e)) / 2, s.y * 0.4f, {200, 60, 60, a(fa)}, e);
            if (t > 5.f)
            {
                const std::string txt = "Pressione ENTER";
                drawText(txt, (s.x - canvas().textWidth(txt)) / 2, s.y * 0.75f, {150, 150, 170, a(0.5f + 0.5f * std::sin(t * 3.f))});
                if (keyPressed(Key::Enter))
                    changeScene("titulo");
            }
        }
    }
};

} // namespace

EASYRPG_SCRIPT(CenaFinal)
