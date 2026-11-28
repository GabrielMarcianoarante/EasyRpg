// Exemplo: objeto SOLIDO que bloqueia ate o jogador ter o item certo.
// Coloque num objeto com colisor habilitado e solido. Quando abre, ele deixa de bloquear.
#include <EasyRPG.hpp>

class PortaComChave : public easyrpg::Script
{
    std::string itemNecessario = "Chave"; // nome do item na mochila

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player")
            return;

        if (inventory().has(itemNecessario))
        {
            inventory().remove(itemNecessario);
            say("Voce abriu a porta!");
            self.enableCollider(false); // sem colisor: passa direto
            self.setVisible(false);     // opcional: some da tela
        }
        else
            say("Esta trancada. Falta: " + itemNecessario);
    }
};

EASYRPG_SCRIPT(PortaComChave)
