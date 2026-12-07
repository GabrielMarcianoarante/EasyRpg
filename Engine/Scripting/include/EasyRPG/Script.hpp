#pragma once

// Base dos scripts em C++. Crie uma classe, herde de easyrpg::Script e
// registre com EASYRPG_SCRIPT(NomeDaClasse).
#include "EasyRPG/Game.hpp"

#include <algorithm>
#include <functional>
#include <random>
#include <vector>
#include <iostream>
#include <memory>
#include <string>

namespace easyrpg
{
class ScriptRunner;

class Script
{
public:
    virtual ~Script() = default;

    /// Uma vez, quando a entidade entra em acao.
    virtual void onStart() {}
    /// Todo quadro. dt = segundos desde o quadro anterior.
    virtual void onUpdate(float dt) { (void)dt; }
    /// Uma vez quando o colisor comeca a tocar outro.
    virtual void onTouch(Sprite other) { (void)other; }
    /// Todo quadro, MESMO com o jogo pausado (pauseGame). Use para menus e interfaces proprias:
    /// leia teclas/mouse e desenhe com drawRect/drawText/drawImage. Nao roda durante fala ou mochila.
    virtual void onUI(float dt) { (void)dt; }

protected:
    Sprite self; ///< a entidade que usa este script

    Game& game() const { return *m_game; }

    bool keyDown(Key key) const { return game().input().isKeyDown(key); }
    bool keyPressed(Key key) const { return game().input().wasKeyPressed(key); }

    /// Entidade da cena atual pelo nome (invalida se nao existir: teste com if).
    Sprite find(const std::string& name) const { return game().findSprite(name); }

    /// Troca de cena no fim do quadro. 'entrance' e onde a entidade "player" aparece.
    void changeScene(const std::string& scene, const std::string& entrance = "");

    /// Move respeitando paredes. Retorna true se bateu.
    bool move(float dx, float dy)
    {
        const MoveResult r = self.moveAndCollide({dx, dy});
        return r.blockedX || r.blockedY;
    }

    void cameraFollow(const Sprite& target)
    {
        const Rect r = target.bounds();
        game().camera().center = {r.x + r.width * 0.5f, r.y + r.height * 0.5f};
    }
    /// Camera passa a seguir a entidade pelo nome (ex.: "inimigo"), ate voce mudar. smooth 0 = instantaneo; maior = mais suave.
    /// Volte com cameraTarget("player"). Nao precisa mexer na engine nem na cena.
    void cameraTarget(const std::string& name, float smooth = 6.f)
    {
        CameraSettings& c = game().scene().camera();
        c.follow = name;
        c.smooth = smooth;
    }
    void cameraZoom(float zoom) { game().camera().zoom = zoom; }
    /// Multiplica o zoom atual (ex.: 1.1 aproxima um pouco, 0.9 afasta).
    void cameraZoomBy(float factor) { game().camera().zoom = std::clamp(game().camera().zoom * factor, 0.25f, 16.f); }
    /// Poe o centro da camera num ponto do mundo.
    void cameraLookAt(float x, float y) { game().camera().center = {x, y}; }

    /// Multiplayer: online() = em dupla; souHost() = sou o Aren (Host); netSend("chave", a, b) manda aos dois; netTake(msg, "prefixo") le.
    bool online() const { return game().online(); }
    bool souHost() const { return game().onlineHost(); }
    void netSend(const std::string& key, int a = 0, int b = 0) { game().netSend(key, a, b); }
    bool netTake(Game::NetMsg& out, const std::string& prefix = "") { return game().netTake(out, prefix); }
    /// Mochila: add("Pocao"), remove("Chave"), count("Moeda"), has("Chave").
    Inventory& inventory() const { return game().inventory(); }
    /// Caixa de dialogo: say("Ola!") ou say("Velho", "Boa sorte!"). Varias chamadas viram varias falas.
    void say(const std::string& text) { game().say("", text); }
    void say(const std::string& speaker, const std::string& text) { game().say(speaker, text); }
    bool dialogueOpen() const { return game().isDialogueOpen(); }
    /// Frase na parte de baixo da tela.
    void message(const std::string& text, float seconds = 2.5f) { game().showMessage(text, seconds); }

    /// Menu de escolha: ask("O que fazer?", {"Atacar", "Fugir"}); depois leia takeAnswer() no onUpdate
    /// (-1 = ainda nao escolheu; senao 0, 1, 2...). O jogo fica pausado enquanto o menu esta aberto.
    void ask(const std::string& prompt, const std::vector<std::string>& options) { game().ask(prompt, options); }
    int  takeAnswer() { return game().takeAnswer(); }

    /// Interface propria (chame no onUI). Coordenadas em pixels da tela do jogo, (0,0) = canto superior esquerdo.
    /// Exemplo: drawRect(20, 20, 200, 80, {15,15,30,230}, {255,255,255,255}, 2); drawText("Ola", 30, 30);
    Canvas& canvas() { return game().canvas(); }
    void    drawRect(float x, float y, float w, float h, UiColor fill, UiColor outline = {0, 0, 0, 0}, float thickness = 0.f)
    {
        canvas().rect(x, y, w, h, fill, outline, thickness);
    }
    void drawText(const std::string& text, float x, float y, UiColor color = {}, float scale = 0.f) { canvas().text(text, x, y, color, scale); }
    void drawImage(const std::string& file, float x, float y, float w = 0.f, float h = 0.f, UiColor tint = {})
    {
        canvas().image(file, x, y, w, h, tint);
    }
    Vec2 screenSize() { return canvas().size(); }
    /// Mouse em coordenadas da tela do jogo (mesmo sistema do drawRect).
    Vec2 uiMouse() { return canvas().mouse(); }
    /// Pausa/retoma os onUpdate de todos os scripts (onUI continua). Abra seu menu com true, feche com false.
    void pauseGame(bool paused) { game().setPaused(paused); }
    bool gamePaused() const { return game().isPaused(); }

    /// Textos/barras fixos na tela. 'key' e um nome seu para atualizar ou apagar depois.
    void setPromptScale(float scale) { game().setPromptScale(scale); }
    void showText(const std::string& key, const std::string& text, float x, float y, UiColor color = {})
    {
        game().showText(key, text, x, y, color);
    }
    void hideText(const std::string& key) { game().hideText(key); }
    void showBar(const std::string& key, float x, float y, float width, float fraction, UiColor color = {80, 200, 80, 255})
    {
        game().showBar(key, x, y, width, fraction, color);
    }
    void hideBar(const std::string& key) { game().hideBar(key); }
    void clearHud() { game().clearHud(); }

    /// Som e musica (arquivos em assets/: wav, ogg, flac).
    /// pitch 1 = normal; 0.5 = grave/lento; 2 = agudo/rapido.
    void playSound(const std::string& file, float volume = 100.f, float pitch = 1.f) { game().audio().playSound(file, volume, pitch); }
    void playMusic(const std::string& file, bool loop = true, float volume = 100.f) { game().audio().playMusic(file, loop, volume); }
    void stopMusic() { game().audio().stopMusic(); }
    /// Volume da musica 0-100: setMusicVolume(30); fadeMusic(100, 3) sobe devagar em 3 s; fadeOutMusic(2) apaga e para.
    void  setMusicVolume(float v) { game().audio().setMusicVolume(v); }
    float musicVolume() { return game().audio().musicVolume(); }
    void  fadeMusic(float volume, float seconds) { game().audio().fadeMusicTo(volume, seconds); }
    void  fadeOutMusic(float seconds) { game().audio().fadeOutMusic(seconds); }
    void  playMusicFadeIn(const std::string& file, float seconds, bool loop = true, float volume = 100.f)
    {
        game().audio().playMusicFadeIn(file, seconds, loop, volume);
    }
    void setMusicPitch(float pitch) { game().audio().setMusicPitch(pitch); }
    void pauseMusic() { game().audio().pauseMusic(); }
    void resumeMusic() { game().audio().resumeMusic(); }
    /// Arquivo da musica tocando agora ("" se nenhuma) e se ela repete: para retomar a trilha depois de um video.
    std::string currentMusic() { return game().audio().currentMusic(); }
    bool        currentMusicLoops() { return game().audio().currentMusicLoops(); }

    /// Tempo: after(2.0f, [this] { ... }) roda uma vez depois de 2 s; every(...) repete. cancelTimers() para tudo.
    void after(float seconds, std::function<void()> action) { m_timers.push_back({seconds, seconds, false, std::move(action)}); }
    void every(float seconds, std::function<void()> action) { m_timers.push_back({seconds, seconds, true, std::move(action)}); }
    void cancelTimers() { m_timers.clear(); }

    /// Animacao de spritesheet em 'self': setFrames(colunas, linhas) antes, depois playAnimation(primeiro, ultimo, quadros_por_segundo).
    void playAnimation(int first, int last, float fps)
    {
        if (m_animOn && m_animFirst == first && m_animLast == last)
            return; // ja tocando: nao reinicia
        m_animFirst = first; m_animLast = last; m_animFps = fps; m_animTime = 0.f; m_animOn = true;
    }
    void stopAnimation(int frame = -1)
    {
        m_animOn = false;
        if (frame >= 0)
            self.setFrame(frame);
    }

    /// Cria um objeto novo na cena (dai use .setCollider(...) etc. no Sprite retornado).
    /// 'script' e o nome da classe (opcional).
    Sprite spawn(const std::string& name, const std::string& texture, float x, float y, const std::string& script = "")
    {
        Entity& e = game().world().createEntity(name);
        e.setTexture(texture);
        e.setPosition({x, y});
        e.setScript(script);
        return Sprite(game().world().track(e.id()));
    }

    /// Sorteio: randomInt(1, 6) inclui os dois extremos; chance(0.25f) = 25% de dar true.
    int   randomInt(int low, int high) { return std::uniform_int_distribution<int>(std::min(low, high), std::max(low, high))(rng()); }
    float randomFloat() { return std::uniform_real_distribution<float>(0.f, 1.f)(rng()); }
    bool  chance(float probability) { return randomFloat() < probability; }

    /// Mapas de tiles: pelo nome do mapa (aba Tiles) e posicao em tiles.
    int  getTile(const std::string& map, int x, int y) const
    {
        const Tilemap* t = game().world().findTilemap(map);
        return t ? t->get(x, y) : -1;
    }
    void setTile(const std::string& map, int x, int y, int tile)
    {
        if (Tilemap* t = game().world().findTilemap(map))
            t->set(x, y, tile);
    }
    /// Tile (do mapa) sob um ponto do mundo; cell recebe x,y em tiles.
    int tileAt(const std::string& map, Vec2 point) const
    {
        const Tilemap* t = game().world().findTilemap(map);
        if (!t)
            return -1;
        int x = 0, y = 0;
        t->worldToCell(point, x, y);
        return t->get(x, y);
    }

    /// Salvar/carregar: guarda cena, posicao do "player", mochila e os numeros de value(). slot 1, 2, 3...
    bool saveGame(int slot = 1);
    bool loadGame(int slot = 1);
    bool hasSave(int slot = 1) const;
    void quitGame() { game().quit(); }

    /// Numero compartilhado entre scripts e cenas (pontos, itens...). Comeca em 0.
    int& value(const std::string& name);

private:
    friend class ScriptRunner;
    struct Timer
    {
        float                 left;
        float                 interval;
        bool                  repeat;
        std::function<void()> action;
    };
public:
    /// Usado pelo modo dupla: os dois jogos sorteiam a mesma sequencia (mesmas falas aleatorias).
    static void seedRng(std::uint32_t seed) { rng().seed(seed); }
private:
    static std::mt19937& rng()
    {
        static std::mt19937 generator{std::random_device{}()};
        return generator;
    }
    void tick(float dt);
    std::vector<Timer> m_timers;
    bool  m_animOn = false;
    int   m_animFirst = 0, m_animLast = 0;
    float m_animFps = 0.f, m_animTime = 0.f;
    Game*         m_game = nullptr;
    ScriptRunner* m_runner = nullptr;
};

namespace detail
{
using ScriptFactory = std::unique_ptr<Script> (*)();
/// Retorna true; usado para registrar antes do main().
/// "file" (__FILE__) define o escopo: scripts/Nome.cpp = publico (todas as cenas);
/// scripts/<cena>/Nome.cpp = privado, registrado como "<cena>/Nome" (so roda nessa cena).
bool registerScript(const char* name, const char* file, ScriptFactory factory);
} // namespace detail
} // namespace easyrpg

/// Coloque no fim do .cpp. O nome da classe e o que aparece no editor.
#define EASYRPG_SCRIPT(ClassName)                                                              \
    namespace                                                                                  \
    {                                                                                          \
    const bool easyrpgRegistered_##ClassName = easyrpg::detail::registerScript(                \
        #ClassName, __FILE__, []() -> std::unique_ptr<easyrpg::Script> { return std::make_unique<ClassName>(); }); \
    }
