// PRIVADO (so a cena "vila_esquerda"): porta para "casa_esq_2". Exige o item "Vela".
// Colisor habilitado e NAO solido.
#include <EasyRPG.hpp>

// [privado] classe isolada: pode ter o mesmo nome em outra cena.
namespace
{

class PortaCasa2 : public easyrpg::Script
{
    std::string itemNecessario = "Vela"; // vazio = sempre abre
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
        if (inventory().has(itemNecessario))
        {
            say("Voce usou: " + itemNecessario);
            changeScene("casa_esq_2", "entrada_casa");
        }
        else if (espera <= 0.f)
        {
            message("Escuro demais la dentro. Preciso de uma luz.", 3.f);
            espera = 2.5f;
        }
    }
};

} // namespace

EASYRPG_SCRIPT(PortaCasa2)
