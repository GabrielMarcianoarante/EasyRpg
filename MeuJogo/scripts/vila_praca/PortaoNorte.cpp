// PRIVADO (so a cena "vila_praca"): portao do norte. Abre com os DOIS medalhoes (um de cada lado da vila).
// Leva para o cemiterio.
#include <EasyRPG.hpp>
#include "../Dupla.hpp"

// [privado] classe isolada: pode ter o mesmo nome em outra cena.
namespace
{

class PortaoNorte : public easyrpg::Script
{
    static constexpr float kCartao = 6.f;
    float espera = 0.f, cartao = -1.f;
    bool  pendente = false; // fala do portao ainda aberta: o cartao entra quando ela fechar
    // cartao >= 0: mostrando "fim do capitulo 1"

    void onUpdate(float dt) override
    {
        if (espera > 0.f)
            espera -= dt;
    }

    // Fim do capitulo 1: os puzzles da vila (medalhoes + lajes) abrem o portao e levam ao capitulo 2 (o caminho ate a mansao do braco direito).
    void onUI(float dt) override
    {
        if (pendente && !dialogueOpen())
        {
            pendente = false;
            pauseGame(true);
            cartao = 0.f;
        }
        if (cartao < 0.f)
            return;
        cartao += dt;
        const Vec2  s = screenSize();
        const float f = cartao < 1.f ? cartao : (cartao > kCartao - 1.f ? kCartao - cartao : 1.f);
        const auto  a = static_cast<std::uint8_t>(std::clamp(f, 0.f, 1.f) * 255.f);
        const auto  b = static_cast<std::uint8_t>(std::clamp(f * (cartao > 2.5f ? 1.f : 0.f), 0.f, 1.f) * 255.f);
        drawRect(0, 0, s.x, s.y, {0, 0, 0, a});
        const float e = std::max(1.f, canvas().textScale());
        auto centro = [&](const std::string& t, float y, float esc, easyrpg::UiColor c) {
            drawText(t, (s.x - canvas().textWidth(t, esc)) / 2.f, y, c, esc);
        };
        centro("CAPITULO 1 CONCLUIDO", s.y * 0.36f, e * 2.f, {200, 200, 205, a});
        centro("CAPITULO 2", s.y * 0.50f, e * 3.f, {200, 60, 60, b});
        centro("O BRACO DIREITO", s.y * 0.50f + e * 34.f, e * 2.f, {230, 230, 230, b});
        if (cartao >= kCartao || keyPressed(Key::Enter))
        {
            cartao = -1.f;
            pauseGame(false);
            changeScene("vila2");
        }
    }

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen() || pendente || cartao >= 0.f)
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
