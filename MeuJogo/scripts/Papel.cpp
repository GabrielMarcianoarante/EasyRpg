// Papel escondido com um pedaco da historia. PUBLICO: o texto de todos os papeis fica aqui.
// Nome da entidade: Papel_1, Papel_2, ... (o numero escolhe o texto). Colisor habilitado e NAO solido.
// >>> EDITE OS TEXTOS ABAIXO (sem acento: a fonte da engine nao tem). Sao rascunhos. <<<
#include <EasyRPG.hpp>
#include "Pistas.hpp"
#include "Coleta.hpp"

class Papel : public easyrpg::Script
{
    static constexpr int kTotal = 23;
    const std::vector<std::string>& textos = pistas::papeis();

    int lidos()
    {
        int t = 0;
        for (int i = 1; i <= kTotal; ++i) t += value("papel_" + std::to_string(i)) ? 1 : 0;
        return t;
    }

    int numero() const
    {
        const std::string nome = self.entity().name();
        const auto        traco = nome.find_last_of('_');
        return traco == std::string::npos ? 1 : std::atoi(nome.c_str() + traco + 1);
    }

    void onStart() override
    {
        // ja lido: o papel nao volta ao reentrar na cena
        if (value("papel_" + std::to_string(numero())))
            self.destroy();
    }

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player")
            return;
        const std::string nome = self.entity().name();
        const auto traco = nome.find_last_of('_');
        const int n = traco == std::string::npos ? 1 : std::atoi(nome.c_str() + traco + 1);
        if (value("papel_" + std::to_string(n))) { self.destroy(); return; } // o parceiro ja leu este
        value("papel_" + std::to_string(n)) = 1;
        netSend("papel:" + std::to_string(n)); // o parceiro tambem passa a ter o papel lido (menu/contador)
        inventory().add("Papel", 1, "papel.png");
        playSound("blip.wav");
        say("Papel " + std::to_string(n) + "/" + std::to_string(kTotal),
            textos[std::max(1, std::min(n, static_cast<int>(textos.size()))) - 1]);
        message("Papeis encontrados: " + std::to_string(lidos()) + "/" + std::to_string(kTotal), 3.f);
        self.destroy();
    }
};

EASYRPG_SCRIPT(Papel)
