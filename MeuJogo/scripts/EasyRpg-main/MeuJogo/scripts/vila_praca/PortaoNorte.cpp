// PRIVADO (so a cena "vila_praca"): portao do norte. Abre com os DOIS medalhoes (um de cada lado da vila).
// Leva para o cemiterio.
#include <EasyRPG.hpp>
#include <cmath>
#include "../Dupla.hpp"
#include "../Pistas.hpp"

// [privado] classe isolada: pode ter o mesmo nome em outra cena.
namespace
{

class PortaoNorte : public easyrpg::Script
{
    static constexpr float kCartao = 4.5f;
    // Totais do capitulo 1: mantenha iguais aos de MenuPausa.cpp.
    static constexpr int kNpcs = 13, kPapeis = 23, kExame = 177, kBaus = 4;
    float espera = 0.f, cartao = 0.f;
    int   fase = 0;         // 0 nada | 1 "capitulo 1 concluido" | 2 estatisticas | 3 "capitulo 2"
    bool  pendente = false; // fala do portao ainda aberta: a sequencia entra quando ela fechar

    static std::string frac(int a, int b) { return std::to_string(a) + " / " + std::to_string(b); }

    void onUpdate(float dt) override
    {
        if (espera > 0.f)
            espera -= dt;
    }

    // Fim do capitulo 1: cartao -> ESTATISTICAS do que o jogador fez -> cartao do capitulo 2 -> cena "vila2".
    void onUI(float dt) override
    {
        if (pendente && !dialogueOpen())
        {
            pendente = false;
            pauseGame(true);
            fase = 1;
            cartao = 0.f;
        }
        if (fase == 0)
            return;
        cartao += dt;
        const Vec2  s = screenSize();
        const float e = std::max(1.f, canvas().textScale());
        auto        alfa = [](float v) { return static_cast<std::uint8_t>(std::clamp(v, 0.f, 1.f) * 255.f); };
        auto        centro = [&](const std::string& t, float y, float esc, easyrpg::UiColor c) {
            const float w1 = canvas().textWidth(t, 1.f);
            esc = std::min(esc, s.x * 0.92f / std::max(1.f, w1)); // nunca sai da tela
            drawText(t, (s.x - w1 * esc) / 2.f, y, c, esc);
        };
        const bool enter = cartao > 0.8f && keyPressed(Key::Enter);
        if (fase == 1)
        {
            drawRect(0, 0, s.x, s.y, {0, 0, 0, alfa(cartao)});
            centro("CAPITULO 1 CONCLUIDO", s.y * 0.45f, e * 2.f, {200, 200, 205, alfa(cartao - 0.4f)});
            if (cartao > 3.f || enter) { fase = 2; cartao = 0.f; }
            return;
        }
        if (fase == 2)
        {
            const int seg = value("tempo_ms") / 1000;
            int lugaresVistos = 0;
            for (const char* c : {"mansao", "vila_praca", "vila_esquerda", "vila_direita", "casa_esq_1", "casa_esq_2",
                                  "casa_dir_1", "casa_dir_2", "casa_esq_3", "casa_dir_3", "casa_praca_1", "casa_praca_2"})
                lugaresVistos += value(std::string("lugar_") + c) ? 1 : 0;
            int papeisLidos = 0;
            for (int i = 1; i <= kPapeis; ++i) papeisLidos += value("papel_" + std::to_string(i)) ? 1 : 0;
            const std::vector<std::pair<std::string, std::string>> linhas = {
                {"NPCs com quem falou", frac(std::min(value("stat_npcs"), kNpcs), kNpcs)},
                {"Papeis encontrados", frac(std::min(papeisLidos, kPapeis), kPapeis)},
                {"Objetos examinados", frac(std::min(value("stat_exame"), kExame), kExame)},
                {"Baus abertos", frac(std::min(value("stat_baus"), kBaus), kBaus)},
                {"Lugares visitados", frac(lugaresVistos, 12)},
                {"Puzzles resolvidos", frac(pistas::puzzlesResolvidos(value("p_relogios"), value("p_cofre"), value("p_grade"), value("p_combinou"), value("p_estranho")), 5)},
                {"Classe", value("classe") == 1 ? "Mago" : value("classe") == 2 ? "Guerreiro" : value("classe") == 3 ? "Arqueiro" : "-"},
                {"Moedas guardadas", std::to_string(inventory().count("Moeda"))},
                {"Itens coletados", std::to_string(value("stat_itens"))},
                {"Tempo de jogo", std::to_string(seg / 60) + "min " + std::to_string(seg % 60) + "s"}};
            const float n = static_cast<float>(linhas.size());
            const float fim = 0.4f + 0.25f * n + 0.4f; // quando a ultima linha ja apareceu
            const float rh = std::min(16.f * e, s.y * 0.58f / n);
            const float re = std::max(1.f, std::floor(std::min(e, rh / 12.f) * 2.f) / 2.f);
            const float w = std::min(s.x * 0.88f, 420.f * e), x = (s.x - w) / 2.f, y0 = s.y * 0.22f;
            drawRect(0, 0, s.x, s.y, {6, 6, 14, 255});
            centro("ESTATISTICAS", s.y * 0.07f, e * 2.f, {255, 220, 90, 255});
            centro("Capitulo 1", s.y * 0.07f + e * 20.f, e, {170, 170, 190, 255});
            drawRect(x - 12.f, y0 - 10.f, w + 24.f, rh * n + 20.f, {15, 15, 30, 255}, {230, 230, 255, 255}, 2.f);
            for (size_t i = 0; i < linhas.size(); ++i)
            {
                const float a = (cartao - 0.4f - 0.25f * static_cast<float>(i)) / 0.3f; // entra uma por uma
                if (a <= 0.f) break;
                const float ty = y0 + rh * static_cast<float>(i) + (rh - 8.f * re) / 2.f;
                drawText(linhas[i].first, x, ty, {200, 200, 215, alfa(a)}, re);
                drawText(linhas[i].second, x + w - canvas().textWidth(linhas[i].second, re), ty, {160, 255, 160, alfa(a)}, re);
            }
            if (cartao > fim)
                centro("ENTER: continuar", s.y * 0.9f, e * 1.5f, {255, 255, 255, alfa(0.65f + 0.35f * std::sin(cartao * 4.f))});
            if (enter) { if (cartao < fim) cartao = fim + 0.01f; else { fase = 3; cartao = 0.f; } }
            return;
        }
        const float f = cartao < 1.f ? cartao : (cartao > kCartao - 1.f ? kCartao - cartao : 1.f);
        const auto  b = alfa(f * (cartao > 1.5f ? 1.f : 0.f));
        drawRect(0, 0, s.x, s.y, {0, 0, 0, 255});
        centro("CAPITULO 2", s.y * 0.42f, e * 3.f, {200, 60, 60, b});
        centro("O BRACO DIREITO", s.y * 0.42f + e * 34.f, e * 2.f, {230, 230, 230, b});
        if (cartao >= kCartao || enter)
        {
            fase = 0;
            pauseGame(false);
            changeScene("vila2");
        }
    }

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen() || pendente || fase != 0)
            return;
        const bool aberto = value("portao_aberto") != 0;
        const bool medalhoes = aberto || (inventory().has("MedalhaoEsquerdo") && inventory().has("MedalhaoDireito"));
        if (medalhoes && !value("p_grade"))
        {
            if (espera <= 0.f)
            {
                message("Os medalhoes encaixam, mas uma grade tranca o portao. As lajes azuis da praca parecem ligadas a ela.", 4.f);
                espera = 3.f;
            }
        }
        else if (medalhoes)
        {
            const bool primeira = !aberto; // a despedida so acontece na 1a vez
            if (!aberto)
            {
                value("portao_aberto") = 1; // os medalhoes ficam presos no portao
                inventory().remove("MedalhaoEsquerdo");
                inventory().remove("MedalhaoDireito");
            }
            say("Os dois medalhoes brilham e se prendem ao portao. Ele range e se abre.");
            if (primeira)
            {
                say(dupla::kJ2, "Depois daqui nao tem volta, Ren.");
                say(dupla::kJ1, "Nunca teve. Mas eu prefiro atravessar com voce.");
                say(dupla::kJ2, "Entao vamos. Juntos.");
            }
            pendente = true;
        }
        else if (espera <= 0.f)
        {
            message("O portao tem dois encaixes: um azul e um vermelho.", 3.f);
            espera = 2.5f;
        }
    }
};

} // namespace

EASYRPG_SCRIPT(PortaoNorte)
