// PRIVADO (so a cena "cemiterio"): NPCs do cemiterio e as dicas dos 3 itens do ritual.
// O texto depende do NOME da entidade (coveiro, viuva, bruxa, cavaleiro).
#include <EasyRPG.hpp>

// [privado] classe isolada: pode ter o mesmo nome em outra cena.
namespace
{

class NpcCemiterio : public easyrpg::Script
{
    float espera = 0.f;

    void onStart() override { self.setSolid(true); }

    void onUpdate(float dt) override
    {
        self.setLayer(10 + static_cast<int>(self.position().y) + 20); // OrdemY
        if (espera > 0.f)
            espera -= dt;
    }

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || espera > 0.f || dialogueOpen())
            return;
        espera = 1.5f;
        const std::string n = self.entity().name();
        if (n == "coveiro")
        {
            say("Coveiro", "Algo de metal brilha perto da cerca leste, fora do portao. Parece uma chave.");
            say("Coveiro", "O portao sul esta aberto. Alguem passou por la essa noite.");
        }
        else if (n == "viuva")
        {
            say("Viuva", "Deixei cair meu talisma no sul, entre as lapides antigas.");
            say("Viuva", "Pegue-o. Sem ele a gruta nao reconhece ninguem.");
        }
        else if (n == "bruxa")
        {
            say("Bruxa", "Sangue de cabra? Tem um curral abandonado no sudeste. Ainda fresco.");
            say("Bruxa", "Chave, talisma e sangue. Os tres, ou a gruta nao abre.");
        }
        else if (n == "cavaleiro")
        {
            say("Cavaleiro", "A gruta do ritual fica no nordeste, seguindo o caminho de pedra.");
            say("Cavaleiro", "O que espera la dentro nao perdoa quem chega de maos vazias.");
        }
        else
            say("...", "...");
    }
};

} // namespace

EASYRPG_SCRIPT(NpcCemiterio)
