#pragma once

// Estado e operacoes do editor, sem nenhuma dependencia da interface (testavel isoladamente).
#include "EasyRPG/Error.hpp"
#include "EasyRPG/ResourceManager.hpp"
#include "EasyRPG/Scene.hpp"

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace editor
{
enum class ScriptTemplate { Empty, Movement, Door, Item, Patrol };

class EditorDocument
{
public:
    explicit EditorDocument(easyrpg::ResourceManager& resources);

    /// Abre a pasta de um projeto e comeca uma cena vazia.
    void openProject(const std::filesystem::path& directory);
    const std::filesystem::path& projectDir() const { return m_projectDir; }
    std::filesystem::path assetsDir() const { return m_projectDir / "assets"; }
    std::filesystem::path scenesDir() const { return m_projectDir / "scenes"; }

    easyrpg::Scene& scene() { return *m_scene; }
    const std::filesystem::path& scenePath() const { return m_scenePath; } ///< vazio = nunca salva
    bool isDirty() const { return m_dirty; }
    void markDirty() { m_dirty = true; }

    void newScene();
    /// Em caso de erro, a cena atual e mantida.
    void openScene(const std::filesystem::path& path);
    void save(); ///< exige scenePath()
    /// Salva em scenes/<nome>.json; o nome tambem passa a ser o nome da cena.
    void saveAs(const std::string& name);
    std::filesystem::path pathForSceneName(const std::string& name) const;

    /// Caminhos dos PNGs relativos a assets/, em ordem alfabetica.
    std::vector<std::string> listAssets() const;
    std::vector<std::string> listScenes() const; ///< nomes de arquivo em scenes/

    /// Valida e copia um PNG para assets/. Nunca sobrescreve: se houver outro arquivo
    /// diferente com o mesmo nome, acrescenta _1, _2... Retorna o caminho relativo.
    std::string importPng(const std::filesystem::path& source);

    /// Nomes das classes (arquivo scripts/<Nome>.cpp), em ordem alfabetica.
    std::vector<std::string> listScripts() const;
    /// Cria scripts/<Nome>.cpp a partir de um modelo e retorna o nome. Nunca sobrescreve.
    /// privateScene vazio = publico (todas as cenas); com nome da cena = privado (scripts/<cena>/Nome.cpp).
    std::string createScript(const std::string& name, ScriptTemplate model, const std::string& privateScene = {});
    /// Copia um script publico para a cena (privado) e retorna o novo nome "cena/Nome".
    std::string makeScriptPrivate(const std::string& publicName, const std::string& scene);
    std::filesystem::path scriptPath(const std::string& name) const;
    std::string           readScript(const std::string& name) const;
    void                  writeScript(const std::string& name, const std::string& text) const;

    easyrpg::EntityId addSprite(const std::string& asset, easyrpg::Vec2 position);
    easyrpg::EntityId addEmpty(easyrpg::Vec2 position);
    /// Ajusta o colisor ao tamanho da imagem.
    void fitCollider(easyrpg::Entity& entity);
    /// Entidade visivel mais a frente sob o ponto, ou 0.
    easyrpg::EntityId pick(easyrpg::Vec2 point);

private:
    easyrpg::ResourceManager&       m_resources;
    std::filesystem::path           m_projectDir;
    std::unique_ptr<easyrpg::Scene> m_scene;
    std::filesystem::path           m_scenePath;
    bool                            m_dirty = false;
};

/// true se o texto pode ser nome de classe C++ (letras, numeros e _).
bool isValidClassName(const std::string& name);
/// true se o texto serve como nome de arquivo no Windows e no Linux.
bool isValidFileName(const std::string& name);
bool hasExtension(const std::filesystem::path& path, const std::string& lowercaseExtension);
} // namespace editor
