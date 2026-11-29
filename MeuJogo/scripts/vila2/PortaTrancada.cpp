// PRIVADO (so a cena "vila2"): portas das casas. Todas trancadas; cada uma diz algo diferente.
#include <EasyRPG.hpp>

namespace
{
class PortaTrancada : public easyrpg::Script
{
    float espera = 0.f;
    void onUpdate(float dt) override { if (espera > 0.f) espera -= dt; }
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || espera > 0.f || dialogueOpen()) return;
        static const char* t[] = {"Trancada. Ha pegadas de lama seca na soleira.", "Ninguem responde. A fumaca da chamine parou ha anos.",
                                  "A madeira esta marcada de picareta.", "Trancada por dentro.", "Uma foice enferrujada esta pregada na porta.",
                                  "Silencio. Alguem arrastou os moveis para tras da porta.", "Trancada. Ha uma lamparina apagada no batente.",
                                  "A porta esta quente, como se alguem a empurrasse do outro lado."};
        const std::string n = self.entity().name();
        const int k = std::atoi(n.c_str() + n.find_last_of('_') + 1);
        espera = 3.f;
        message(t[std::max(1, k) % 8], 3.5f);
    }
};
} // namespace

EASYRPG_SCRIPT(PortaTrancada)
