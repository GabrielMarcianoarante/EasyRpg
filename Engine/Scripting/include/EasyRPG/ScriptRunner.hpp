#pragma once

#include "EasyRPG/Script.hpp"

#include <functional>
#include <memory>
#include <string>
#include <vector>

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
    /// Porteiro de troca de cena (modo dupla): devolve false para segurar a troca (ele mesmo cuida de refazer).
    void setSceneGate(std::function<bool(const std::string&, const std::string&)> gate);
    /// Troca de cena ja liberada pelo porteiro.
    void goScene(const std::string& scene, const std::string& entrance);
    /// Modo dupla: TODOS os numeros de value() (missoes, puzzles, portas, quests...) valem para os dois jogadores,
    /// exceto os que comecam com um destes prefixos (coisas locais: cutscene, estatisticas, classe...).
    void shareValuesExcept(std::vector<std::string> localPrefixes);
    /// Chame todo quadro (mesmo pausado): troca os value() compartilhados com o parceiro.
    void syncValues();
    /// Destrava o jogador (zera "cutscene"/"fuga", despausa). Usado pelo F5 e ao trocar de cena junto com o parceiro.
    void unstick();

private:
    friend class Script;
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};
} // namespace easyrpg
