// PRIVADO (so a cena "vila_praca"): porta para "vila_esquerda".
// Colisor habilitado e NAO solido.
#include <EasyRPG.hpp>

// [privado] classe isolada: pode ter o mesmo nome em outra cena.
namespace
{

class SaidaEsquerda : public easyrpg::Script
{
    std::string itemNecessario = ""; // vazio = sempre abre
    float espera = 0.f;

    void onUpdate(float dt) override
    {
        if (espera > 0.f)
            espera -= dt;
    }

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen())
            return;
        if (value("npc_Ajudante") != 0)
        {
            changeScene("vila_esquerda", "entrada_praca");
        }
        else if (espera <= 0.f)
        {
            message("Antes de partir, pegue seu equipamento com o ajudante.", 3.f);
            espera = 2.5f;
        }
    }
};

} // namespace

EASYRPG_SCRIPT(SaidaEsquerda)
