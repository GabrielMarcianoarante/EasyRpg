// Papel escondido com um pedaco da historia. PUBLICO: o texto de todos os papeis fica aqui.
// Nome da entidade: Papel_1, Papel_2, ... (o numero escolhe o texto). Colisor habilitado e NAO solido.
// >>> EDITE OS TEXTOS ABAIXO (sem acento: a fonte da engine nao tem). Sao rascunhos. <<<
#include <EasyRPG.hpp>
#include "Pistas.hpp"

class Papel : public easyrpg::Script
{
    static constexpr int kTotal = 20;
    const std::vector<std::string>& textos = pistas::papeis();

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player")
            return;
        const std::string nome = self.entity().name();
        const auto traco = nome.find_last_of('_');
        const int n = traco == std::string::npos ? 1 : std::atoi(nome.c_str() + traco + 1);
        value("papel_" + std::to_string(n)) = 1;
        inventory().add("Papel", 1, "papel.png");
        playSound("blip.wav");
        say("Papel " + std::to_string(n) + "/" + std::to_string(kTotal),
            textos[std::max(1, std::min(n, static_cast<int>(textos.size()))) - 1]);
        message("Papeis encontrados: " + std::to_string(inventory().count("Papel")) + "/" + std::to_string(kTotal), 3.f);
        self.destroy();
    }
};

EASYRPG_SCRIPT(Papel)
