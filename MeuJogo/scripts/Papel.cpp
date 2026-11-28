// Papel escondido com um pedaco da historia. PUBLICO: o texto de todos os papeis fica aqui.
// Nome da entidade: Papel_1, Papel_2, ... (o numero escolhe o texto). Colisor habilitado e NAO solido.
// >>> EDITE OS TEXTOS ABAIXO (sem acento: a fonte da engine nao tem). Sao rascunhos. <<<
#include <EasyRPG.hpp>

class Papel : public easyrpg::Script
{
    static constexpr int kTotal = 12;
    const std::vector<std::string> textos = {
        "O sino parou de tocar numa noite de inverno. Ninguem lembra quem foi o ultimo a ouvi-lo.",
        "Meu irmao jurou ter visto luzes no cemiterio. Fui olhar de manha. A terra estava revirada, mas nao havia pegadas.",
        "Todas as portas da vila rangem para o norte, mesmo sem vento.",
        "Quem vai ao cemiterio de noite volta calado. Quem pergunta o que viu, muda de assunto.",
        "Dois irmaos herdaram a mansao. Um deles partiu na primeira noite sem dizer adeus. A cama continua desfeita.",
        "Escondi o medalhao onde ninguem olharia. Se esta lendo isto, ainda ha tempo de ir embora.",
        "Dizem que ha um homem estranho que observa a vila. Que ele conhece o nome de cada um. Ninguem sabe onde ele fica.",
        "Tomas, meu filho, nao saia a noite. Se ouvir seu nome vindo de fora, nao responda.",
        "O fantasma da casa leste so repete uma frase: ainda nao e hora.",
        "Registro do coveiro: 41 covas abertas este ano. Ninguem lembra de quem estava dentro.",
        "Os medalhoes nao foram feitos para abrir um portao. Foram feitos para fecha-lo.",
        "Se o sino tocar de novo, nao esteja na vila."};

    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player")
            return;
        const std::string nome = self.entity().name();
        const auto traco = nome.find_last_of('_');
        const int n = traco == std::string::npos ? 1 : std::atoi(nome.c_str() + traco + 1);
        inventory().add("Papel", 1, "papel.png");
        playSound("blip.wav");
        say("Papel " + std::to_string(n) + "/" + std::to_string(kTotal),
            textos[std::max(1, std::min(n, static_cast<int>(textos.size()))) - 1]);
        message("Papeis encontrados: " + std::to_string(inventory().count("Papel")) + "/" + std::to_string(kTotal), 3.f);
        self.destroy();
    }
};

EASYRPG_SCRIPT(Papel)
