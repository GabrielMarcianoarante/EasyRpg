#pragma once

#include "EasyRPG/Script.hpp"

#include <memory>
#include <string>

namespace easyrpg
{
/// Liga as entidades aos scripts C++ registrados. Cada entidade tem seu proprio objeto.
class ScriptRunner
{
public:
    explicit ScriptRunner(Game& game);
    ~ScriptRunner();
    ScriptRunner(const ScriptRunner&) = delete;
    ScriptRunner& operator=(const ScriptRunner&) = delete;

    /// Carrega (se preciso) e ativa scenes/<nome>.json.
    void changeScene(const std::string& name);
    /// Chame uma vez por quadro. Uma excecao desativa somente o script que falhou.
    void update(float dt);
    /// Chame uma vez por quadro, tambem com o jogo pausado: roda o onUI dos scripts da cena atual.
    void updateUI(float dt);
    int  errorCount() const;

private:
    friend class Script;
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};
} // namespace easyrpg
