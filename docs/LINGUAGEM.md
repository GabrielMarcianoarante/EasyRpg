# Linguagem dos scripts — o que pode e o que não pode

Os scripts são **C++ comum** (C++17) em `MeuJogo/scripts/*.cpp`. Depois de editar, compile de novo.
Todo script começa assim e termina com `EASYRPG_SCRIPT(NomeDaClasse)`; o nome da classe é o que aparece no editor.

```cpp
#include <EasyRPG.hpp>
class Jogador : public easyrpg::Script
{
    void onUpdate(float dt) override { move(50.f * dt, 0.f); }
};
EASYRPG_SCRIPT(Jogador)
```

## Eventos (escreva só os que precisar)
| Evento | Quando acontece |
|---|---|
| `onStart()` | uma vez, quando a entidade entra em ação |
| `onUpdate(float dt)` | todo quadro; `dt` = segundos desde o quadro anterior |
| `onTouch(Sprite outro)` | uma vez quando o colisor **encosta** em outro. Vale para objeto sólido (que bloqueia) e não sólido (que atravessa); os dois precisam ter colisor habilitado |

## Sólido ou não? Você escolhe (não é bug)
Cada objeto tem um colisor com a opção **Solid** (no Inspector do editor, ou `self.setSolid(true/false)` / `setCollider(...)` no script (ex.: no `onStart`)).
- **Solid ligado:** bloqueia quem tenta passar (mesa, parede, porta trancada). Encostar ainda dispara `onTouch`.
- **Solid desligado:** todo mundo atravessa (moeda, gatilho invisível, tapete). Também dispara `onTouch`.
- **Colisor desligado:** o objeto ignora tudo e nada o toca.
O que decide se algo *bloqueia* é o **objeto que está no caminho**; a opção Solid de quem anda não muda nada.
Você pode mudar isso durante o jogo, por exemplo, uma porta que começa sólida e vira passável quando o jogador tem a chave
(veja o exemplo `PortaComChave.cpp`). Resumo de receitas:
| Quero... | Colisor | Script |
|---|---|---|
| Parede/mesa comum | habilitado + sólido | nenhum |
| Mesa que também fala | habilitado + sólido | `Falar` |
| Item/gatilho que se pode atravessar | habilitado + não sólido | `Item` / `Falar` |
| Porta que abre com chave | habilitado + sólido | `PortaComChave` |

## Comandos disponíveis dentro do script
**Teclado:** `keyDown(Key::W)` (segurando), `keyPressed(Key::Enter)` (só no quadro em que apertou).
Teclas: `A–Z`, `Num0–Num9`, `Up Down Left Right`, `Space Enter Escape Tab Backspace`, `LeftShift RightShift LeftControl RightControl LeftAlt RightAlt`, `F1–F12`.
**Mouse:** botões Left/Right/Middle via `game().input()`.

**Mover:** `move(dx, dy)` (respeita paredes e tiles sólidos; retorna `true` se bateu), `self.setPosition(x, y)`, `normalized(vec)`.
**Eu mesmo (`self`) e outros (`Sprite`):** `position()`, `bounds()`, `setScale(f)`, `setRotation(graus)`, `setLayer(n)`, `setVisible(b)`, `setName(s)`,
`setSolid(bool)`, `enableCollider(solido)`, `setCollider(offset, tamanho, solido)`, `collidesWith(outro)`, `destroy()`, `entity().name()`, `entity().setTexture("img.png")` (troca a imagem).
**Achar objetos:** `find("nome")` → `Sprite` (teste com `if (obj)` porque pode não existir).
**Cenas:** `changeScene("masmorra")` ou `changeScene("casa", "entrada")` (onde o `player` aparece).
**Câmera:** `cameraFollow(sprite)`, `cameraZoom(3)`, `cameraZoomBy(1.1f)`, `cameraLookAt(x, y)`. Zoom, alvo e limites também se configuram na cena pelo editor.
**Mochila:** `inventory().add("Pocao")`, `.add("Pocao", 3, "icone.png")`, `.remove("Chave")`, `.has("Chave")`, `.count("Moeda")`, `.clear()`; tecla **I** abre; `inventory().setEnabled(false)` desliga.
**Texto e menus:** `say("fala")`, `say("Nome", "fala")` (caixa de diálogo; Enter passa; jogo pausa), `message("aviso rápido", segundos)`, `dialogueOpen()`.
`ask("O que fazer?", {"Atacar", "Curar", "Fugir"})` abre um menu (setas ou W/S, Enter confirma); depois, no `onUpdate`, leia `int r = takeAnswer();` (`-1` = ainda não escolheu, senão 0, 1, 2...).
**Na tela:** `showText("chave", "Vida 10", x, y)` / `hideText("chave")`, `showBar("chave", x, y, largura, fração_0_a_1, {r,g,b,a})` / `hideBar`, `clearHud()`. Posições em pixels da janela (texto tem ~16 px de altura numa janela de 640 px).
**Som:** `playSound("blip.wav")`, `playMusic("musica.ogg")`, `playMusic("m.ogg", false)` (sem repetir), `stopMusic()`. Arquivos em `assets/` (wav, ogg, flac). Sem arquivo ou sem placa de som: só avisa no console.
**Tempo:** `after(2.0f, [this]{ ... })` roda depois de 2 s; `every(1.0f, [this]{ ... })` repete; `cancelTimers()`.
**Criar objetos:** `Sprite s = spawn("moeda", "relic.png", x, y, "Item");` (o último é o nome do script, opcional), depois `s.setCollider({0,0}, {16,16}, false);`.
**Animação (spritesheet):** `self.setFrames(4, 4)` (colunas, linhas), `self.setFrame(n)`, `playAnimation(primeiro, último, quadros_por_segundo)`, `stopAnimation()`.
**Sorteio:** `randomInt(1, 6)`, `randomFloat()` (0 a 1), `chance(0.25f)` (25% de dar `true`).
**Tiles:** `getTile("chao", x, y)`, `setTile("chao", x, y, id)`, `tileAt("chao", ponto_do_mundo)` (-1 = vazio).
**Salvar/carregar:** `saveGame(1)`, `loadGame(1)`, `hasSave(1)` (slots 1, 2, 3...; arquivo `saves/slotN.json`). Guarda a cena, a posição do `player`, a mochila e os números de `value()`. Para lembrar coisas (ex.: baú já aberto), use `value("bau1") = 1;` e confira ao entrar na cena.
**Jogo:** `quitGame()`.
**Números globais:** `value("pontos") += 1;` (valem entre cenas; começam em 0).
**Tipos:** `Vec2 {x,y}`, `Rect {x,y,width,height}`, `Sprite`.
Obs.: o menu do `ask` só aparece depois que as falas do `say` terminam (ele não fica por cima delas).
Dica: em `onTouch` compare `outro.entity().name() != "player"` para reagir só ao jogador.

## Mapas de tiles
Feitos no editor (aba **Tiles**). Tiles marcados como **sólidos** bloqueiam `move()`. Ainda não há API de script para trocar tiles em tempo de jogo.

## Mochila única
O jogo tem **uma só mochila**, compartilhada por todas as cenas e scripts (`inventory()`).

## Jogo por turnos
Não há um "modo turnos" fixo: você monta com os blocos acima (máquina de estados). Exemplo completo e comentado: `Batalha.cpp`
(`ask` para o menu, `takeAnswer` para ler a escolha, `say` para as falas, `showBar` para a vida, `randomInt`/`chance` para dano e erro).
Dica: guarde o "turno" em uma variável (`int turno = 0;`) ou em `value("turno")` e some 1 a cada rodada; para 100 turnos, termine quando `turno >= 100`.

## O que NÃO existe (ainda)
- Física (gravidade), luz, partículas, tiles animados, autotile.
- Fonte própria: o texto do jogo usa uma fonte embutida só com ASCII (acentos aparecem sem acento).
- Digitar texto, mouse nos menus, pathfinding (IA de caminho), rede/multijogador.
- Salvar o estado de cada objeto da cena (itens já coletados, etc.): use `value()` para isso.
- Editar tiles/animação pelo Inspector em tempo de jogo: só por script.
- Se algo faltar, a engine é código aberto seu: dá para acrescentar funções em `Engine/Scripting/include/EasyRPG/Script.hpp`.

## Regras de C++ que ajudam
- Cada frase termina com `;` e blocos usam `{ }`. Números com casas usam `f`: `0.5f`.
- Variáveis dentro da classe (ex.: `float velocidade = 80.f;`) guardam valores entre quadros; são individuais de cada entidade.
- Erro num script não derruba o jogo: aparece `[erro de script]` no console e só aquele script para.
- Não dá para usar `std::cin`/esperar digitação no script: o jogo não pode travar dentro de um evento.
