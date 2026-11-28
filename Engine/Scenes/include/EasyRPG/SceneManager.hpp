#pragma once

#include "EasyRPG/Scene.hpp"

#include <map>
#include <memory>
#include <vector>

namespace easyrpg
{
/// Mantem as cenas em memoria. Sempre existe uma cena atual (comeca com "main").
/// Referencias Scene& permanecem validas ate a cena ser removida.
class SceneManager
{
public:
    SceneManager();

    /// Lanca Error se o nome estiver vazio ou ja existir. Nao troca a cena atual.
    Scene& create(const std::string& name);
    Scene* find(const std::string& name);
    /// Lanca Error se a cena nao existir.
    void switchTo(const std::string& name);
    /// A cena atual nao pode ser removida (retorna false).
    bool remove(const std::string& name);

    Scene& current() { return *m_current; }
    std::vector<std::string> names() const;

private:
    std::map<std::string, std::unique_ptr<Scene>> m_scenes;
    Scene*                                        m_current = nullptr;
};
} // namespace easyrpg
