# EasyRPG Engine V0.2: comece aqui

Faça seu jogo 2D em **C++**, usando a SFML por baixo de uma API simples.

## 1. Instale (uma vez)
- **Visual Studio 2022 ou mais novo** (Community, gratuito), marcando *Desenvolvimento para desktop com C++*.
  Ele é necessário mesmo se você programar no VS Code, porque traz o compilador.
- **Git**: <https://git-scm.com>
- Opcional: **VS Code**.

## 2. Abra
Extraia em um caminho curto (ex.: `C:\dev\EasyRPG`) e dê dois cliques em **`ABRIR_EDITOR.bat`**.
A primeira vez demora e precisa de internet.

## 3. Jogue e mude
1. No editor, aperte **F5** (*Compilar e Jogar*). WASD move; Esc fecha.
2. Abra a aba **Script** e clique em `Jogador.cpp`.
3. Mude `velocidade = 80.f` para `160.f` e aperte **F5** de novo.

Pronto, você já programou. Continue em **[PROGRAMAR.md](PROGRAMAR.md)**.

## Onde mexer
Só na pasta **`MeuJogo/`**:

```
MeuJogo/scripts/   seu código C++ (um .cpp por script)
MeuJogo/scenes/    mapas (feitos no editor)
MeuJogo/assets/    imagens PNG
```

## VS Code (o ícone azul)
Botão **Abrir no VS Code** na aba Script, ou *File > Open Folder* na pasta `EasyRPG`.
Aceite as extensões recomendadas (*C/C++* e *CMake Tools*) e escolha o compilador do Visual Studio.
O editor percebe arquivos salvos no VS Code. Salve lá e aperte F5 no editor.
(Dentro do VS Code, o botão ▷ do CMake com o alvo `MeuJogo` também roda o jogo.)

## Visual Studio (o ícone roxo)
Depois de rodar o `.bat` uma vez, abra a solução criada dentro de `build\`
(`EasyRPG.sln` ou `.slnx`) e aperte F5: o jogo roda. Scripts novos entram ao compilar.

## Editor em 1 minuto
| Quero | Como |
|---|---|
| Adicionar imagem | aba Assets > *Importar PNG...*, depois arraste para a cena |
| Mover | arraste com o mouse |
| Mover a câmera / zoom | botão direito arrasta / roda |
| Parede | Inspector > Colisor: *Habilitado* + *Sólido* |
| Porta ou item | *Habilitado*, **sem** *Sólido* |
| Dar comportamento | Inspector > *Script* |
| Salvar / jogar | Ctrl+S / F5 |
| Letras maiores | Exibir > Interface 150% |

Erros de compilação aparecem na aba **Console**, com o primeiro erro destacado.

## O que foi testado
No Linux: compilação (avisos como erro), testes automáticos e os 5 modelos de script.
**No Windows, esta versão ainda não foi compilada nem executada**, o que inclui o `.bat`,
o botão do VS Code e o *Compilar e Jogar* com o Visual Studio.
Se falhar, copie o primeiro erro e o passo em que aconteceu.

## Ainda não tem
Áudio, texto na tela, animação, tilemap e Ctrl+Z fora da caixa de código. A caixa de código
do editor é simples (sem cores nem autocompletar); para programar bastante, use o VS Code.
A rotação não gira o colisor.

Testes (opcional): `cmake -S . -B build -DEASYRPG_BUILD_TESTS=ON`, compile e rode
`ctest --test-dir build -C Release`.

Versões: SFML 3.0.2, Dear ImGui 1.91.9b (não atualize sozinho), ImGui-SFML 3.0, nlohmann/json 3.12.0.

## Novidades: mapas de tiles, câmera e mochila

**Tileset (mapas):** importe um PNG de tileset (grade de quadradinhos iguais, ex.: 16x16) em *Importar PNG*.
Aba **Tiles** → escolha o tileset → *Criar mapa* → pinte no Viewport.
- Paleta: clique num tile (arraste para pegar vários, estilo carimbo).
- Ferramentas: **Pintar**, **Apagar**, **Balde**, **Sólido** (clique no tile para ele bloquear; fica vermelho).
  As marcações de sólido ficam salvas em `assets/<tileset>.tileset.json` e valem para todos os mapas.
- Tiles com partes transparentes (árvore, pedra, flor) são pintados **automaticamente num mapa "objetos" por cima**, sem apagar o chão; o mapa é criado sozinho. Marcar *Sólido* vale para todos os mapas do mesmo tileset.
- Cada mapa tem *Camada*: crie um mapa de chão (camada baixa) e outro de objetos (árvores, casas) por cima.
- Tilesets de teste: `vila.png` e `masmorra.png`; cenas `vila` e `masmorra`
  (Abrir cena → Jogar, ou `MeuJogo <pasta> vila`).

**Câmera e tamanhos (sem código):** clique no fundo da cena (Inspector) → *Camera do jogo*:
Zoom, *Segue* (ex.: `player`), Suavidade e *Nao sair do mapa*. Em cada sprite, *Tamanho* muda a escala.
Em scripts: `cameraZoom(3)`, `cameraZoomBy(1.1)`, `cameraLookAt(x, y)`, `self.setScale(0.5f)`.

**Mochila:** tecla **I** abre/fecha (jogo pausa). Em scripts:
`inventory().add("Pocao")`, `inventory().remove("Chave")`, `inventory().has("Chave")`,
`inventory().count("Moeda")`, `message("Voce achou uma chave!")`. O script `Item` já faz isso sozinho
(nome do item = nome da entidade; a imagem vira o ícone).

Documentação completa dos comandos: `docs/LINGUAGEM.md`.

**Caixa de texto (diálogo):** em qualquer script, `say("Nao tem nada nessa mesa.")` ou
`say("Velho", "Boa sorte!")` (com nome de quem fala). Várias chamadas viram várias falas; **Enter/Espaço/Z**
passa para a próxima e o jogo fica pausado enquanto houver fala. Para falar ao encostar, ponha o script
`Falar` num objeto com colisor habilitado, sólido ou não (exemplo: entidade `mesa` na cena `vila`).

**Mais comandos para scripts** (menus `ask`, textos/barras na tela, som, timers, `spawn`, animação, sorteio, salvar/carregar,
tiles): veja `docs/LINGUAGEM.md`. Exemplo de batalha por turnos: `MeuJogo/scripts/Batalha.cpp` (o `slime` da cena `vila`).
Som usa SFML Audio; para compilar sem ele: `-DEASYRPG_AUDIO=OFF`.

## Scripts publicos e privados

- **Publico**: `MeuJogo/scripts/Nome.cpp`. Vale em todas as cenas (ex.: `Jogador`). Mudou, muda em todas.
- **Privado**: `MeuJogo/scripts/<cena>/Nome.cpp`. So funciona na cena `<cena>`; mudar nao afeta as outras.
  - Na aba Script, marque "Privado (so esta cena)" ao criar.
  - Para uma porta que ja usa um script publico: selecione-a e clique em "Tornar privado (so esta cena)" no Inspector. Isso copia o script so para essa cena.
  - Na cena, o script privado aparece como `cena/Nome`. Usar em outra cena gera erro no Console.
