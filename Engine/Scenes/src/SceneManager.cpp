#include "EasyRPG/SceneManager.hpp"
#include "EasyRPG/Error.hpp"

namespace easyrpg
{
SceneManager::SceneManager()
{
    m_current = &create("main");
}

Scene& SceneManager::create(const std::string& name)
{
    if (name.empty())
        throw Error("O nome da cena nao pode ser vazio");
    if (m_scenes.count(name) != 0)
        throw Error("Ja existe uma cena chamada: " + name);
    auto& slot = m_scenes[name];
    slot = std::make_unique<Scene>(name);
    return *slot;
}

Scene* SceneManager::find(const std::string& name)
{
    const auto it = m_scenes.find(name);
    return it == m_scenes.end() ? nullptr : it->second.get();
}

void SceneManager::switchTo(const std::string& name)
{
    Scene* scene = find(name);
    if (!scene)
        throw Error("Cena inexistente: " + name);
    m_current = scene;
}

bool SceneManager::remove(const std::string& name)
{
    if (name == m_current->name())
        return false;
    return m_scenes.erase(name) > 0;
}

std::vector<std::string> SceneManager::names() const
{
    std::vector<std::string> result;
    for (const auto& entry : m_scenes)
        result.push_back(entry.first);
    return result;
}
} // namespace easyrpg
