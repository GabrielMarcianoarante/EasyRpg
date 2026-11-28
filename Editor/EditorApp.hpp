#pragma once

#include "EditorDocument.hpp"
#include "PlayProcess.hpp"

#include "EasyRPG/Tilemap.hpp"

#include <SFML/Graphics/RenderTexture.hpp>
#include <SFML/Graphics/RenderWindow.hpp>

#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace editor
{
/// Interface do editor (Dear ImGui). As regras ficam em EditorDocument.
class EditorApp
{
public:
    EditorApp();
    int run(const std::filesystem::path& project, const std::filesystem::path& scene);

private:
    enum class Dialog { None, Import, OpenProject, OpenScene, SaveAs, ConfirmDiscard };

    void drawUi();
    void drawMenu();
    void drawHierarchy();
    void drawInspector();
    void drawAssets();
    void drawTiles();
    easyrpg::Tilemap* activeTilemap();
    void saveTilesetDefaults(const easyrpg::Tilemap& map);
    void tileClick(easyrpg::Tilemap& map, int x, int y, bool firstClick);
    void drawViewport();
    void drawScriptTab();
    void drawConsole();
    bool saveScript();
    void openScript(const std::string& path);
    void closeScript();
    void play();
    void updatePlay();
    void checkScriptOnDisk();
    void openInVsCode();
    void openStartScene();
    void renderScene(sf::Vector2u size);
    void drawDialogs();
    void drawFileBrowser(bool pickDirectory);
    void handleShortcuts();

    /// Executa uma operacao e mostra o resultado/erro na barra de status.
    bool attempt(const std::function<void()>& action, const std::string& success = "");
    void setStatus(const std::string& text, bool error = false);
    /// Executa agora, ou pede confirmacao se houver alteracoes nao salvas.
    void guarded(std::function<void()> action);
    void open(Dialog dialog) { m_requested = dialog; }
    void browse(const std::filesystem::path& directory);
    void saveScene();
    void addAsset(const std::string& asset, easyrpg::Vec2 position);
    void deleteSelected();
    void duplicateSelected();
    easyrpg::Entity* selected();
    void select(easyrpg::EntityId id) { m_selected = id; }
    void refreshAssets();
    void centerView();

    sf::RenderWindow         m_window;
    sf::RenderTexture        m_canvas;
    easyrpg::ResourceManager m_resources;
    EditorDocument           m_document{m_resources};

    easyrpg::EntityId        m_selected = 0;
    std::vector<std::string> m_assets;
    std::string              m_selectedAsset;

    easyrpg::Vec2 m_viewCenter{240.f, 160.f};
    float         m_zoom = 2.f;
    bool          m_showGrid = true;
    bool          m_snap = true;
    int           m_gridSize = 8;
    bool          m_showColliders = true;
    float         m_uiScale = 1.f;

    // Mapa de tiles
    enum class TileTool { Select, Paint, Erase, Fill, Solid, Object };
    TileTool    m_tileTool = TileTool::Select;
    int         m_tilemapIndex = -1;
    int         m_palX0 = 0, m_palY0 = 0, m_palX1 = 0, m_palY1 = 0; ///< selecao na paleta (em tiles)
    int         m_hoverX = 0, m_hoverY = 0;
    bool        m_hoverValid = false;
    std::string m_newMapName = "mapa";
    std::string m_newMapTileset;
    int         m_newMapTileSize = 16, m_newMapW = 30, m_newMapH = 20;
    int         m_resizeW = 0, m_resizeH = 0;
    std::map<std::string, std::vector<char>> m_tileAlpha; ///< por tileset: 1 = o tile tem partes transparentes

    bool          m_dragging = false;
    easyrpg::Vec2 m_dragOffset;

    std::string m_status = "Pronto";
    bool        m_statusIsError = false;
    bool        m_exit = false;

    // Scripts e execucao
    std::vector<std::string> m_scripts;
    std::string              m_scriptPath;
    std::string              m_scriptText;
    std::string              m_scriptOnDisk; // conteudo lido: detecta edicao no VS Code
    bool                     m_scriptConflict = false;
    double                   m_nextDiskCheck = 0.0;
    bool                     m_building = false;
    std::string              m_newScriptName;
    int                      m_templateIndex = 0;
    bool                     m_newScriptPrivate = false; // true: so funciona na cena atual
    bool                     m_scriptDirty = false;
    bool                     m_sceneTabActive = true;
    bool                     m_focusScriptTab = false;
    bool                     m_focusConsoleTab = false;
    PlayProcess              m_game;
    std::filesystem::path    m_logPath;
    std::string              m_log;
    std::string              m_firstError;
    double                   m_nextLogRead = 0.0;

    // Dialogos
    Dialog                             m_requested = Dialog::None;
    Dialog                             m_dialog = Dialog::None;
    std::function<void()>              m_pending;   // aguardando confirmacao
    std::function<void()>              m_nextFrame; // trocas de recursos fora do desenho
    std::string                        m_input;
    std::string                        m_dialogError;
    std::filesystem::path              m_browseDir;
    std::vector<std::filesystem::path> m_browseEntries;
};
} // namespace editor
