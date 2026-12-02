// Bilhete de pista dos puzzles. Nome da entidade: Pista_<id> (hora, cofre, tumbas). Colisor habilitado e NAO solido.
// Texto em Pistas.hpp. Fica guardado em Tab > Pistas.
#include <EasyRPG.hpp>
#include "Pistas.hpp"

class Pista : public easyrpg::Script
{
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player")
            return;
        const std::string nome = self.entity().name();
        const std::string id = nome.substr(nome.find('_') + 1);
        for (const auto& p : pistas::todas())
        {
            if (id != p.id)
                continue;
            value(std::string("pista_") + id) = 1;
            playSound("blip.wav");
            say(p.titulo, p.texto);
            message("Pista guardada. Aperte Tab para rever em Pistas.", 4.f);
            self.destroy();
            return;
        }
    }
};

EASYRPG_SCRIPT(Pista)
