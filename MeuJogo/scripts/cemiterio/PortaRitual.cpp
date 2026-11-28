// PRIVADO (so a cena "cemiterio"): entrada da gruta do ritual.
// Abre com os 3 itens da mochila: Chave, Talisma e SangueDeCabra. Depois leva para a cena "final".
// Colisor habilitado e NAO solido. Para mudar os itens, edite so a lista abaixo.
#include <EasyRPG.hpp>

// [privado] classe isolada: pode ter o mesmo nome em outra cena.
namespace
{

class PortaRitual : public easyrpg::Script
{
    const std::vector<std::string> itens = {"Chave", "Talisma", "SangueDeCabra"};
    float espera = 0.f;

    void onUpdate(float dt) override
    {
        if (espera > 0.f)
            espera -= dt;
    }

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || espera > 0.f || dialogueOpen())
            return;
        espera = 2.f;

        std::string faltam;
        for (const auto& item : itens)
            if (!inventory().has(item))
                faltam += (faltam.empty() ? "" : ", ") + item;

        if (!faltam.empty())
        {
            message("A gruta esta selada. Falta: " + faltam, 3.f);
            return;
        }
        say("As tres marcas brilham. A pedra se abre.");
        changeScene("final");
    }
};

} // namespace

EASYRPG_SCRIPT(PortaRitual)
