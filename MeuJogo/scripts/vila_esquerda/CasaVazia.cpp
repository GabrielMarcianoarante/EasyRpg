// PRIVADO (so a cena "vila_esquerda"): casa do fundo oeste. Parece que alguem mora la, mas esta vazia e trancada.
#include <EasyRPG.hpp>

namespace
{
class CasaVazia : public easyrpg::Script
{
    float espera = 0.f;
    void onUpdate(float dt) override { if (espera > 0.f) espera -= dt; }
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || espera > 0.f || dialogueOpen()) return;
        espera = 3.f;
        message("Trancada por dentro. Ha muito tempo ninguem mora aqui... mas a janela esta quente.", 4.f);
    }
};
} // namespace

EASYRPG_SCRIPT(CasaVazia)
