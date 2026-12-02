// PRIVADO (so a cena "casa_esq_1"): porta para "vila_esquerda".
// Colisor habilitado e NAO solido.
#include <EasyRPG.hpp>

// [privado] classe isolada: pode ter o mesmo nome em outra cena.
namespace
{

class Sair : public easyrpg::Script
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
        if (true)
        {
            changeScene("vila_esquerda", "entrada_casa1");
        }
        else if (espera <= 0.f)
        {
            message("", 3.f);
            espera = 2.5f;
        }
    }
};

} // namespace

EASYRPG_SCRIPT(Sair)
