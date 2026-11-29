// PRIVADO (so a cena "vila_esquerda"): porta para "casa_esq_2". Exige o item "VelaAcesa" (Vela + Fosforos, tecla C).
// Colisor habilitado e NAO solido.
#include <EasyRPG.hpp>

// [privado] classe isolada: pode ter o mesmo nome em outra cena.
namespace
{

class PortaCasa2 : public easyrpg::Script
{
    std::string itemNecessario = "VelaAcesa"; // vazio = sempre abre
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
            changeScene("casa_esq_2", "entrada_casa");
        }
        else if (espera <= 0.f)
        {
            message("Escuro demais la dentro. Preciso de uma vela acesa.", 3.f);
            espera = 2.5f;
        }
    }
};

} // namespace

EASYRPG_SCRIPT(PortaCasa2)
