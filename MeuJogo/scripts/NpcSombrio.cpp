// NPC generico: o texto depende do NOME da entidade (coveiro, bruxa, viuva, cultista, cavaleiro, fantasma, esqueleto).
// Basta por este script no NPC. Desenha na ordem certa (Y-sort) e fala ao encostar.
#include <EasyRPG.hpp>

class NpcSombrio : public easyrpg::Script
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
            say("Coveiro", "Ja cavei sete covas esta semana. Ninguem as pediu.");
            say("Coveiro", "A noite, as lapides sussurram. Nao responda.");
        }
        else if (n == "bruxa")
        {
            say("Bruxa", "Hehe... cheiro de sangue vivo. Faz tempo.");
            say("Bruxa", "A mansao nao esquece quem entra. Leve sal.");
        }
        else if (n == "viuva")
        {
            say("Viuva", "Meu marido entrou na cripta e nunca saiu.");
            say("Viuva", "Todas as noites eu ouco ele chamando.");
        }
        else if (n == "cultista")
            say("Cultista", "O ritual comeca quando o sino tocar treze vezes.");
        else if (n == "cavaleiro")
            say("Cavaleiro", "...eu jurei proteger este portao. Ate a morte. E depois.");
        else if (n == "fantasma")
            say("Fantasma", "Voce... consegue me ver?");
        else if (n == "esqueleto")
            say("Esqueleto", "Clac clac. Nao tenho nada contra voce. Ainda.");
        else
            say("...", "...");
    }
};

EASYRPG_SCRIPT(NpcSombrio)
