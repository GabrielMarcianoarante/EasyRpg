#include "EasyRPG/Game.hpp"
#include "EasyRPG/Error.hpp"
#include "EasyRPG/SceneSerializer.hpp"

#include "Core/src/Paths.hpp"
#include "Graphics/src/Hud.hpp"
#include "Graphics/src/WorldRenderer.hpp"
#include "Input/src/SfmlKeyMap.hpp"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/Window/Mouse.hpp>
#include <SFML/Window/Event.hpp>

#include <algorithm>
#include <cmath>
#include <system_error>

namespace easyrpg
{
struct Game::Window
{
    sf::RenderWindow handle;
    Vec2             logicalSize;
    bool             adapt = false; // largura logica acompanha a proporcao da janela (sem barras pretas)
};

namespace
{
std::string defaultProjectRoot()
{
    std::error_code ec;
    const auto      exeDir = detail::executableDirectory();
    if (!exeDir.empty() && std::filesystem::is_directory(exeDir / "assets", ec))
        return detail::toUtf8(exeDir);
    return ".";
}
} // namespace

Game::Game(unsigned width, unsigned height, const std::string& title) : m_window(std::make_unique<Window>())
{
    if (width == 0 || height == 0 || width > 16384 || height > 16384)
        throw Error("Tamanho de janela invalido");

    m_window->logicalSize = {static_cast<float>(width), static_cast<float>(height)};
    m_window->handle.create(sf::VideoMode({width, height}), sf::String::fromUtf8(title.begin(), title.end()));
    if (!m_window->handle.isOpen())
        throw Error("Nao foi possivel criar a janela");
    m_window->handle.setFramerateLimit(60);
    m_window->handle.setKeyRepeatEnabled(false);

    // Por padrao as coordenadas do mundo coincidem com os pixels da janela.
    m_camera.center = {m_window->logicalSize.x * 0.5f, m_window->logicalSize.y * 0.5f};
    setProjectRoot(defaultProjectRoot());
}

Game::~Game() = default;

void Game::setProjectRoot(const std::string& directory)
{
    const auto      root = detail::fromUtf8(directory.empty() ? "." : directory);
    std::error_code ec;
    if (!std::filesystem::is_directory(root, ec))
        throw Error("Pasta do projeto nao encontrada: " + directory);
    m_projectRoot = detail::toUtf8(root);
    const auto assets = root / "assets";
    m_resources.setRoot(std::filesystem::is_directory(assets, ec) ? detail::toUtf8(assets) : m_projectRoot);
}

std::string Game::projectRoot() const { return m_projectRoot; }

std::string Game::resolveProjectPath(const std::string& path) const
{
    auto p = detail::fromUtf8(path);
    if (p.is_relative())
        p = detail::fromUtf8(m_projectRoot) / p;
    return detail::toUtf8(p.lexically_normal());
}

Sprite Game::createSprite(const std::string& texturePath)
{
    // Carrega antes de criar: se falhar, a cena nao muda.
    const TextureInfo info = m_resources.loadTexture(texturePath);

    World&  w = world();
    Entity& e = w.createEntity(detail::toUtf8(detail::fromUtf8(texturePath).stem()));
    e.setTexture(detail::toUtf8(detail::fromUtf8(texturePath)));
    Collider collider; // desligado, ja com o tamanho da imagem
    collider.size = {static_cast<float>(info.width), static_cast<float>(info.height)};
    e.setCollider(collider);
    return Sprite(w.track(e.id()));
}

Sprite Game::createEntity(const std::string& name)
{
    World&  w = world();
    Entity& e = w.createEntity(name);
    return Sprite(w.track(e.id()));
}

Sprite Game::findSprite(const std::string& name)
{
    const Entity* e = world().findByName(name);
    return e ? Sprite(world().track(e->id())) : Sprite();
}

Scene& Game::loadScene(const std::string& path)
{
    auto loaded = SceneSerializer::load(resolveProjectPath(path));

    // Valida todas as imagens antes de alterar o estado do jogo.
    for (const Entity* e : loaded->world().entities())
        if (!e->texture().empty())
            m_resources.loadTexture(e->texture());

    Scene* target = m_scenes.find(loaded->name());
    if (!target)
        target = &m_scenes.create(loaded->name());
    target->takeContents(*loaded);
    m_scenes.switchTo(target->name());
    return *target;
}

void Game::saveScene(const std::string& path)
{
    SceneSerializer::save(scene(), resolveProjectPath(path));
}

void Game::showMessage(const std::string& text, float seconds)
{
    m_message = text;
    m_messageTime = std::max(seconds, 0.f);
}

void Game::showToast(const std::string& text, float seconds)
{
    m_toasts.emplace_back(text, std::max(seconds, 0.5f));
    if (m_toasts.size() > 4)
        m_toasts.erase(m_toasts.begin());
}

void Game::syncSceneCamera()
{
    const Scene&          current = scene();
    const CameraSettings& settings = current.camera();
    // Ao entrar numa cena, comeca com o zoom escolhido no editor (scripts podem mudar depois).
    if (m_cameraScene == current.name())
        return;
    m_cameraScene = current.name();
    m_camera.zoom = std::max(settings.zoom, 0.05f);
    if (!settings.follow.empty())
        if (const Entity* target = world().findByName(settings.follow))
        {
            const Rect r = target->bounds();
            m_camera.center = {r.x + r.width * 0.5f, r.y + r.height * 0.5f};
        }
}

void Game::ask(const std::string& prompt, const std::vector<std::string>& options)
{
    if (options.empty())
        return;
    m_choice = {prompt, options, 0, true};
    m_answer = -1;
}

void Game::setPromptScale(float scale) { detail::setPromptScale(scale); }

void Game::showText(const std::string& key, const std::string& text, float x, float y, UiColor color)
{
    m_texts[key] = {text, x, y, color};
}

void Game::showBar(const std::string& key, float x, float y, float width, float fraction, UiColor color)
{
    m_bars[key] = {x, y, width, std::clamp(fraction, 0.f, 1.f), color};
}

void Game::say(const std::string& speaker, const std::string& text)
{
    if (!text.empty())
        m_dialogue.emplace_back(speaker, text);
}

void Game::updateCamera(float dt)
{
    syncSceneCamera();
    const CameraSettings& settings = scene().camera();

    if (!settings.follow.empty())
        if (const Entity* target = world().findByName(settings.follow))
        {
            const Rect r = target->bounds();
            const Vec2 goal{r.x + r.width * 0.5f, r.y + r.height * 0.5f};
            // smooth 0 = instantaneo; valores maiores = mais suave (independente do fps).
            const float t = settings.smooth <= 0.f ? 1.f : 1.f - std::exp(-settings.smooth * dt);
            m_camera.center = m_camera.center + (goal - m_camera.center) * t;
        }

    if (settings.clampToMap && !world().tilemaps().empty())
    {
        Rect area = world().tilemaps().front().bounds();
        for (const Tilemap& map : world().tilemaps())
        {
            const Rect b = map.bounds();
            const float right = std::max(area.right(), b.right());
            const float bottom = std::max(area.bottom(), b.bottom());
            area.x = std::min(area.x, b.x);
            area.y = std::min(area.y, b.y);
            area.width = right - area.x;
            area.height = bottom - area.y;
        }
        const float zoom = std::max(0.05f, m_camera.zoom);
        const float halfW = m_window->logicalSize.x * 0.5f / zoom;
        const float halfH = m_window->logicalSize.y * 0.5f / zoom;
        // Mapa menor que a tela: fica centralizado.
        m_camera.center.x = area.width <= 2.f * halfW ? area.x + area.width * 0.5f
                                                       : std::clamp(m_camera.center.x, area.x + halfW, area.right() - halfW);
        m_camera.center.y = area.height <= 2.f * halfH ? area.y + area.height * 0.5f
                                                        : std::clamp(m_camera.center.y, area.y + halfH, area.bottom() - halfH);
    }
}

void Game::setFramerateLimit(unsigned fps) { m_window->handle.setFramerateLimit(fps); }

void Game::fillDesktop()
{
    const sf::Vector2u desk = sf::VideoMode::getDesktopMode().size;
    const unsigned     w = std::max(640u, desk.x * 98u / 100u), h = std::max(480u, desk.y * 90u / 100u);
    m_window->handle.setSize({w, h});
    m_window->handle.setPosition({static_cast<int>((desk.x - w) / 2), 0});
    m_window->adapt = true;
}

void Game::applyView()
{
    const sf::Vector2u pixels = m_window->handle.getSize();
    if (pixels.x == 0 || pixels.y == 0)
        return; // janela minimizada
    if (m_window->adapt)
        m_window->logicalSize.x = m_window->logicalSize.y * static_cast<float>(pixels.x) / static_cast<float>(pixels.y);
    const Vec2 logical = m_window->logicalSize;

    // Letterbox: preserva a proporcao com barras pretas.
    const float   fit = std::min(static_cast<float>(pixels.x) / logical.x, static_cast<float>(pixels.y) / logical.y);
    const sf::Vector2f fraction{logical.x * fit / static_cast<float>(pixels.x),
                                logical.y * fit / static_cast<float>(pixels.y)};
    const float zoom = std::max(0.01f, m_camera.zoom);
    const Vec2  center = detail::snapToPixel(m_camera.center, logical * fit, zoom * fit);

    sf::View view({center.x, center.y}, {logical.x / zoom, logical.y / zoom});
    view.setViewport(sf::FloatRect({(1.f - fraction.x) * 0.5f, (1.f - fraction.y) * 0.5f}, fraction));
    m_window->handle.setView(view);
}

void Game::processEvents()
{
    m_input.beginFrame();
    while (const std::optional event = m_window->handle.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
            m_quitRequested = true;
        else if (event->is<sf::Event::FocusLost>())
            m_input.releaseAll();
        else if (const auto* press = event->getIf<sf::Event::KeyPressed>())
        {
            if (const auto key = detail::toKey(press->code))
                m_input.setKey(*key, true);
        }
        else if (const auto* release = event->getIf<sf::Event::KeyReleased>())
        {
            if (const auto key = detail::toKey(release->code))
                m_input.setKey(*key, false);
        }
        else if (const auto* down = event->getIf<sf::Event::MouseButtonPressed>())
        {
            if (const auto button = detail::toMouseButton(down->button))
                m_input.setMouseButton(*button, true);
        }
        else if (const auto* up = event->getIf<sf::Event::MouseButtonReleased>())
        {
            if (const auto button = detail::toMouseButton(up->button))
                m_input.setMouseButton(*button, false);
        }
    }

    applyView();
    const sf::Vector2i mouse = sf::Mouse::getPosition(m_window->handle);
    const sf::Vector2f world = m_window->handle.mapPixelToCoords(mouse);
    m_input.setMousePosition({static_cast<float>(mouse.x), static_cast<float>(mouse.y)}, {world.x, world.y});
}

void Game::render()
{
    applyView(); // a camera pode ter mudado no update
    m_window->handle.clear(sf::Color::Black);

    const Color        bg = scene().background();
    const sf::View     view = m_window->handle.getView();
    sf::RectangleShape background(view.getSize());
    background.setPosition(view.getCenter() - view.getSize() / 2.f);
    background.setFillColor(sf::Color(bg.r, bg.g, bg.b, bg.a));
    m_window->handle.draw(background);

    detail::drawWorld(m_window->handle, world(), m_resources);
    if (m_input.wasKeyPressed(Key::Tab))
        detail::revealObjective();
    // Cabeca do jogador em coordenadas de tela: o aviso "[E] ..." fica colado nele, onde o olho ja esta.
    Vec2 anchor{};
    bool hasAnchor = false;
    if (const Entity* player = world().findByName("player"))
    {
        const sf::Vector2f vs = view.getSize(), vc = view.getCenter();
        anchor = {(player->position().x + 8.f - (vc.x - vs.x / 2.f)) * m_window->logicalSize.x / vs.x,
                  (player->position().y - (vc.y - vs.y / 2.f)) * m_window->logicalSize.y / vs.y};
        hasAnchor = true;
    }

    // Mochila e mensagens: ficam fixas na tela, sem seguir a camera.
    sf::View hud = m_window->handle.getView();
    hud.setCenter({m_window->logicalSize.x * 0.5f, m_window->logicalSize.y * 0.5f});
    hud.setSize({m_window->logicalSize.x, m_window->logicalSize.y});
    m_window->handle.setView(hud);
    detail::drawHud(m_window->handle, m_window->logicalSize, m_inventory, m_messageTime > 0.f ? m_message : std::string(),
                    m_dialogue.empty() ? nullptr : &m_dialogue.front(), m_resources);
    detail::drawToasts(m_window->handle, m_window->logicalSize, m_toasts);
    // O menu so aparece depois que as falas (say) acabam, para nao ficar em cima delas.
    detail::drawUi(m_window->handle, m_window->logicalSize, m_texts, m_bars, m_dialogue.empty() ? m_choice : Choice{}, hasAnchor ? &anchor : nullptr);
    detail::drawCanvas(m_window->handle, m_canvas, m_resources);
    m_window->handle.display();
}

void Game::run()
{
    if (m_finished)
        throw Error("Game::run() ja foi executado");

    sf::Clock clock;
    while (!m_quitRequested)
    {
        processEvents();
        if (m_quitRequested)
            break;
        // Limita o passo apos travamentos ou arrasto da janela.
        const float dt = std::min(clock.restart().asSeconds(), 0.1f);
        syncSceneCamera();
        {
            // Canvas novo a cada quadro; mouse convertido para a area logica (considera letterbox).
            sf::View hudView = m_window->handle.getView();
            hudView.setCenter({m_window->logicalSize.x * 0.5f, m_window->logicalSize.y * 0.5f});
            hudView.setSize({m_window->logicalSize.x, m_window->logicalSize.y});
            const sf::Vector2f mouse = m_window->handle.mapPixelToCoords(sf::Mouse::getPosition(m_window->handle), hudView);
            m_canvas.beginFrame(m_window->logicalSize, {mouse.x, mouse.y});
        }
        if (!m_dialogue.empty())
        {
            m_inventory.close();
            if (m_input.wasKeyPressed(Key::Enter) || m_input.wasKeyPressed(Key::Space) || m_input.wasKeyPressed(Key::Z))
                m_dialogue.pop_front();
        }
        else if (m_choice.open)
        {
            const int count = static_cast<int>(m_choice.options.size());
            if (m_input.wasKeyPressed(Key::Up) || m_input.wasKeyPressed(Key::W))
                m_choice.cursor = (m_choice.cursor + count - 1) % count;
            if (m_input.wasKeyPressed(Key::Down) || m_input.wasKeyPressed(Key::S))
                m_choice.cursor = (m_choice.cursor + 1) % count;
            if (m_input.wasKeyPressed(Key::Enter) || m_input.wasKeyPressed(Key::Space) || m_input.wasKeyPressed(Key::Z))
            {
                m_answer = m_choice.cursor;
                m_choice.open = false;
            }
        }
        else if (m_inventory.enabled() && m_input.wasKeyPressed(m_inventory.toggleKey()))
            m_inventory.toggle();
        m_audio.update(dt);
        m_messageTime = std::max(0.f, m_messageTime - dt);
        for (auto& t : m_toasts) t.second -= dt;
        m_toasts.erase(std::remove_if(m_toasts.begin(), m_toasts.end(), [](const auto& t) { return t.second <= 0.f; }), m_toasts.end());
        if (m_update)
            m_update(dt);
        if (m_quitRequested)
            break;
        updateCamera(dt);
        render();
    }
    m_finished = true;
    m_window->handle.close();
}
} // namespace easyrpg
