# Como programar na EasyRPG (C++)

## A ideia
Um **script** é uma classe C++. Você o liga a uma **entidade** (personagem, porta, item)
no Inspector. Há 3 momentos:

```cpp
#include <EasyRPG.hpp>

class Inimigo : public easyrpg::Script
{
    float velocidade = 30.f;              // cada entidade tem a sua

    void onStart() override {}            // uma vez, ao começar
    void onUpdate(float dt) override      // todo quadro
    {
        move(velocidade * dt, 0.f);       // multiplique por dt!
    }
    void onTouch(Sprite outro) override   // quando começa a tocar
    {
        if (outro.entity().name() == "player")
            std::cout << "Pegou!" << std::endl;
    }
};

EASYRPG_SCRIPT(Inimigo)                   // obrigatório
```

Regra: **arquivo, classe e `EASYRPG_SCRIPT` com o mesmo nome** (`Inimigo.cpp`).
Use só o que precisar dos três métodos.

## Passo a passo
1. Aba **Script**: digite `Inimigo`, escolha um modelo e clique em *Criar script*.
2. Aba **Cena**: selecione a entidade e, no Inspector, escolha *Script > Inimigo*.
3. **F5**.

## Comandos (dentro do script)
| Quero | Código |
|---|---|
| A própria entidade | `self` |
| Tecla segurada / apertada agora | `keyDown(Key::W)` / `keyPressed(Key::Space)` |
| Andar parando em paredes | `bool bateu = move(dx, dy);` |
| Posição | `self.position().x`, `self.setPosition(100, 50);` |
| Tamanho | `self.setScale(2.f);` |
| Esconder / apagar | `self.setVisible(false);` / `self.destroy();` |
| Achar outra entidade | `Sprite p = find("player"); if (p) { ... }` |
| Estão se tocando? | `self.collidesWith(p)` (os dois com colisor habilitado) |
| Trocar de mapa | `changeScene("house", "entrada_casa");` |
| Câmera | `cameraFollow(self);` `cameraZoom(3.f);` |
| Pontos/itens entre mapas | `value("moedas") += 1;` |
| Mensagem no Console | `std::cout << "oi" << std::endl;` |
| Mouse | `game().input().mouseWorldPosition()` |
| Criar sprite na hora | `Sprite s = game().createSprite("rock.png");` |
| Fechar o jogo | `game().quit();` |

Para a diagonal não ficar mais rápida: `easyrpg::normalized(direcao)`.

## Receitas

**Seguir o jogador**
```cpp
void onUpdate(float dt) override
{
    Sprite p = find("player");
    if (!p) return;
    const Vec2 d = easyrpg::normalized(p.position() - self.position()) * (25.f * dt);
    move(d.x, d.y);
}
```

**Porta que só abre com 1 item**
```cpp
void onTouch(Sprite outro) override
{
    if (outro.entity().name() == "player" && value("itens") >= 1)
        changeScene("house", "entrada_casa");
}
```

## Cuidados
- Colisor **sólido** bloqueia e **não** dispara `onTouch` ao encostar.
  Para detectar toque, um dos dois não pode ser sólido.
- Depois de `self.destroy()`, não use mais `self`: faça `return`.
- `changeScene` usa o nome do arquivo em `scenes/`, sem `.json`. A entidade do jogador
  precisa se chamar `player`.
- O jogo começa na cena aberta no editor.
- `value(...)` zera quando o jogo fecha (não há save de progresso).
- Mudou o código? Precisa compilar de novo (F5 faz isso).
- Erro de compilação: resolva sempre o **primeiro**. Confira `;`, chaves e `};` no fim da classe.

## Interface propria (menus, paineis, botoes)

Tudo no `onUI(float dt)`: ele roda **todo quadro, mesmo com o jogo pausado** (o `onUpdate` nao).

```cpp
void onUI(float) override
{
    if (keyPressed(Key::Tab)) pauseGame(true);          // congela os onUpdate
    drawRect(20, 20, 200, 80, {15,15,30,230}, {255,255,255,255}, 2); // x,y,larg,alt,cor,contorno,espessura
    drawText("Ola", 30, 30, {255,220,90,255});          // escala automatica (ou passe a escala)
    drawImage("icone.png", 30, 50, 16, 16);             // de assets/ (largura/altura 0 = original)
    Vec2 m = uiMouse();                                 // mouse na mesma coordenada do drawRect
    Vec2 tela = screenSize();
}
```

Medidas de texto: `canvas().textWidth("abc")`, `canvas().textHeight()`.
Menu pronto: `easyrpg::Menu` (veja `MeuJogo/scripts/MenuPausa.cpp`): `menu.title(..).items({..})`,
`menu.show()`, e `int r = menu.run(game());` no `onUI` (-1 nada, 0.. escolhido, `Menu::kCancel` = Esc).
Com `pauseGame(true)` o Esc nao fecha o jogo: ele e do seu menu.

## Camera sem mexer na engine
`cameraTarget("nome", suavidade)` faz a camera seguir qualquer entidade pelo nome; `cameraTarget("player")` volta.
Exemplo: `MeuJogo/scripts/CameraNoInimigo.cpp` (tecla C).

## Audio (musica e sons)
Coloque wav/ogg/flac em `MeuJogo/assets/` (copie o arquivo para la) e chame pelo nome:
`playSound("blip.wav", volume, pitch)`, `playMusic("tema.ogg")`, `stopMusic()`.
Volume gradual: `playMusicFadeIn("tema.ogg", 3)` (sobe em 3 s), `fadeMusic(20, 2)` (vai a 20% em 2 s),
`fadeOutMusic(2)` (apaga e para), `setMusicVolume(50)`, `setMusicPitch(0.8f)`, `pauseMusic()`, `resumeMusic()`.
Os fades rodam na engine e continuam ao trocar de cena.

## Tela de inicio
`scenes/titulo.json` + `scripts/TelaInicio.cpp`; e a primeira cena do jogo. "Novo Jogo" vai para `mansao`.
