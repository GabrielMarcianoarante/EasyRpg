// PRIVADO (so a cena "vila_direita"): porta para "casa_dir_1". Exige o item "ChaveFerrugem".
// Colisor habilitado e NAO solido.
#include <EasyRPG.hpp>

// [privado] classe isolada: pode ter o mesmo nome em outra cena.
namespace
{

class PortaCasa1 : public easyrpg::Script
{
    std::string itemNecessario = "ChaveFerrugem"; // vazio = sempre abre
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
        const std::string passou = "porta_" + game().scene().name() + "_" + self.entity().name();
        if (value(passou) || inventory().has(itemNecessario))
        {
            if (!value(passou))
            {
                value(passou) = 1; // a chave e gasta na primeira vez; depois a porta fica destrancada
                inventory().remove(itemNecessario);
                say("Voce usou: " + itemNecessario);
            }
            changeScene("casa_dir_1", "entrada_casa");
        }
        else if (espera <= 0.f)
        {
            message("Trancada. A fechadura esta enferrujada.", 3.f);
            espera = 2.5f;
        }
    }
};

} // namespace

EASYRPG_SCRIPT(PortaCasa1)
