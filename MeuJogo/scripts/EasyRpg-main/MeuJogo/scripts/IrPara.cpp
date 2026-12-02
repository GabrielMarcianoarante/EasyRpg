// Porta generica. Nome da entidade: ir_<cena>__<entrada>[_a|_b]. Ex.: ir_mina__entrada_mina_a leva a cena "mina", ponto "entrada_mina".
// Colisor habilitado e NAO solido.
#include <EasyRPG.hpp>

class IrPara : public easyrpg::Script
{
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || dialogueOpen())
            return;
        std::string n = self.entity().name().substr(3);
        if (n.size() > 2 && n[n.size() - 2] == '_' && (n.back() == 'a' || n.back() == 'b')) n.resize(n.size() - 2);
        const auto sep = n.find("__");
        if (sep == std::string::npos) return;
        changeScene(n.substr(0, sep), n.substr(sep + 2));
    }
};

EASYRPG_SCRIPT(IrPara)
