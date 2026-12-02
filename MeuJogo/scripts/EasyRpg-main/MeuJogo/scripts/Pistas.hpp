// Textos compartilhados: pistas dos puzzles e papeis da historia. Sem acentos (a fonte nao tem).
#pragma once
#include <string>
#include <vector>

namespace pistas
{
struct Pista { const char* id; const char* titulo; const char* texto; };

inline const std::vector<Pista>& todas()
{
    static const std::vector<Pista> p = {
        {"hora", "Bilhete: A hora do sino",
         "Quando o sino calou, eram 3 e 7 da madrugada. Desde entao todos os relogios da vila mentem. Acerte os tres (oeste, praca e leste) e o quadro da casa leste vai ceder."},
        {"cofre", "Bilhete: A senha do cofre",
         "Anotei a senha em tres numeros. Primeiro: quantos lampioes iluminam a praca. Segundo: quantos bancos descansam no lado leste. Terceiro: quantas cruzes vigiam o lado oeste."},
        {"tumbas", "Bilhete: Ritual das lajes",
         "Pise nas lajes azuis da praca na ordem em que as luzes dos mortos acendem: a roxa primeiro, depois a vermelha, depois a verde, e por ultimo a amarela. Um erro apaga todas."},
    };
    return p;
}

inline const std::vector<std::string>& papeis()
{
    static const std::vector<std::string> t = {
        "O sino parou de tocar numa noite de inverno. Ninguem lembra quem foi o ultimo a ouvi-lo.",
        "Meu irmao jurou ter visto luzes no cemiterio. Fui olhar de manha. A terra estava revirada, mas nao havia pegadas.",
        "Todas as portas da vila rangem para o norte, mesmo sem vento.",
        "Quem vai ao cemiterio de noite volta calado. Quem pergunta o que viu, muda de assunto.",
        "Dois irmaos herdaram a mansao. Um deles partiu na primeira noite sem dizer adeus. A cama continua desfeita.",
        "Escondi o medalhao onde ninguem olharia. Se esta lendo isto, ainda ha tempo de ir embora.",
        "Dizem que ha um homem estranho que observa a vila. Que ele conhece o nome de cada um. Ninguem sabe onde ele fica.",
        "Thomas, meu filho, nao saia a noite. Se ouvir seu nome vindo de fora, nao responda. Mamae volta antes do amanhecer.",
        "O fantasma da casa leste so repete uma frase: ainda nao e hora.",
        "Registro do coveiro: 41 covas abertas este ano. Ninguem lembra de quem estava dentro.",
        "Os medalhoes nao foram feitos para abrir um portao. Foram feitos para fecha-lo.",
        "Se o sino tocar de novo, nao esteja na vila.",
        "Eliseu, o mineiro, desceu a gruta antes do amanhecer, como todo dia. Foi o ultimo turno dele. O sino da mina tocou tres vezes e parou.",
        "Carta a lapis, dobrada em quatro: \"Querida, perdoe. Escondi sua alianca para que ninguem a tirasse de voce. O padre disse que a mina precisava de um dono e que eu seria o primeiro a pagar. Eu disse que nao. Se eu nao voltar, nao me procure na gruta. -- Eliseu\"",
        "Verso gravado no cinto do mineiro-chefe: ouro primeiro, depois sangue, depois a folha, e por fim a noite. Nao me pergunte o que significa. Mas as gemas da gruta parecem saber.",
        "O padre pagou o enterro de Eliseu e mandou levar o corpo para a cripta, nao para o cemiterio. Ninguem da vila viu o rosto dele depois disso.",
        "O ajudante do padre mora no fim desta estrada. Sorri o tempo todo. Quem entra na casa dele nao conta o que viu.",
        "Se descer a gruta, leve luz. E nao acredite em quem lhe prometer a saida.",
        "Instrucao da estrada: se ouvir passos atras de voce, nao corra. Corra so se eles correrem tambem.",
        "Alguem de capuz seguiu Eliseu ate a boca da mina na ultima noite. Ele voltou sem a voz. No dia seguinte, nao voltou. Uma mulher que visitava o tumulo do marido viu tudo de longe. Depois disso, ninguem mais a viu.",
        "O ajudante recebeu uma ordem do novo padre: quem chegar a esta casa nao pode sair. Ele sorriu. Ele sempre sorri.",
        "Nao acendam as velas do salao. Elas chamam quem esta morrendo. E quem esta morrendo nao chama sozinho.",
        "Anotacao do ajudante: o padre antigo foi o primeiro. Depois do ritual, a casa passou a ter um hospede que ninguem convidou."};
    return t;
}

inline int puzzlesResolvidos(int rel, int cofre, int grade, int junta, int estranho)
{
    return (rel ? 1 : 0) + (cofre ? 1 : 0) + (grade ? 1 : 0) + (junta ? 1 : 0) + (estranho ? 1 : 0);
}
} // namespace pistas
