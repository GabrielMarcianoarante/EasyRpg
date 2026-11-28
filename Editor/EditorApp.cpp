#include "EditorApp.hpp"

#include "EasyRPG/SceneSerializer.hpp"
#include "EasyRPG/MapPackage.hpp"

#include <SFML/Graphics/Image.hpp>

#include "Core/src/Paths.hpp"
#include "Graphics/src/WorldRenderer.hpp"
#include "Resources/src/ResourceAccess.hpp"

#include <imgui-SFML.h>
#include <imgui.h>
#include <imgui_stdlib.h>

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/Window/Event.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <system_error>

namespace fs = std::filesystem;
using easyrpg::Entity;
using easyrpg::Error;
using easyrpg::Vec2;
using easyrpg::detail::ResourceAccess;
using easyrpg::detail::toUtf8;

namespace editor
{
namespace
{
constexpr ImGuiWindowFlags kPanelFlags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                                         ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
                                         ImGuiWindowFlags_NoBringToFrontOnFocus;
constexpr const char* kAssetPayload = "EASYRPG_ASSET";
constexpr float       kRange = 1000000.f;
constexpr float       kMinZoom = 0.25f;
constexpr float       kMaxZoom = 16.f;

const char* dialogTitle(int index)
{
    static const char* titles[] = {"", "Importar PNG", "Abrir pasta do projeto", "Abrir cena", "Salvar cena como",
                                   "Alteracoes nao salvas"};
    return titles[index];
}

void panel(const char* title, float x, float y, float w, float h, ImGuiWindowFlags extra = 0)
{
    ImGui::SetNextWindowPos({x, y});
    ImGui::SetNextWindowSize({w, h});
    ImGui::Begin(title, nullptr, kPanelFlags | extra);
}

void drawOutline(sf::RenderTarget& target, const sf::Transform& transform, const easyrpg::Rect& r, sf::Color color)
{
    const sf::Vector2f points[] = {{r.x, r.y}, {r.right(), r.y}, {r.right(), r.bottom()}, {r.x, r.bottom()}, {r.x, r.y}};
    sf::VertexArray lines(sf::PrimitiveType::LineStrip, 5);
    for (std::size_t i = 0; i < 5; ++i)
        lines[i] = {transform.transformPoint(points[i]), color};
    target.draw(lines);
}
} // namespace

EditorApp::EditorApp() = default;

int EditorApp::run(const fs::path& project, const fs::path& scene)
{
    m_document.openProject(project);

    m_window.create(sf::VideoMode({1360u, 820u}), "EasyRPG Editor");
    if (!m_window.isOpen())
        throw Error("Nao foi possivel criar a janela do editor");
    m_window.setFramerateLimit(60);
    if (!ImGui::SFML::Init(m_window))
        throw Error("Nao foi possivel inicializar o Dear ImGui");
    ImGui::GetIO().IniFilename = nullptr; // layout fixo: nao gravar imgui.ini
    ImGui::StyleColorsDark();

    refreshAssets();
    setStatus("Projeto: " + toUtf8(m_document.projectDir()));
    if (scene.empty())
        openStartScene();
    else
        attempt([&] {
            m_document.openScene(scene.is_absolute() ? scene : m_document.projectDir() / scene);
        }, "Cena aberta");

    sf::Clock   clock;
    std::string title;
    while (m_window.isOpen())
    {
        while (const std::optional event = m_window.pollEvent())
        {
            ImGui::SFML::ProcessEvent(m_window, *event);
            if (event->is<sf::Event::Closed>())
                guarded([this] { m_exit = true; });
        }
        if (m_exit)
            break;

        // Operacoes que descartam texturas rodam antes de o quadro referencia-las.
        if (m_nextFrame)
        {
            const auto action = std::move(m_nextFrame);
            m_nextFrame = nullptr;
            action();
        }

        ImGui::SFML::Update(m_window, clock.restart());
        drawUi();

        const std::string wanted = std::string("EasyRPG Editor - ") + m_document.scene().name() +
                                   (m_document.isDirty() ? " *" : "");
        if (wanted != title)
        {
            title = wanted;
            m_window.setTitle(sf::String::fromUtf8(title.begin(), title.end()));
        }

        m_window.clear(sf::Color(18, 18, 22));
        ImGui::SFML::Render(m_window);
        m_window.display();
    }

    // Fechar antes: o Shutdown destroi cursores que a janela ainda estaria usando
    // (no X11 isso gerava "BadCursor" e codigo de saida 1).
    m_window.close();
    ImGui::SFML::Shutdown();
    return 0;
}

// ------------------------------------------------------------------ operacoes

void EditorApp::openStartScene()
{
    const auto scenes = m_document.listScenes();
    if (scenes.empty())
        return;
    auto main = std::find(scenes.begin(), scenes.end(), "igreja.json"); // inicio do jogo
    if (main == scenes.end())
        main = std::find(scenes.begin(), scenes.end(), "main.json");
    const std::string file = main != scenes.end() ? *main : scenes.front();
    attempt([&] { m_document.openScene(m_document.scenesDir() / fs::u8path(file)); }, "Cena aberta: " + file);
}

void EditorApp::setStatus(const std::string& text, bool error)
{
    m_status = text;
    m_statusIsError = error;
    if (error)
        std::cerr << "[editor] " << text << std::endl;
}

bool EditorApp::attempt(const std::function<void()>& action, const std::string& success)
{
    try
    {
        action();
        if (!success.empty())
            setStatus(success);
        return true;
    }
    catch (const std::exception& e)
    {
        setStatus(e.what(), true);
        return false;
    }
}

void EditorApp::guarded(std::function<void()> action)
{
    if (!saveScript())
        return;
    if (!m_document.isDirty())
    {
        action();
        return;
    }
    m_pending = std::move(action);
    open(Dialog::ConfirmDiscard);
}

Entity* EditorApp::selected() { return m_document.scene().world().find(m_selected); }

void EditorApp::refreshAssets()
{
    m_assets = m_document.listAssets();
    m_scripts = m_document.listScripts();
    if (std::find(m_assets.begin(), m_assets.end(), m_selectedAsset) == m_assets.end())
        m_selectedAsset.clear();
}

void EditorApp::centerView()
{
    if (const Entity* e = selected())
    {
        const Vec2 size = easyrpg::detail::visualSize(*e, m_resources);
        m_viewCenter = e->position() + Vec2{size.x * e->scale().x * 0.5f, size.y * e->scale().y * 0.5f};
    }
    else
        m_viewCenter = {240.f, 160.f};
}

void EditorApp::saveScene()
{
    if (m_document.scenePath().empty())
    {
        m_input = m_document.scene().name();
        open(Dialog::SaveAs);
        return;
    }
    attempt([this] { m_document.save(); }, "Cena salva: " + toUtf8(m_document.scenePath()));
}

void EditorApp::addAsset(const std::string& asset, Vec2 position)
{
    if (m_snap)
    {
        const auto grid = static_cast<float>(m_gridSize);
        position = {std::round(position.x / grid) * grid, std::round(position.y / grid) * grid};
    }
    attempt([&] { select(m_document.addSprite(asset, position)); }, "Sprite adicionado: " + asset);
}

void EditorApp::deleteSelected()
{
    if (m_document.scene().world().destroy(m_selected))
    {
        m_selected = 0;
        m_dragging = false;
        m_document.markDirty();
        setStatus("Entidade excluida");
    }
}

void EditorApp::duplicateSelected()
{
    if (Entity* copy = m_document.scene().world().duplicate(m_selected))
    {
        const auto step = static_cast<float>(m_gridSize);
        attempt([&] { copy->setPosition(copy->position() + Vec2{step, step}); }, "Entidade duplicada");
        select(copy->id());
        m_document.markDirty();
    }
}

// ------------------------------------------------------------------ interface

void EditorApp::drawUi()
{
    updatePlay();
    checkScriptOnDisk();
    handleShortcuts();
    drawMenu();

    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const float  top = ImGui::GetFrameHeight();
    const float  left = std::min(250.f * m_uiScale, display.x * 0.25f);
    const float  right = std::min(320.f * m_uiScale, display.x * 0.32f);
    const float  bottom = std::min(250.f * m_uiScale, display.y * 0.40f);
    const float  height = std::max(1.f, display.y - top);
    const float  middle = std::max(1.f, display.x - left - right);

    panel("Hierarchy", 0.f, top, left, height);
    drawHierarchy();
    ImGui::End();

    panel("Inspector", display.x - right, top, right, height);
    drawInspector();
    ImGui::End();

    panel("Arquivos", left, display.y - bottom, middle, bottom);
    if (ImGui::BeginTabBar("baixo"))
    {
        if (ImGui::BeginTabItem("Assets"))
        {
            drawAssets();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Tiles"))
        {
            drawTiles();
            ImGui::EndTabItem();
        }
        const bool focusConsole = m_focusConsoleTab;
        m_focusConsoleTab = false;
        if (ImGui::BeginTabItem("Console", nullptr, focusConsole ? ImGuiTabItemFlags_SetSelected : 0))
        {
            drawConsole();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::End();

    panel("Centro", left, top, middle, std::max(1.f, height - bottom),
          ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    if (ImGui::BeginTabBar("centro"))
    {
        if (ImGui::BeginTabItem("Cena"))
        {
            m_sceneTabActive = true;
            drawViewport();
            ImGui::EndTabItem();
        }
        const bool focusScript = m_focusScriptTab;
        m_focusScriptTab = false;
        if (ImGui::BeginTabItem("Script", nullptr, focusScript ? ImGuiTabItemFlags_SetSelected : 0))
        {
            m_sceneTabActive = false;
            m_dragging = false;
            drawScriptTab();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::End();

    drawDialogs();
}

void EditorApp::drawMenu()
{
    if (!ImGui::BeginMainMenuBar())
        return;

    if (ImGui::BeginMenu("Arquivo"))
    {
        if (ImGui::MenuItem("Nova cena", "Ctrl+N"))
            guarded([this] { m_document.newScene(); m_selected = 0; setStatus("Nova cena"); });
        if (ImGui::MenuItem("Abrir cena...", "Ctrl+O"))
            guarded([this] { m_input.clear(); open(Dialog::OpenScene); });
        if (ImGui::MenuItem("Salvar", "Ctrl+S"))
            saveScene();
        if (ImGui::MenuItem("Salvar como..."))
        {
            m_input = m_document.scene().name();
            open(Dialog::SaveAs);
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Abrir projeto..."))
            guarded([this] { browse(m_document.projectDir()); open(Dialog::OpenProject); });
        if (ImGui::MenuItem("Importar PNG..."))
        {
            browse(m_browseDir.empty() ? m_document.projectDir() : m_browseDir);
            open(Dialog::Import);
        }
        ImGui::Separator();
        const auto exportFile = [this](const std::string& name, const std::string& ext, const std::string& text)
        {
            const fs::path dir = m_document.projectDir() / "exportados";
            std::error_code ec;
            fs::create_directories(dir, ec);
            const fs::path file = dir / fs::u8path(name + ext);
            easyrpg::detail::writeFileAtomic(file, text);
            setStatus("Exportado: " + toUtf8(file));
        };
        if (ImGui::MenuItem("Exportar so a cena (.easymap)"))
            attempt([&] { exportFile(m_document.scene().name(), ".easymap",
                                     easyrpg::MapPackage::pack(m_document.scene(), m_document.projectDir(), false)); });
        if (ImGui::MenuItem("Exportar cena + PNGs e scripts dela (.easymap)"))
            attempt([&] { exportFile(m_document.scene().name(), ".easymap",
                                     easyrpg::MapPackage::pack(m_document.scene(), m_document.projectDir(), true)); });
        if (ImGui::MenuItem("Exportar projeto inteiro (.easyproject)"))
            attempt([&] {
                if (!m_document.scenePath().empty())
                    m_document.save(); // o pacote le as cenas salvas em scenes/
                exportFile(toUtf8(m_document.projectDir().filename()), ".easyproject",
                           easyrpg::MapPackage::packProject(m_document.projectDir()));
            });
        if (ImGui::MenuItem("Importar cena ou projeto (.easymap / .easyproject)..."))
        {
            browse(m_browseDir.empty() ? m_document.projectDir() : m_browseDir);
            open(Dialog::Import);
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Sair"))
            guarded([this] { m_exit = true; });
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Entidade"))
    {
        if (ImGui::MenuItem("Criar vazia"))
            select(m_document.addEmpty(m_viewCenter));
        if (ImGui::MenuItem("Duplicar", "Ctrl+D", false, selected() != nullptr))
            duplicateSelected();
        if (ImGui::MenuItem("Excluir", "Del", false, selected() != nullptr))
            deleteSelected();
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Exibir"))
    {
        ImGui::MenuItem("Grade", nullptr, &m_showGrid);
        ImGui::MenuItem("Colisores", nullptr, &m_showColliders);
        if (ImGui::MenuItem("Centralizar", "F"))
            centerView();
        ImGui::Separator();
        for (const float scale : {1.f, 1.25f, 1.5f, 2.f})
        {
            const std::string label = "Interface " + std::to_string(static_cast<int>(scale * 100)) + "%";
            if (ImGui::MenuItem(label.c_str(), nullptr, m_uiScale == scale))
            {
                m_uiScale = scale;
                ImGui::GetIO().FontGlobalScale = scale;
            }
        }
        ImGui::EndMenu();
    }

    ImGui::Separator();
    const bool running = m_game.isRunning();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.5f, 0.2f, 1.f));
    if (ImGui::SmallButton(running ? "Reiniciar (F5)" : "Compilar e Jogar (F5)"))
        play();
    ImGui::PopStyleColor();
    if (running && ImGui::SmallButton("Parar"))
    {
        m_game.stop();
        m_building = false;
        setStatus("Parado");
    }
    ImGui::Separator();
    const ImVec4 color = m_statusIsError ? ImVec4(1.f, 0.45f, 0.4f, 1.f) : ImVec4(0.65f, 0.85f, 0.65f, 1.f);
    ImGui::TextColored(color, "%s", m_status.c_str());
    if (m_statusIsError && ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", m_status.c_str());
    ImGui::EndMainMenuBar();
}

void EditorApp::handleShortcuts()
{
    if (m_dialog != Dialog::None)
        return;
    // F5 e Ctrl+S funcionam mesmo enquanto se digita codigo.
    if (ImGui::IsKeyPressed(ImGuiKey_F5, false))
    {
        play();
        return;
    }
    if ((ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S, false)))
    {
        if (m_sceneTabActive)
            saveScene();
        else
            saveScript();
        return;
    }
    if (ImGui::GetIO().WantTextInput)
        return;
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_N))
        guarded([this] { m_document.newScene(); m_selected = 0; setStatus("Nova cena"); });
    else if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_O))
        guarded([this] { m_input.clear(); open(Dialog::OpenScene); });
    else if (!m_sceneTabActive)
        return;
    else if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_D))
        duplicateSelected();
    else if (ImGui::IsKeyPressed(ImGuiKey_Delete, false))
        deleteSelected();
    else if (ImGui::IsKeyPressed(ImGuiKey_F, false))
        centerView();
}

void EditorApp::drawHierarchy()
{
    if (ImGui::Button("+ Vazia"))
        select(m_document.addEmpty(m_viewCenter));
    ImGui::SameLine();
    ImGui::BeginDisabled(selected() == nullptr);
    if (ImGui::Button("Duplicar"))
        duplicateSelected();
    ImGui::SameLine();
    if (ImGui::Button("Excluir"))
        deleteSelected();
    ImGui::EndDisabled();
    ImGui::Separator();

    ImGui::TextDisabled("Cena: %s", m_document.scene().name().c_str());
    for (const Entity* e : m_document.scene().world().entities())
    {
        ImGui::PushID(std::to_string(e->id()).c_str());
        const std::string label = e->name().empty() ? "(sem nome)" : e->name();
        if (ImGui::Selectable((label + "##item").c_str(), e->id() == m_selected))
            select(e->id());
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
            centerView();
        ImGui::PopID();
    }
}

void EditorApp::drawInspector()
{
    Entity* e = selected();
    if (!e)
    {
        ImGui::TextUnformatted("Propriedades da cena");
        ImGui::Separator();
        ImGui::Text("Nome: %s", m_document.scene().name().c_str());
        const easyrpg::Color c = m_document.scene().background();
        float rgb[3] = {c.r / 255.f, c.g / 255.f, c.b / 255.f};
        if (ImGui::ColorEdit3("Fundo", rgb))
        {
            const auto channel = [](float v) {
                return static_cast<std::uint8_t>(std::lround(std::clamp(v, 0.f, 1.f) * 255.f));
            };
            m_document.scene().setBackground({channel(rgb[0]), channel(rgb[1]), channel(rgb[2]), c.a});
            m_document.markDirty();
        }
        ImGui::SeparatorText("Camera do jogo");
        easyrpg::CameraSettings& cam = m_document.scene().camera();
        ImGui::PushItemWidth(-90.f * m_uiScale);
        float zoom = cam.zoom;
        if (ImGui::DragFloat("Zoom", &zoom, 0.05f, 0.25f, 16.f, "%.2fx", ImGuiSliderFlags_AlwaysClamp))
        {
            cam.zoom = zoom;
            m_document.markDirty();
        }
        if (ImGui::BeginCombo("Segue", cam.follow.empty() ? "(ninguem)" : cam.follow.c_str()))
        {
            if (ImGui::Selectable("(ninguem)", cam.follow.empty()))
            {
                cam.follow.clear();
                m_document.markDirty();
            }
            for (const Entity* other : m_document.scene().world().entities())
                if (!other->name().empty() && ImGui::Selectable(other->name().c_str(), other->name() == cam.follow))
                {
                    cam.follow = other->name();
                    m_document.markDirty();
                }
            ImGui::EndCombo();
        }
        float smooth = cam.smooth;
        if (ImGui::SliderFloat("Suavidade", &smooth, 0.f, 20.f, "%.1f"))
        {
            cam.smooth = smooth;
            m_document.markDirty();
        }
        if (ImGui::Checkbox("Nao sair do mapa", &cam.clampToMap))
            m_document.markDirty();
        ImGui::PopItemWidth();
        ImGui::TextDisabled("Zoom 3x = tudo 3 vezes maior.\nSegue: ex. 'player'.");
        ImGui::Spacing();
        ImGui::TextWrapped("Selecione uma entidade na Hierarchy ou no Viewport.");
        return;
    }

    ImGui::PushID(std::to_string(e->id()).c_str()); // evita vazar edicao entre entidades
    // Cada alteracao passa por attempt(): um valor invalido vira mensagem, nao encerra o editor.
    const auto change = [this](const std::function<void()>& action) {
        if (attempt(action))
            m_document.markDirty();
    };
    ImGui::PushItemWidth(-90.f * m_uiScale);

    ImGui::Text("Id: %llu", static_cast<unsigned long long>(e->id()));
    std::string name = e->name();
    if (ImGui::InputText("Nome", &name))
        change([&] { e->setName(name); });

    if (ImGui::BeginCombo("Imagem", e->texture().empty() ? "(nenhuma)" : e->texture().c_str()))
    {
        if (ImGui::Selectable("(nenhuma)", e->texture().empty()))
            change([&] { e->setTexture(""); });
        for (const auto& asset : m_assets)
            if (ImGui::Selectable(asset.c_str(), asset == e->texture()))
                change([&] { e->setTexture(asset); });
        ImGui::EndCombo();
    }
    if (!e->texture().empty() && !ResourceAccess::texture(m_resources, e->texture()))
        ImGui::TextColored({1.f, 0.4f, 1.f, 1.f}, "Imagem ausente ou invalida");

    if (ImGui::BeginCombo("Script", e->script().empty() ? "(nenhum)" : e->script().c_str()))
    {
        if (ImGui::Selectable("(nenhum)", e->script().empty()))
            change([&] { e->setScript(""); });
        for (const auto& script : m_scripts)
        {
            // Privado so aparece na cena dona (pasta scripts/<cena>/).
            const std::size_t slash = script.find('/');
            if (slash != std::string::npos && script.substr(0, slash) != m_document.scene().name())
                continue;
            if (ImGui::Selectable(script.c_str(), script == e->script()))
                change([&] { e->setScript(script); });
        }
        ImGui::EndCombo();
    }
    if (!e->script().empty() && ImGui::Button("Editar script"))
        openScript(e->script());
    if (!e->script().empty() && e->script().find('/') == std::string::npos)
    {
        // Evita mexer em todas as cenas: copia o script publico so para esta cena.
        ImGui::SameLine();
        if (ImGui::Button("Tornar privado (so esta cena)") && saveScript())
            attempt([&] {
                const std::string name = m_document.makeScriptPrivate(e->script(), m_document.scene().name());
                m_scripts = m_document.listScripts();
                change([&] { e->setScript(name); });
                openScript(name);
                setStatus("Copia privada criada: " + name + ".cpp (as outras cenas nao mudam)");
            });
    }

    ImGui::SeparatorText("Transform");
    Vec2 position = e->position();
    if (ImGui::DragFloat2("Posicao", &position.x, 1.f, -kRange, kRange, "%.1f", ImGuiSliderFlags_AlwaysClamp))
        change([&] { e->setPosition(position); });
    Vec2  scale = e->scale();
    float uniform = (std::fabs(scale.x) + std::fabs(scale.y)) * 0.5f;
    if (ImGui::DragFloat("Tamanho", &uniform, 0.05f, 0.05f, 100.f, "%.2fx", ImGuiSliderFlags_AlwaysClamp))
        change([&] { e->setScale({std::copysign(uniform, scale.x), std::copysign(uniform, scale.y)}); });
    scale = e->scale();
    if (ImGui::DragFloat2("Escala", &scale.x, 0.05f, -1000.f, 1000.f, "%.2f", ImGuiSliderFlags_AlwaysClamp))
        change([&] { e->setScale(scale); });
    float rotation = e->rotation();
    if (ImGui::DragFloat("Rotacao", &rotation, 1.f, -360.f, 360.f, "%.1f", ImGuiSliderFlags_AlwaysClamp))
        change([&] { e->setRotation(rotation); });
    int layer = e->layer();
    if (ImGui::InputInt("Camada", &layer))
        change([&] { e->setLayer(std::clamp(layer, -1000000, 1000000)); });
    bool visible = e->visible();
    if (ImGui::Checkbox("Visivel", &visible))
        change([&] { e->setVisible(visible); });

    ImGui::SeparatorText("Colisor");
    easyrpg::Collider collider = e->collider();
    bool changed = ImGui::Checkbox("Habilitado", &collider.enabled);
    changed |= ImGui::Checkbox("Solido (bloqueia)", &collider.solid);
    changed |= ImGui::DragFloat2("Offset", &collider.offset.x, 0.5f, -kRange, kRange, "%.1f",
                                 ImGuiSliderFlags_AlwaysClamp);
    changed |= ImGui::DragFloat2("Tamanho", &collider.size.x, 0.5f, 0.f, kRange, "%.1f",
                                 ImGuiSliderFlags_AlwaysClamp);
    if (changed)
        change([&] { e->setCollider(collider); });
    if (ImGui::Button("Ajustar a imagem"))
        change([&] { m_document.fitCollider(*e); });
    ImGui::TextDisabled("Em pixels da imagem. A rotacao nao\nafeta o colisor.");

    ImGui::PopItemWidth();
    ImGui::PopID();
}

void EditorApp::drawAssets()
{
    if (ImGui::Button("Importar PNG..."))
    {
        browse(m_browseDir.empty() ? m_document.projectDir() : m_browseDir);
        open(Dialog::Import);
    }
    ImGui::SameLine();
    if (ImGui::Button("Atualizar"))
        m_nextFrame = [this] { m_resources.clear(); refreshAssets(); setStatus("Assets atualizados"); };
    ImGui::SameLine();
    ImGui::BeginDisabled(m_selectedAsset.empty());
    if (ImGui::Button("Adicionar a cena"))
        addAsset(m_selectedAsset, m_viewCenter);
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::TextDisabled("Arraste para o Viewport ou clique duas vezes");
    ImGui::Separator();

    if (m_assets.empty())
    {
        ImGui::TextWrapped("Nenhum PNG em assets/. Use 'Importar PNG...'.");
        return;
    }

    const float cell = 92.f * m_uiScale;
    const float thumb = 64.f * m_uiScale;
    const int   columns = std::max(1, static_cast<int>(ImGui::GetContentRegionAvail().x / cell));
    if (!ImGui::BeginTable("assets", columns))
        return;
    for (const auto& asset : m_assets)
    {
        ImGui::TableNextColumn();
        ImGui::PushID(asset.c_str());
        const bool highlighted = asset == m_selectedAsset;
        if (highlighted)
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));

        bool clicked = false;
        if (const sf::Texture* texture = ResourceAccess::texture(m_resources, asset))
        {
            const auto   size = texture->getSize();
            const float  fit = thumb / static_cast<float>(std::max({size.x, size.y, 1u}));
            clicked = ImGui::Button("##asset", {thumb + 8.f, thumb + 8.f});
            const bool   hovered = ImGui::IsItemHovered();
            // A miniatura e desenhada por cima do botao, centralizada e proporcional.
            const sf::Vector2f scaled{static_cast<float>(size.x) * fit, static_cast<float>(size.y) * fit};
            const ImVec2       itemMin = ImGui::GetItemRectMin();
            const ImVec2       offset{itemMin.x + (thumb + 8.f - scaled.x) * 0.5f,
                                      itemMin.y + (thumb + 8.f - scaled.y) * 0.5f};
            ImGui::GetWindowDrawList()->AddImage(static_cast<ImTextureID>(texture->getNativeHandle()), offset,
                                                 {offset.x + scaled.x, offset.y + scaled.y});
            if (hovered)
                ImGui::SetTooltip("%s (%u x %u)", asset.c_str(), size.x, size.y);
        }
        else
            clicked = ImGui::Button("PNG\ninvalido", {thumb + 8.f, thumb + 8.f});

        // O item ativo para arrastar e o botao acima.
        if (ImGui::BeginDragDropSource())
        {
            ImGui::SetDragDropPayload(kAssetPayload, asset.c_str(), asset.size() + 1);
            ImGui::TextUnformatted(asset.c_str());
            ImGui::EndDragDropSource();
        }
        if (highlighted)
            ImGui::PopStyleColor();
        if (clicked)
            m_selectedAsset = asset;
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
            addAsset(asset, m_viewCenter);
        ImGui::TextUnformatted(asset.c_str());
        ImGui::PopID();
    }
    ImGui::EndTable();
}

void EditorApp::renderScene(sf::Vector2u size)
{
    const easyrpg::Color bg = m_document.scene().background();
    m_canvas.clear(sf::Color(bg.r, bg.g, bg.b));

    const Vec2 pixels{static_cast<float>(size.x), static_cast<float>(size.y)};
    const Vec2 center = easyrpg::detail::snapToPixel(m_viewCenter, pixels, m_zoom);
    m_canvas.setView(sf::View({center.x, center.y}, {pixels.x / m_zoom, pixels.y / m_zoom}));

    easyrpg::detail::drawWorld(m_canvas, m_document.scene().world(), m_resources);

    const float halfW = pixels.x * 0.5f / m_zoom;
    const float halfH = pixels.y * 0.5f / m_zoom;
    if (m_showGrid)
    {
        // Afasta as linhas quando o zoom e pequeno para nao virar uma mancha.
        float step = static_cast<float>(m_gridSize);
        while (step * m_zoom < 8.f)
            step *= 2.f;
        sf::VertexArray lines(sf::PrimitiveType::Lines);
        const auto add = [&lines](sf::Vector2f a, sf::Vector2f b, sf::Color color) {
            lines.append({a, color});
            lines.append({b, color});
        };
        const sf::Color faint(255, 255, 255, 28);
        const sf::Color axis(255, 255, 255, 110);
        for (float x = std::floor((center.x - halfW) / step) * step; x <= center.x + halfW; x += step)
            add({x, center.y - halfH}, {x, center.y + halfH}, x == 0.f ? axis : faint);
        for (float y = std::floor((center.y - halfH) / step) * step; y <= center.y + halfH; y += step)
            add({center.x - halfW, y}, {center.x + halfW, y}, y == 0.f ? axis : faint);
        m_canvas.draw(lines);
    }

    if (m_showColliders)
    {
        sf::VertexArray solids(sf::PrimitiveType::Triangles);
        for (const easyrpg::Tilemap& map : m_document.scene().world().tilemaps())
        {
            std::vector<easyrpg::Rect> rects;
            map.solidRectsIn({center.x - halfW, center.y - halfH, halfW * 2.f, halfH * 2.f}, rects);
            for (const auto& r : rects)
            {
                const sf::Color c(255, 60, 60, 80);
                const sf::Vector2f a{r.x, r.y}, b{r.right(), r.y}, d{r.x, r.bottom()}, e{r.right(), r.bottom()};
                for (const auto& v : {a, b, e, a, e, d})
                    solids.append({v, c});
            }
        }
        m_canvas.draw(solids);
    }
    if (m_hoverValid && m_tileTool != TileTool::Select)
        if (const easyrpg::Tilemap* map = activeTilemap())
        {
            int w = 1, h = 1;
            if (m_tileTool == TileTool::Paint)
            {
                w = std::abs(m_palX1 - m_palX0) + 1;
                h = std::abs(m_palY1 - m_palY0) + 1;
            }
            const easyrpg::Rect cell = map->cellRect(m_hoverX, m_hoverY);
            drawOutline(m_canvas, sf::Transform::Identity,
                        {cell.x, cell.y, cell.width * static_cast<float>(w), cell.height * static_cast<float>(h)},
                        sf::Color(255, 255, 255));
        }

    for (const Entity* e : m_document.scene().world().entities())
    {
        const bool isSelected = e->id() == m_selected;
        if (m_showColliders && e->collider().enabled)
            drawOutline(m_canvas, sf::Transform::Identity, e->bounds(),
                        e->collider().solid ? sf::Color(80, 255, 120) : sf::Color(80, 200, 255));
        if (isSelected)
        {
            sf::Transform transform;
            transform.translate({e->position().x, e->position().y});
            transform.rotate(sf::degrees(e->rotation()));
            transform.scale({e->scale().x, e->scale().y});
            const Vec2 origin = e->texture().empty() ? e->collider().offset : Vec2{};
            const Vec2 extent = easyrpg::detail::visualSize(*e, m_resources);
            drawOutline(m_canvas, transform, {origin.x, origin.y, extent.x, extent.y}, sf::Color(255, 210, 40));
        }
    }
    m_canvas.display();
}

void EditorApp::drawViewport()
{
    ImGui::Checkbox("Alinhar a grade", &m_snap);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(80.f * m_uiScale);
    if (ImGui::InputInt("Grade", &m_gridSize))
        m_gridSize = std::clamp(m_gridSize, 1, 512);
    ImGui::SameLine();
    ImGui::Text("Zoom %.0f%%", static_cast<double>(m_zoom * 100.f));
    ImGui::SameLine();
    if (ImGui::Button("Centralizar"))
        centerView();

    const ImVec2       available = ImGui::GetContentRegionAvail();
    const float        footer = ImGui::GetTextLineHeightWithSpacing();
    const sf::Vector2u size{static_cast<unsigned>(std::max(1.f, available.x)),
                            static_cast<unsigned>(std::max(1.f, available.y - footer))};
    if (m_canvas.getSize() != size && !m_canvas.resize(size))
    {
        ImGui::TextUnformatted("Nao foi possivel criar o viewport");
        return;
    }
    renderScene(size);

    const ImVec2       origin = ImGui::GetCursorScreenPos();
    const sf::Vector2f imageSize{static_cast<float>(size.x), static_cast<float>(size.y)};
    ImGui::Image(m_canvas, imageSize);
    ImGui::SetCursorScreenPos(origin);
    ImGui::InvisibleButton("canvas", {imageSize.x, imageSize.y},
                           ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight |
                               ImGuiButtonFlags_MouseButtonMiddle);
    const bool hovered = ImGui::IsItemHovered();
    const bool active = ImGui::IsItemActive();

    const ImGuiIO& io = ImGui::GetIO();
    const Vec2     fromCenter{io.MousePos.x - origin.x - imageSize.x * 0.5f,
                              io.MousePos.y - origin.y - imageSize.y * 0.5f};
    const auto     toWorld = [&] { return m_viewCenter + fromCenter * (1.f / m_zoom); };

    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(kAssetPayload))
            addAsset(static_cast<const char*>(payload->Data), toWorld());
        ImGui::EndDragDropTarget();
    }

    if (hovered && io.MouseWheel != 0.f)
    {
        const Vec2 before = toWorld();
        m_zoom = std::clamp(m_zoom * std::pow(1.2f, io.MouseWheel), kMinZoom, kMaxZoom);
        m_viewCenter += before - toWorld(); // mantem o ponto sob o cursor
    }
    if (active && (ImGui::IsMouseDragging(ImGuiMouseButton_Middle, 0.f) ||
                   ImGui::IsMouseDragging(ImGuiMouseButton_Right, 0.f)))
        m_viewCenter += Vec2{-io.MouseDelta.x, -io.MouseDelta.y} * (1.f / m_zoom);

    // Ferramentas de tiles (pintar, apagar, balde, solido)
    easyrpg::Tilemap* tileMap = m_tileTool != TileTool::Select ? activeTilemap() : nullptr;
    m_hoverValid = false;
    if (tileMap && hovered)
    {
        tileMap->worldToCell(toWorld(), m_hoverX, m_hoverY);
        m_hoverValid = tileMap->inside(m_hoverX, m_hoverY);
    }
    if (hovered && ImGui::IsKeyPressed(ImGuiKey_Escape))
        m_tileTool = TileTool::Select;
    if (tileMap)
    {
        m_dragging = false;
        if (m_hoverValid && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            tileClick(*tileMap, m_hoverX, m_hoverY, true);
        else if (m_hoverValid && active && ImGui::IsMouseDown(ImGuiMouseButton_Left))
            tileClick(*tileMap, m_hoverX, m_hoverY, false);
    }
    else if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        select(m_document.pick(toWorld()));
        if (const Entity* e = selected())
        {
            m_dragging = true;
            m_dragOffset = e->position() - toWorld();
        }
    }
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
        m_dragging = false;
    if (m_dragging && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 3.f))
    {
        if (Entity* e = selected())
        {
            Vec2 target = toWorld() + m_dragOffset;
            if (m_snap)
            {
                const auto grid = static_cast<float>(m_gridSize);
                target = {std::round(target.x / grid) * grid, std::round(target.y / grid) * grid};
            }
            if (target != e->position() && attempt([&] { e->setPosition(target); }))
                m_document.markDirty();
        }
    }

    // Setas movem a selecao em 1 px (ou um passo de grade com Shift).
    if (ImGui::IsWindowFocused() && !io.WantTextInput)
    {
        Vec2 nudge;
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) nudge.x -= 1.f;
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) nudge.x += 1.f;
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) nudge.y -= 1.f;
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) nudge.y += 1.f;
        Entity* e = selected();
        if (e && nudge != Vec2{})
        {
            const float step = io.KeyShift ? static_cast<float>(m_gridSize) : 1.f;
            if (attempt([&] { e->setPosition(e->position() + nudge * step); }))
                m_document.markDirty();
        }
    }

    const Vec2 mouseWorld = toWorld();
    if (m_tileTool != TileTool::Select)
    {
        static const char* names[] = {"", "Pintar", "Apagar", "Balde", "Solido", "Virar objeto"};
        const easyrpg::Tilemap* map = activeTilemap();
        ImGui::TextColored({1.f, 0.85f, 0.3f, 1.f}, "Ferramenta: %s em '%s'   |   Esc: voltar a selecionar   Botao direito: mover camera",
                           names[static_cast<int>(m_tileTool)], map ? map->name.c_str() : "(crie um mapa na aba Tiles)");
    }
    else if (hovered)
        ImGui::Text("X %.0f  Y %.0f   |   Botao direito/meio: mover camera   Roda: zoom",
                    static_cast<double>(mouseWorld.x), static_cast<double>(mouseWorld.y));
    else
        ImGui::TextDisabled("Clique para selecionar, arraste para mover");
}

// ------------------------------------------------------------------ mapa de tiles

easyrpg::Tilemap* EditorApp::activeTilemap()
{
    auto& maps = m_document.scene().world().tilemaps();
    if (maps.empty())
    {
        m_tilemapIndex = -1;
        return nullptr;
    }
    m_tilemapIndex = std::clamp(m_tilemapIndex, 0, static_cast<int>(maps.size()) - 1);
    return &maps[static_cast<std::size_t>(m_tilemapIndex)];
}

void EditorApp::saveTilesetDefaults(const easyrpg::Tilemap& map)
{
    if (map.tileset.empty())
        return;
    easyrpg::SceneSerializer::TilesetInfo info;
    info.tileSize = map.tileSize;
    info.solid = map.solid;
    attempt([&] {
        easyrpg::SceneSerializer::saveTilesetInfo(toUtf8(m_document.assetsDir() / fs::path(map.tileset)), info);
    });
}

// Clique (ou arrasto) no viewport com uma ferramenta de tiles.
void EditorApp::tileClick(easyrpg::Tilemap& map, int x, int y, bool firstClick)
{
    const int x0 = std::min(m_palX0, m_palX1), y0 = std::min(m_palY0, m_palY1);
    const int w = std::abs(m_palX1 - m_palX0) + 1, h = std::abs(m_palY1 - m_palY0) + 1;
    int       columns = 0;
    if (const sf::Texture* texture = ResourceAccess::texture(m_resources, map.tileset))
        columns = static_cast<int>(texture->getSize().x) / std::max(map.tileSize, 1);

    // Tile com transparencia (arvore, pedra...) nunca deve substituir o chao: vai para o mapa de cima
    // ("objetos"), que e criado se nao existir. Devolve o indice do mapa onde o tile 'id' deve ficar.
    // IMPORTANTE: pode dar push_back em tilemaps() e invalidar referencias -> sempre usar indices.
    auto& maps = m_document.scene().world().tilemaps();
    const std::size_t baseIndex = static_cast<std::size_t>(&map - maps.data());
    auto hasAlpha = [&](int id) -> bool
    {
        if (columns <= 0 || id < 0)
            return false;
        const sf::Texture* texture = ResourceAccess::texture(m_resources, maps[baseIndex].tileset);
        if (!texture)
            return false;
        const int         ts = std::max(maps[baseIndex].tileSize, 1);
        const std::string key = maps[baseIndex].tileset + "|" + std::to_string(ts) + "|" +
                                std::to_string(texture->getSize().x) + "x" + std::to_string(texture->getSize().y);
        auto& alpha = m_tileAlpha[key];
        if (alpha.empty())
        {
            const sf::Image image = texture->copyToImage();
            const int       rowsCount = static_cast<int>(image.getSize().y) / ts;
            alpha.assign(static_cast<std::size_t>(std::max(columns * rowsCount, 0)), 0);
            for (int t = 0; t < columns * rowsCount; ++t)
                for (int py = 0; py < ts && !alpha[static_cast<std::size_t>(t)]; ++py)
                    for (int px = 0; px < ts; ++px)
                        if (image.getPixel({static_cast<unsigned>((t % columns) * ts + px),
                                            static_cast<unsigned>((t / columns) * ts + py)}).a < 255)
                        {
                            alpha[static_cast<std::size_t>(t)] = 1;
                            break;
                        }
        }
        return static_cast<std::size_t>(id) < alpha.size() && alpha[static_cast<std::size_t>(id)];
    };
    auto targetFor = [&](int id) -> std::size_t
    {
        if (!hasAlpha(id))
            return baseIndex;
        const easyrpg::Tilemap& base = maps[baseIndex];
        for (const auto& m : maps)
            if (&m != &base && m.tileset == base.tileset && m.layer < base.layer)
                return baseIndex; // ja estamos num mapa de cima: pinta direto nele
        std::size_t target = baseIndex;
        bool        found = false;
        for (std::size_t i = 0; i < maps.size(); ++i)
            if (i != baseIndex && maps[i].tileset == base.tileset && maps[i].width == base.width &&
                maps[i].height == base.height && maps[i].position == base.position && maps[i].layer > base.layer &&
                (!found || maps[i].layer < maps[target].layer))
                target = i, found = true;
        if (!found)
        {
            easyrpg::Tilemap over;
            over.name = "objetos";
            for (const auto& m : maps)
                if (m.name == over.name)
                    over.name = "objetos2";
            over.tileset = base.tileset;
            over.tileSize = base.tileSize;
            over.position = base.position;
            over.solid = base.solid;
            over.layer = base.layer + 5;
            over.resize(base.width, base.height);
            maps.push_back(std::move(over));
            target = maps.size() - 1;
        }
        return target;
    };

    switch (m_tileTool)
    {
    case TileTool::Paint:
        if (columns > 0)
        {
            for (int dy = 0; dy < h; ++dy)
                for (int dx = 0; dx < w; ++dx)
                {
                    const int id = (y0 + dy) * columns + (x0 + dx);
                    maps[targetFor(id)].set(x + dx, y + dy, id);
                }
            m_document.markDirty();
        }
        break;
    case TileTool::Erase:
    {
        // Apaga do mapa mais "na frente" (maior camada) que tenha tile nessa posicao,
        // mesmo que nao seja o mapa selecionado: primeiro objetos, depois o chao.
        const easyrpg::Rect  cell = map.cellRect(x, y);
        const easyrpg::Vec2  center{cell.x + cell.width * 0.5f, cell.y + cell.height * 0.5f};
        easyrpg::Tilemap*    top = nullptr;
        int                  topX = 0, topY = 0;
        for (easyrpg::Tilemap& other : m_document.scene().world().tilemaps())
        {
            int ox = 0, oy = 0;
            other.worldToCell(center, ox, oy);
            if (other.get(ox, oy) >= 0 && (!top || other.layer >= top->layer))
                top = &other, topX = ox, topY = oy;
        }
        if (top)
        {
            top->set(topX, topY, easyrpg::Tilemap::kEmpty);
            m_document.markDirty();
        }
        break;
    }
    case TileTool::Object:
    {
        // Tira o tile mais "na frente" do mapa e cria uma entidade com a mesma figura (quadro do tileset).
        if (!firstClick || columns <= 0)
            break;
        const easyrpg::Rect center_cell = map.cellRect(x, y);
        const easyrpg::Vec2 center{center_cell.x + center_cell.width * 0.5f, center_cell.y + center_cell.height * 0.5f};
        easyrpg::Tilemap*   top = nullptr;
        int                 topX = 0, topY = 0;
        for (easyrpg::Tilemap& other : maps)
        {
            int ox = 0, oy = 0;
            other.worldToCell(center, ox, oy);
            if (other.tileset == map.tileset && other.get(ox, oy) >= 0 && (!top || other.layer >= top->layer))
                top = &other, topX = ox, topY = oy;
        }
        const sf::Texture* texture = ResourceAccess::texture(m_resources, map.tileset);
        if (!top || !texture)
            break;
        const int id = top->get(topX, topY);
        const int rowsCount = static_cast<int>(texture->getSize().y) / std::max(top->tileSize, 1);
        const easyrpg::Rect cell = top->cellRect(topX, topY);
        easyrpg::Entity&    e = m_document.scene().world().createEntity("Tile_" + std::to_string(id));
        e.setTexture(top->tileset);
        e.setFrames(columns, rowsCount);
        e.setFrame(id);
        e.setPosition({cell.x, cell.y});
        e.setLayer(top->layer + 1);
        easyrpg::Collider collider;
        collider.size = {static_cast<float>(top->tileSize), static_cast<float>(top->tileSize)};
        collider.solid = top->isSolidTile(id);
        collider.enabled = collider.solid;
        e.setCollider(collider);
        top->set(topX, topY, easyrpg::Tilemap::kEmpty);
        select(e.id());
        m_tileTool = TileTool::Select; // volta a selecionar para ja editar o script
        m_document.markDirty();
        break;
    }
    case TileTool::Fill:
        if (firstClick && columns > 0)
        {
            const int id = y0 * columns + x0;
            if (hasAlpha(id))
            {
                // Balde com tile transparente: marca a mesma regiao no mapa de cima, sem apagar o chao.
                const int                        target = static_cast<int>(targetFor(id));
                const easyrpg::Tilemap&          src = maps[baseIndex];
                const int                        from = src.get(x, y);
                std::vector<std::pair<int, int>> pending{{x, y}};
                std::vector<char>                seen(static_cast<std::size_t>(src.width) * static_cast<std::size_t>(src.height), 0);
                while (!pending.empty())
                {
                    const auto [cx, cy] = pending.back();
                    pending.pop_back();
                    if (!src.inside(cx, cy) || src.get(cx, cy) != from)
                        continue;
                    char& flag = seen[static_cast<std::size_t>(cy) * static_cast<std::size_t>(src.width) + static_cast<std::size_t>(cx)];
                    if (flag)
                        continue;
                    flag = 1;
                    maps[static_cast<std::size_t>(target)].set(cx, cy, id);
                    pending.push_back({cx + 1, cy});
                    pending.push_back({cx - 1, cy});
                    pending.push_back({cx, cy + 1});
                    pending.push_back({cx, cy - 1});
                }
            }
            else
                map.fill(x, y, id);
            m_document.markDirty();
        }
        break;
    case TileTool::Solid:
        if (firstClick && map.get(x, y) >= 0)
        {
            const int  id = map.get(x, y);
            const bool value = !map.isSolidTile(id);
            for (auto& m : m_document.scene().world().tilemaps())
                if (m.tileset == map.tileset)
                    m.setSolidTile(id, value);
            saveTilesetDefaults(map);
            m_document.markDirty();
        }
        break;
    case TileTool::Select:
        break;
    }
}

void EditorApp::drawTiles()
{
    auto&             maps = m_document.scene().world().tilemaps();
    easyrpg::Tilemap* map = activeTilemap();

    ImGui::BeginChild("tiles_left", {250.f * m_uiScale, 0.f}, ImGuiChildFlags_Borders);
    ImGui::PushItemWidth(-80.f * m_uiScale);

    if (ImGui::BeginCombo("Mapa", map ? map->name.c_str() : "(nenhum)"))
    {
        for (std::size_t i = 0; i < maps.size(); ++i)
            if (ImGui::Selectable((maps[i].name + "##map" + std::to_string(i)).c_str(), static_cast<int>(i) == m_tilemapIndex))
                m_tilemapIndex = static_cast<int>(i);
        ImGui::EndCombo();
    }

    // Ferramentas
    struct Tool { const char* label; TileTool tool; };
    const Tool tools[] = {{"Selecionar", TileTool::Select}, {"Pintar", TileTool::Paint}, {"Apagar", TileTool::Erase},
                          {"Balde", TileTool::Fill}, {"Solido", TileTool::Solid}, {"Virar objeto", TileTool::Object}};
    for (std::size_t i = 0; i < 6; ++i)
    {
        if (i > 0 && i != 3)
            ImGui::SameLine();
        const bool on = m_tileTool == tools[i].tool;
        if (on)
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        if (ImGui::Button(tools[i].label))
            m_tileTool = tools[i].tool;
        if (on)
            ImGui::PopStyleColor();
    }
    if (m_tileTool == TileTool::Solid)
        ImGui::TextWrapped("Clique num tile (na paleta ou no mapa) para ele bloquear ou deixar passar. Vermelho = bloqueia.");
    else if (m_tileTool == TileTool::Object)
        ImGui::TextWrapped("Clique num tile do mapa (porta, bau...) para transforma-lo em objeto da hierarquia, onde voce pode por script e colisor.");
    else
        ImGui::TextDisabled("Pintar: escolha tiles na paleta ->\n(arraste para pegar varios)");

    if (map)
    {
        ImGui::SeparatorText("Este mapa");
        ImGui::InputText("Nome", &map->name);
        int layer = map->layer;
        if (ImGui::InputInt("Camada", &layer))
        {
            map->layer = std::clamp(layer, -1000000, 1000000);
            m_document.markDirty();
        }
        if (ImGui::Checkbox("Visivel", &map->visible))
            m_document.markDirty();
        if (m_resizeW == 0)
            m_resizeW = map->width, m_resizeH = map->height;
        ImGui::InputInt("Largura", &m_resizeW, 0);
        ImGui::InputInt("Altura", &m_resizeH, 0);
        if (ImGui::Button("Redimensionar"))
        {
            const int w = m_resizeW, h = m_resizeH;
            if (attempt([&] { map->resize(w, h); }, "Mapa redimensionado"))
                m_document.markDirty();
        }
        ImGui::SameLine();
        if (ImGui::Button("Excluir mapa"))
        {
            maps.erase(maps.begin() + m_tilemapIndex);
            m_resizeW = 0;
            m_document.markDirty();
            ImGui::PopItemWidth();
            ImGui::EndChild();
            return;
        }
    }

    ImGui::SeparatorText("Novo mapa");
    ImGui::InputText("Nome##novo", &m_newMapName);
    if (ImGui::BeginCombo("Tileset", m_newMapTileset.empty() ? "(escolha)" : m_newMapTileset.c_str()))
    {
        for (const auto& asset : m_assets)
            if (ImGui::Selectable(asset.c_str(), asset == m_newMapTileset))
            {
                m_newMapTileset = asset;
                easyrpg::SceneSerializer::TilesetInfo info;
                if (easyrpg::SceneSerializer::loadTilesetInfo(toUtf8(m_document.assetsDir() / fs::path(asset)), info) &&
                    info.tileSize > 0)
                    m_newMapTileSize = info.tileSize;
            }
        ImGui::EndCombo();
    }
    ImGui::InputInt("Tile (px)", &m_newMapTileSize, 0);
    ImGui::InputInt("Largura##novo", &m_newMapW, 0);
    ImGui::InputInt("Altura##novo", &m_newMapH, 0);
    if (ImGui::Button("Criar mapa"))
        attempt([&] {
            if (m_newMapTileset.empty())
                throw Error("Escolha um tileset (PNG importado em Assets)");
            const sf::Texture* texture = ResourceAccess::texture(m_resources, m_newMapTileset);
            if (!texture)
                throw Error("Nao foi possivel abrir " + m_newMapTileset);
            easyrpg::Tilemap t;
            t.name = m_newMapName.empty() ? "mapa" : m_newMapName;
            t.tileset = m_newMapTileset;
            t.tileSize = std::clamp(m_newMapTileSize, 1, 1024);
            if (static_cast<unsigned>(t.tileSize) > texture->getSize().x || static_cast<unsigned>(t.tileSize) > texture->getSize().y)
                throw Error("O tile (px) e maior que a imagem");
            // Hierarquia: 1o mapa = chao (-10), 2o = objetos (-5), 3o em diante = TOPO (10000+), que cobre sprites/jogador (copas, telhados)
            t.layer = maps.size() < 2 ? -10 + 5 * static_cast<int>(maps.size()) : 10000 + 5 * static_cast<int>(maps.size() - 2);
            t.resize(std::clamp(m_newMapW, 1, 512), std::clamp(m_newMapH, 1, 512));
            easyrpg::SceneSerializer::TilesetInfo info;
            if (easyrpg::SceneSerializer::loadTilesetInfo(toUtf8(m_document.assetsDir() / fs::path(m_newMapTileset)), info))
                t.solid = info.solid;
            maps.push_back(std::move(t));
            m_tilemapIndex = static_cast<int>(maps.size()) - 1;
            m_resizeW = 0;
            m_palX0 = m_palY0 = m_palX1 = m_palY1 = 0;
            m_tileTool = TileTool::Paint;
            m_document.markDirty();
        }, "Mapa criado: pinte no Viewport");
    if (ImGui::Button("Importar tileset (PNG)..."))
    {
        browse(m_browseDir.empty() ? m_document.projectDir() : m_browseDir);
        open(Dialog::Import);
    }
    ImGui::PopItemWidth();
    ImGui::EndChild();
    ImGui::SameLine();

    // Paleta do tileset
    ImGui::BeginChild("tiles_palette", {0.f, 0.f}, ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar);
    map = activeTilemap();
    if (!map)
    {
        ImGui::TextWrapped("Nenhum mapa nesta cena. Importe um PNG de tileset, escolha-o em 'Novo mapa' e clique em 'Criar mapa'. "
                           "Dica: o PNG e uma grade de quadradinhos do mesmo tamanho (16x16 e o mais comum).");
        ImGui::EndChild();
        return;
    }
    const sf::Texture* texture = ResourceAccess::texture(m_resources, map->tileset);
    if (!texture || map->tileSize <= 0)
    {
        ImGui::TextColored({1.f, 0.4f, 1.f, 1.f}, "Tileset ausente ou invalido: %s", map->tileset.c_str());
        ImGui::EndChild();
        return;
    }
    const int columns = static_cast<int>(texture->getSize().x) / map->tileSize;
    const int rows = static_cast<int>(texture->getSize().y) / map->tileSize;
    if (columns <= 0 || rows <= 0)
    {
        ImGui::TextUnformatted("A imagem e menor que um tile.");
        ImGui::EndChild();
        return;
    }
    const float shown = std::max(1.f, std::floor(32.f * m_uiScale / static_cast<float>(map->tileSize))) *
                        static_cast<float>(map->tileSize); // tamanho de cada tile na tela
    const float scale = shown / static_cast<float>(map->tileSize);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("palette", {shown * static_cast<float>(columns), shown * static_cast<float>(rows)});
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 end{origin.x + shown * static_cast<float>(columns), origin.y + shown * static_cast<float>(rows)};
    draw->AddRectFilled(origin, end, IM_COL32(40, 40, 48, 255));
    draw->AddImage(static_cast<ImTextureID>(texture->getNativeHandle()), origin,
                   {origin.x + static_cast<float>(texture->getSize().x) * scale,
                    origin.y + static_cast<float>(texture->getSize().y) * scale});
    for (int c = 0; c <= columns; ++c)
        draw->AddLine({origin.x + shown * static_cast<float>(c), origin.y}, {origin.x + shown * static_cast<float>(c), end.y},
                      IM_COL32(255, 255, 255, 30));
    for (int r = 0; r <= rows; ++r)
        draw->AddLine({origin.x, origin.y + shown * static_cast<float>(r)}, {end.x, origin.y + shown * static_cast<float>(r)},
                      IM_COL32(255, 255, 255, 30));
    for (const int id : map->solid)
        if (id < columns * rows)
        {
            const ImVec2 a{origin.x + shown * static_cast<float>(id % columns), origin.y + shown * static_cast<float>(id / columns)};
            draw->AddRectFilled(a, {a.x + shown, a.y + shown}, IM_COL32(255, 60, 60, 90));
        }

    const ImGuiIO& io = ImGui::GetIO();
    const int cellX = std::clamp(static_cast<int>(std::floor((io.MousePos.x - origin.x) / shown)), 0, columns - 1);
    const int cellY = std::clamp(static_cast<int>(std::floor((io.MousePos.y - origin.y) / shown)), 0, rows - 1);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Tile %d%s", cellY * columns + cellX, map->isSolidTile(cellY * columns + cellX) ? " (solido)" : "");
    if (ImGui::IsItemActivated())
    {
        if (m_tileTool == TileTool::Solid)
        {
            const int  id = cellY * columns + cellX;
            const bool value = !map->isSolidTile(id);
            for (auto& m : maps)
                if (m.tileset == map->tileset)
                    m.setSolidTile(id, value);
            saveTilesetDefaults(*map);
            m_document.markDirty();
        }
        else
        {
            m_palX0 = m_palX1 = cellX;
            m_palY0 = m_palY1 = cellY;
            if (m_tileTool == TileTool::Select || m_tileTool == TileTool::Erase)
                m_tileTool = TileTool::Paint;
        }
    }
    else if (ImGui::IsItemActive() && m_tileTool != TileTool::Solid)
    {
        m_palX1 = cellX;
        m_palY1 = cellY;
    }
    m_palX0 = std::clamp(m_palX0, 0, columns - 1);
    m_palX1 = std::clamp(m_palX1, 0, columns - 1);
    m_palY0 = std::clamp(m_palY0, 0, rows - 1);
    m_palY1 = std::clamp(m_palY1, 0, rows - 1);
    const ImVec2 sa{origin.x + shown * static_cast<float>(std::min(m_palX0, m_palX1)),
                    origin.y + shown * static_cast<float>(std::min(m_palY0, m_palY1))};
    const ImVec2 sb{origin.x + shown * static_cast<float>(std::max(m_palX0, m_palX1) + 1),
                    origin.y + shown * static_cast<float>(std::max(m_palY0, m_palY1) + 1)};
    draw->AddRect(sa, sb, IM_COL32(255, 210, 40, 255), 0.f, 0, 2.f);
    ImGui::EndChild();
}

// ------------------------------------------------------------------ dialogos

void EditorApp::browse(const fs::path& directory)
{
    std::error_code ec;
    fs::path        target = fs::absolute(directory, ec).lexically_normal();
    if (ec || !fs::is_directory(target, ec))
    {
        m_dialogError = "Pasta nao encontrada: " + toUtf8(directory);
        return;
    }

    std::vector<fs::path> folders;
    std::vector<fs::path> files;
    fs::directory_iterator it(target, fs::directory_options::skip_permission_denied, ec);
    if (ec)
    {
        m_dialogError = "Sem acesso a pasta: " + ec.message();
        return;
    }
    for (const fs::directory_iterator end; !ec && it != end; it.increment(ec))
    {
        // Um nome impossivel de converter nao pode derrubar o editor.
        try
        {
            const fs::path&   path = it->path();
            const std::string name = path.filename().u8string();
            if (name.empty() || name.front() == '.')
                continue;
            std::error_code entryError;
            if (it->is_directory(entryError))
                folders.push_back(path);
            else if (hasExtension(path, ".png") || hasExtension(path, ".easymap") || hasExtension(path, ".easyproject"))
                files.push_back(path);
        }
        catch (const std::exception&)
        {
        }
    }
    std::sort(folders.begin(), folders.end());
    std::sort(files.begin(), files.end());

    m_browseDir = target;
    m_browseEntries = std::move(folders);
    m_browseEntries.insert(m_browseEntries.end(), files.begin(), files.end());
    m_input = toUtf8(m_browseDir);
    m_dialogError.clear();
}

void EditorApp::drawFileBrowser(bool pickDirectory)
{
    ImGui::TextUnformatted(pickDirectory ? "Pasta (cole um caminho e pressione Enter):"
                                         : "Pasta ou arquivo .png / .easymap / .easyproject (cole um caminho e pressione Enter):");
    ImGui::SetNextItemWidth(-1.f);
    bool     import = false;
    fs::path chosen;
    if (ImGui::InputText("##path", &m_input, ImGuiInputTextFlags_EnterReturnsTrue))
    {
        const fs::path  typed = easyrpg::detail::fromUtf8(m_input);
        std::error_code ec;
        if (!pickDirectory && fs::is_regular_file(typed, ec))
        {
            chosen = typed;
            import = true;
        }
        else
            browse(typed);
    }
    if (ImGui::Button("Subir um nivel"))
        browse(m_browseDir.parent_path());

    ImGui::BeginChild("entries", {560.f * m_uiScale, 300.f * m_uiScale}, ImGuiChildFlags_Borders);
    fs::path enter;
    for (const auto& path : m_browseEntries)
    {
        std::error_code ec;
        const bool      folder = fs::is_directory(path, ec);
        if (pickDirectory && !folder)
            continue;
        const std::string label = (folder ? "[pasta] " : "") + path.filename().u8string();
        if (ImGui::Selectable(label.c_str(), false, ImGuiSelectableFlags_NoAutoClosePopups))
        {
            if (folder)
                enter = path;
            else
            {
                chosen = path;
                import = true;
            }
        }
    }
    ImGui::EndChild();
    if (!enter.empty())
        browse(enter); // fora do laco: browse() altera a lista

    if (import)
    {
        try
        {
            if (hasExtension(chosen, ".easymap") || hasExtension(chosen, ".easyproject"))
            {
                const auto result = easyrpg::MapPackage::unpack(easyrpg::detail::readFile(chosen), m_document.projectDir());
                refreshAssets();
                std::string notes;
                for (const auto& n : result.notes)
                    notes += "  | " + n;
                setStatus(result.sceneCount > 1
                              ? std::to_string(result.sceneCount) + " cenas importadas (Arquivo > Abrir cena)" + notes
                              : "Cena importada como '" + result.sceneName + "' (Arquivo > Abrir cena)" + notes);
                m_dialog = Dialog::None;
                ImGui::CloseCurrentPopup();
                return;
            }
            const std::string asset = m_document.importPng(chosen);
            refreshAssets();
            m_selectedAsset = asset;
            setStatus("PNG importado como assets/" + asset);
            m_dialog = Dialog::None;
            ImGui::CloseCurrentPopup();
        }
        catch (const std::exception& e)
        {
            m_dialogError = e.what();
        }
    }
    if (pickDirectory && ImGui::Button("Abrir esta pasta"))
    {
        const fs::path directory = m_browseDir;
        m_nextFrame = [this, directory] {
            if (attempt([&] { m_document.openProject(directory); }, "Projeto: " + toUtf8(directory)))
            {
                m_selected = 0;
                m_browseDir.clear();
                closeScript();
                m_game.stop();
                m_building = false;
                m_logPath.clear();
                m_log.clear();
                refreshAssets();
                openStartScene();
            }
        };
        m_dialog = Dialog::None;
        ImGui::CloseCurrentPopup();
    }
}

void EditorApp::drawDialogs()
{
    if (m_requested != Dialog::None && m_dialog == Dialog::None)
    {
        m_dialog = m_requested;
        m_requested = Dialog::None;
        if (m_dialog != Dialog::Import && m_dialog != Dialog::OpenProject)
            m_dialogError.clear();
        ImGui::OpenPopup(dialogTitle(static_cast<int>(m_dialog)));
    }
    if (m_dialog == Dialog::None)
        return;

    const ImVec2 display = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({display.x * 0.5f, display.y * 0.5f}, ImGuiCond_Appearing, {0.5f, 0.5f});
    if (!ImGui::BeginPopupModal(dialogTitle(static_cast<int>(m_dialog)), nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        m_dialog = Dialog::None;
        return;
    }

    const auto close = [this] {
        m_dialog = Dialog::None;
        ImGui::CloseCurrentPopup();
    };

    switch (m_dialog)
    {
        case Dialog::Import: drawFileBrowser(false); break;
        case Dialog::OpenProject: drawFileBrowser(true); break;
        case Dialog::OpenScene:
        {
            const auto scenes = m_document.listScenes();
            if (scenes.empty())
                ImGui::TextUnformatted("Nenhuma cena em scenes/.");
            for (const auto& file : scenes)
                if (ImGui::Selectable(file.c_str(), false, ImGuiSelectableFlags_NoAutoClosePopups,
                                      {360.f * m_uiScale, 0.f}))
                {
                    try
                    {
                        m_document.openScene(m_document.scenesDir() / fs::u8path(file));
                        m_selected = 0;
                        setStatus("Cena aberta: " + file);
                        close();
                    }
                    catch (const std::exception& e)
                    {
                        m_dialogError = e.what();
                    }
                }
            break;
        }
        case Dialog::SaveAs:
        {
            ImGui::TextUnformatted("Nome da cena (salva em scenes/<nome>.json):");
            if (ImGui::IsWindowAppearing())
                ImGui::SetKeyboardFocusHere();
            ImGui::SetNextItemWidth(360.f * m_uiScale);
            const bool enter = ImGui::InputText("##name", &m_input, ImGuiInputTextFlags_EnterReturnsTrue);
            std::error_code ec;
            const bool      exists = isValidFileName(m_input) &&
                                fs::exists(m_document.pathForSceneName(m_input), ec) &&
                                m_document.pathForSceneName(m_input) != m_document.scenePath();
            if (exists)
                ImGui::TextColored({1.f, 0.75f, 0.3f, 1.f}, "Ja existe: salvar vai substituir o arquivo.");
            // Sobrescrever outra cena exige clique explicito; Enter nao basta.
            if (ImGui::Button(exists ? "Substituir" : "Salvar") || (enter && !exists))
            {
                try
                {
                    m_document.saveAs(m_input);
                    setStatus("Cena salva: " + toUtf8(m_document.scenePath()));
                    close();
                }
                catch (const std::exception& e)
                {
                    m_dialogError = e.what();
                }
            }
            break;
        }
        case Dialog::ConfirmDiscard:
            ImGui::TextUnformatted("A cena tem alteracoes nao salvas. Descartar?");
            if (ImGui::Button("Descartar"))
            {
                const auto action = std::move(m_pending);
                m_pending = nullptr;
                close();
                // A acao pode pedir outro dialogo; ele abre no proximo quadro.
                if (action)
                    action();
            }
            break;
        case Dialog::None: break;
    }

    if (m_dialog != Dialog::None)
    {
        if (!m_dialogError.empty())
        {
            ImGui::PushTextWrapPos(560.f * m_uiScale);
            ImGui::TextColored({1.f, 0.45f, 0.4f, 1.f}, "%s", m_dialogError.c_str());
            ImGui::PopTextWrapPos();
        }
        if (m_dialog == Dialog::ConfirmDiscard)
            ImGui::SameLine();
        if (ImGui::Button("Cancelar") || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            m_pending = nullptr;
            close();
        }
    }
    ImGui::EndPopup();
}
} // namespace editor
