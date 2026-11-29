// A dupla de protagonistas e os comentarios nao-bloqueantes. Sem acentos (a fonte nao tem).
//
// Os dois aventureiros tem identidade PROPRIA e fixa, independente da classe (Mago, Guerreiro ou
// Arqueiro), que continua sendo escolha do jogador (value("classe")). Nenhum texto daqui depende de classe.
// Hoje joga-se com um so; o texto ja trata os dois como iguais. Quando houver 2 jogadores locais,
// kJ1 e kJ2 sao os nomes do jogador 1 e do jogador 2 (veja nome()).
//
//   Aren (J1): protetor, piadista, impulsivo. Faz graca quando tem medo. Chama a parceira de "Mi".
//   Mira (J2): observadora, cautelosa, ironia seca. Esconde a preocupacao. Chama o parceiro de "Ren".
//
// FICHA (o que o jogador ja pode saber; mantenha as falas novas coerentes com isto):
//   Aren: filho de padeiro. A padaria da mae esta de forno apagado ha anos e a recompensa do rei e para reabri-la.
//         Tem medo de escuro (ficou preso no porao da padaria uma noite, aos 8 anos) e disfarca com piada.
//   Mira: carrega um caderno e anota tudo (ate o que o Aren fala dormindo). Escreve para a irma mais nova, Lia,
//         que nao dorme sem historia. Tambem sente medo, mas so admite quando esta a sos com o Aren.
//   Os dois: amigos de verdade, nao irmaos. Se conheceram numa feira (o "ladrao" era o dono da barraca). Combinaram
//         que, se um cair, o outro nao vira heroi sozinho: volta junto. Nenhuma fala depende de classe ou de quem joga.
//   Onde ver: Momentos.cpp (conversas, reacoes e descansos), Examinar.cpp (objetos), Aldeao.cpp/PortaoNorte.cpp.
#pragma once
#include <deque>
#include <string>
#include <vector>

namespace dupla
{
inline constexpr const char* kJ1 = "Aren";
inline constexpr const char* kJ2 = "Mira";

inline const char* nome(int jogador) { return jogador == 2 ? kJ2 : kJ1; }

struct Fala
{
    std::string quem, texto;
};

/// Fila dos comentarios que aparecem na tela SEM pausar o jogo (desenhados pelo script Momentos).
inline std::deque<Fala>& fila()
{
    static std::deque<Fala> f;
    return f;
}

/// Cena em que a fila atual foi montada. O Momentos compara com a cena de agora e limpa a fila ao mudar de lugar.
inline std::string& cenaAtiva()
{
    static std::string c;
    return c;
}

/// Poe um comentario na fila (maximo de 6 esperando, para nunca acumular).
inline void comentar(const std::string& quem, const std::string& texto)
{
    if (fila().size() < 6)
        fila().push_back({quem, texto});
}

/// Divide um texto de varias falas: "Mira: Oi.^Aren: Oi!" vira 2 falas. Fala sem "Nome: " fica sem nome
/// (narracao), como sempre foi. Usado pelo Examinar para dialogos curtos entre os dois.
inline std::vector<Fala> dividir(const std::string& texto)
{
    std::vector<Fala> saida;
    std::size_t       ini = 0;
    while (ini <= texto.size())
    {
        std::size_t fim = texto.find('^', ini);
        if (fim == std::string::npos)
            fim = texto.size();
        std::string parte = texto.substr(ini, fim - ini);
        std::string quem;
        for (const char* n : {kJ1, kJ2})
        {
            const std::string prefixo = std::string(n) + ": ";
            if (parte.compare(0, prefixo.size(), prefixo) == 0)
            {
                quem = n;
                parte.erase(0, prefixo.size());
                break;
            }
        }
        if (!parte.empty())
            saida.push_back({quem, parte});
        ini = fim + 1;
    }
    return saida;
}
} // namespace dupla
