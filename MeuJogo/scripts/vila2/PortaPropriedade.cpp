// PRIVADO (so a cena "vila2"): portao da propriedade do braco direito, no fim do caminho. Leva a "mansao_bd".
#include <EasyRPG.hpp>
#include "../Dupla.hpp"

namespace
{
class PortaPropriedade : public easyrpg::Script
{
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen()) return;
        static const int req[] = {13, 14, 16, 17, 19, 20};
        for (int n : req)
            if (!value("ocu_fim") && !value("papel_" + std::to_string(n)))
            {
                message("Ainda ha papeis pela estrada. Vale a pena ler tudo antes de entrar.", 3.f);
                return;
            }
        if (!value("portao_bd_visto"))
        {
            value("portao_bd_visto") = 1;
            say(dupla::kJ2, "O portao esta aberto. Isso nao me agrada nada.");
            say(dupla::kJ1, "Convite aberto. Eu aceito o convite, voce aceita o medo.");
        }
        changeScene("mansao_bd", "entrada_caminho");
    }
};
} // namespace

EASYRPG_SCRIPT(PortaPropriedade)
