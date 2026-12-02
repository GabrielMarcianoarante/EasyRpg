#pragma once

#include "EasyRPG/Camera.hpp"
#include "EasyRPG/Canvas.hpp"
#include "EasyRPG/Audio.hpp"
#include "EasyRPG/Inventory.hpp"
#include "EasyRPG/UiState.hpp"
#include "EasyRPG/Input.hpp"
#include "EasyRPG/ResourceManager.hpp"
#include "EasyRPG/SceneManager.hpp"
#include "EasyRPG/Sprite.hpp"

#include <functional>
#include <memory>
#include <cstdint>
#include <deque>
#include <utility>
#include <map>
#include <string>

namespace easyrpg
{
/// Janela, game loop e ponto de acesso aos sistemas da engine.
class Game
{
public:
    /// Abre a janela. width/height definem tambem a resolucao logica: ao redimensionar,
    /// a imagem e ampliada mantendo a proporcao.
    Game(unsigned width, unsigned height, const std::string& title);
    ~Game();
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    /// Pasta do projeto. Imagens vem de <pasta>/assets (ou da propria pasta, se nao
    /// houver 'assets'); cenas com caminho relativo partem da pasta do projeto.
    /// Padrao: pasta do executavel se ela tiver 'assets'; senao, a pasta atual.
    void        setProjectRoot(const std::string& directory);
    std::string projectRoot() const;

    /// Cria um sprite na cena atual. Lanca Error se a imagem nao puder ser carregada.
    Sprite createSprite(const std::string& texturePath);
    /// Cria uma entidade sem imagem (gatilhos, paredes invisiveis).
    Sprite createEntity(const std::string& name);
    /// Busca por nome na cena atual. O resultado e invalido se nao existir.
    Sprite findSprite(const std::string& name);

    /// Carrega um JSON, torna a cena atual e a retorna. Se ja houver uma cena com o mesmo
    /// nome, o conteudo e substituido (Sprites antigos dela ficam invalidos).
    /// Em caso de erro, nada e alterado.
    Scene& loadScene(const std::string& path);
    /// Salva a cena atual.
    void saveScene(const std::string& path);

    Scene&           scene() { return m_scenes.current(); }
    World&           world() { return scene().world(); }
    SceneManager&    scenes() { return m_scenes; }
    ResourceManager& resources() { return m_resources; }
    const Input&     input() const { return m_input; }
    Input&           inputMutable() { return m_input; }
    Camera&          camera() { return m_camera; }
    /// Mochila do jogo (vale para todas as cenas).
    Inventory&       inventory() { return m_inventory; }

    /// Mostra uma frase na parte de baixo da tela por alguns segundos.
    void showMessage(const std::string& text, float seconds = 2.5f);
    /// Aviso pequeno no canto direito da tela (varios empilham). Ex.: "Aren pegou Chave Negra".
    void showToast(const std::string& text, float seconds = 3.f);

    // ---- Mensagens entre os scripts dos dois jogadores (multiplayer). Sem parceiro, netSend nao faz nada.
    struct NetMsg
    {
        std::string  key;
        int          a = 0, b = 0;
        std::uint8_t from = 0;
    };
    bool online() const { return m_mpActive; }       ///< true = partida em dupla em andamento
    bool onlineHost() const { return m_mpHost; }     ///< true = este jogo e o Host (Aren); false = Client (Mira)
    void netSend(const std::string& key, int a = 0, int b = 0) { if (m_mpActive) m_netOut.push_back({key, a, b, 0}); }
    /// Pega a proxima mensagem recebida cuja chave comeca com "prefix" (false se nao ha).
    bool netTake(NetMsg& out, const std::string& prefix = "")
    {
        for (auto it = m_netIn.begin(); it != m_netIn.end(); ++it)
            if (it->key.compare(0, prefix.size(), prefix) == 0) { out = *it; m_netIn.erase(it); return true; }
        return false;
    }
    // usados so pelo Multiplayer:
    void setOnline(bool active, bool host) { m_mpActive = active; m_mpHost = host; if (!active) { m_netOut.clear(); m_netIn.clear(); } }
    std::deque<NetMsg> takeNetOut() { return std::exchange(m_netOut, {}); }
    void pushNetIn(NetMsg m) { if (m_netIn.size() < 2048) m_netIn.push_back(std::move(m)); }

    /// Caixa de dialogo: as falas entram numa fila; Enter/Espaco/Z passa para a proxima.
    /// O jogo (scripts) fica pausado no Player enquanto houver fala.
    void say(const std::string& speaker, const std::string& text);
    bool isDialogueOpen() const { return !m_dialogue.empty() || m_choice.open; }

    /// Menu de escolha. O resultado vem depois, com takeAnswer() (indice 0,1,2...).
    void ask(const std::string& prompt, const std::vector<std::string>& options);
    /// Retorna a opcao escolhida e esquece; -1 se ainda nao escolheu.
    int  takeAnswer() { const int a = m_answer; m_answer = -1; return a; }

    /// Textos e barras fixos na tela (chave = nome para trocar/apagar depois).
    /// Acessibilidade: tamanho do aviso "[E] ..." (1 = base).
    void setPromptScale(float scale);
    void showText(const std::string& key, const std::string& text, float x, float y, UiColor color = {});
    void hideText(const std::string& key) { m_texts.erase(key); }
    void showBar(const std::string& key, float x, float y, float width, float fraction, UiColor color = {80, 200, 80, 255});
    void hideBar(const std::string& key) { m_bars.erase(key); }
    void clearHud() { m_texts.clear(); m_bars.clear(); }

    /// Tela de desenho para interfaces proprias (use no onUI dos scripts).
    Canvas& canvas() { return m_canvas; }
    /// Pausa os onUpdate dos scripts (onUI continua rodando). Use ao abrir um menu proprio.
    void setPaused(bool paused) { m_paused = paused; }
    bool isPaused() const { return m_paused; }

    Audio& audio() { return m_audio; }
    /// Caminho absoluto de um arquivo relativo a pasta do projeto (ex.: "saves/slot1.json").
    std::string projectPath(const std::string& relative) const { return resolveProjectPath(relative); }

    /// Funcao chamada uma vez por quadro; recebe o tempo decorrido em segundos (max. 0.1).
    void onUpdate(std::function<void(float)> callback) { m_update = std::move(callback); }

    /// 0 remove o limite. Padrao: 60.
    void setFramerateLimit(unsigned fps);

    /// Janela grande (quase a area util da tela, sem ser tela cheia) e sem barras pretas: a largura
    /// logica acompanha a proporcao da janela (a altura continua a mesma). Textos quebram linha sozinhos.
    void fillDesktop();

    /// Executa ate a janela ser fechada ou quit() ser chamado. So pode ser usado uma vez.
    void run();
    void quit() { m_quitRequested = true; }

private:
    struct Window;

    std::string resolveProjectPath(const std::string& path) const;
    void        processEvents();
    void        applyView();
    void        syncSceneCamera();
    void        updateCamera(float dt);
    void        render();

    std::unique_ptr<Window>    m_window; // declarado primeiro: e destruido por ultimo
    ResourceManager            m_resources;
    Audio                      m_audio{m_resources};
    SceneManager               m_scenes;
    Input                      m_input;
    Camera                     m_camera;
    Inventory                  m_inventory;
    Canvas                     m_canvas;
    bool                       m_paused = false;
    std::deque<std::pair<std::string, std::string>> m_dialogue; ///< (quem fala, texto)
    Choice                     m_choice;
    int                        m_answer = -1;
    std::map<std::string, HudText> m_texts;
    std::map<std::string, HudBar>  m_bars;
    std::vector<std::pair<std::string, float>> m_toasts;
    std::deque<NetMsg> m_netIn, m_netOut;
    bool               m_mpActive = false, m_mpHost = false;
    std::string                m_message;
    float                      m_messageTime = 0.f;
    std::string                m_cameraScene; ///< cena cuja camera ja foi aplicada
    std::function<void(float)> m_update;
    std::string                m_projectRoot;
    bool                       m_quitRequested = false;
    bool                       m_finished = false;
};
} // namespace easyrpg
