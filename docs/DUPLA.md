# Aren e Mira: como a dupla ganha vida

Dois protagonistas fixos, com nome e personalidade proprios, para qualquer classe (Mago, Guerreiro, Arqueiro).
O texto usa sempre o **nome** (Aren / Mira), nunca a classe. A ficha dos dois esta no topo de
`MeuJogo/scripts/Dupla.hpp`.

## O que acontece no jogo
- **Chegada**: ao entrar em cada lugar pela 1a vez (mansao, vilas, casas, vila nova, mina) eles comentam.
- **Reacoes**: ao pegar papeis e itens, resolver puzzles, falar com moradores, errar uma ordem de lajes/gemas,
  ver o Homem Estranho (e ve-lo de novo), escolher o equipamento, ajudar a viuva, o coveiro e a bruxa.
- **Descanso**: parado por ~9 s (ou explorando sem pressa por ~55 s) começa uma conversa sobre a vida deles.
  Sao 6, em ordem; as mais intimas esperam voce resolver mais puzzles. No maximo uma por visita a cada lugar.
- Tudo aparece num balao no alto da tela que **nao pausa o jogo**, um assunto por vez, com respiro de 8 s.
  Cada momento acontece **uma unica vez** (`value("m_<id>")`).

## Para acrescentar um momento (em `Momentos.cpp`)
| Quero | Onde |
|---|---|
| Fala ao chegar num lugar | `entrada()` |
| Reacao a um fato ou item | `montar()`: `g("id", [this]{ return condicao; }, {A("..."), M("...")});` |
| Conversa espontanea do lugar | `ambiente()` |
| Conversa de vida/motivacao | `conversas()` (numero = quantos puzzles ja resolvidos) |

`A(...)` e o Aren, `M(...)` e a Mira. Sem acentos (a fonte nao tem). Prefira 2 a 4 falas curtas.
