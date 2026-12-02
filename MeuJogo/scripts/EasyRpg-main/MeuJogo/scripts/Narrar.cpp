// Objetos para explorar: fala algo ao encostar. O texto depende do NOME da entidade (sem "_1", "_2"...).
// Para um objeto novo, crie a entidade com um nome e adicione uma linha em textoDe().
#include <EasyRPG.hpp>

class Narrar : public easyrpg::Script
{
    float espera = 0.f;

    static std::string textoDe(const std::string& nome)
    {
        if (nome == "estatua") return "Uma estatua de pedra de um santo. O rosto esta gasto pelo tempo.";
        if (nome == "vela")    return "Uma vela acesa. Alguem ainda cuida deste lugar.";
        if (nome == "altar")   return "O altar. Sobre ele ha uma cruz dourada e a cera derretida de muitas velas.";
        if (nome == "banco")   return "Um banco de madeira, polido por geracoes de fieis.";
        return "...";
    }

    void onStart() override { self.setSolid(false); }

    void onUpdate(float dt) override
    {
        if (espera > 0.f)
            espera -= dt;
    }

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player" || espera > 0.f || dialogueOpen())
            return;
        std::string nome = self.entity().name();
        const auto traco = nome.find_last_of('_');
        if (traco != std::string::npos)
            nome.erase(traco);
        say(textoDe(nome));
        espera = 2.f;
    }
};

EASYRPG_SCRIPT(Narrar)
