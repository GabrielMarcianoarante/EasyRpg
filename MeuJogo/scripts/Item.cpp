// Item coletavel: o colisor deve estar habilitado e NAO solido.
// O nome do item e o nome da entidade (sem "_1", "_2"...). Aperte I no jogo para ver a mochila.
#include <EasyRPG.hpp>

class Item : public easyrpg::Script
{
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player")
            return;

        std::string nome = self.entity().name();
        const auto traco = nome.find_last_of('_');
        if (traco != std::string::npos && traco + 1 < nome.size() &&
            nome.find_first_not_of("0123456789", traco + 1) == std::string::npos)
            nome.erase(traco);

        inventory().add(nome, 1, self.entity().texture()); // a imagem vira o icone
        value("stat_itens") += 1;
        playSound("blip.wav");
        message("Voce pegou: " + nome);
        self.destroy();
    }
};

EASYRPG_SCRIPT(Item)
