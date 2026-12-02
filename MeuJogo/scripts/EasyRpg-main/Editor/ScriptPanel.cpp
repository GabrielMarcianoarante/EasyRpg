// Aba de scripts, botao Jogar e console.
#include "EditorApp.hpp"

#include "Core/src/Paths.hpp"

#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_stdlib.h>

#include <algorithm>
#include <fstream>
#include <iterator>

namespace fs = std::filesystem;
using easyrpg::Error;
using easyrpg::detail::toUtf8;

namespace editor
{
bool EditorApp::saveScript()
{
    if (m_scriptPath.empty() || !m_scriptDirty)
        return true;
    if (m_scriptConflict)
    {
        setStatus("O arquivo mudou fora do editor. Na aba Script, escolha qual versao manter.", true);
        m_focusScriptTab = true;
        return false;
    }
    return attempt([this] {
        // Confere de novo no momento de gravar, para nao apagar o que veio do VS Code.
        std::error_code ec;
        if (fs::exists(m_document.scriptPath(m_scriptPath), ec) &&
            m_document.readScript(m_scriptPath) != m_scriptOnDisk)
        {
            m_scriptConflict = true;
            m_focusScriptTab = true;
            throw Error("O arquivo mudou fora do editor. Na aba Script, escolha qual versao manter.");
        }
        m_document.writeScript(m_scriptPath, m_scriptText);
        m_scriptOnDisk = m_scriptText;
        m_scriptDirty = false;
        setStatus("Script salvo: " + m_scriptPath + ".cpp");
    });
}

void EditorApp::openScript(const std::string& name)
{
    if (name == m_scriptPath)
    {
        m_focusScriptTab = true;
        return;
    }
    // Salva o script anterior para nunca perder codigo ao trocar de arquivo.
    if (!saveScript())
        return;
    attempt([&] {
        m_scriptText = m_document.readScript(name);
        m_scriptOnDisk = m_scriptText;
        m_scriptPath = name;
        m_scriptDirty = false;
        m_scriptConflict = false;
        m_focusScriptTab = true;
    });
}

void EditorApp::closeScript()
{
    m_scriptPath.clear();
    m_scriptText.clear();
    m_scriptOnDisk.clear();
    m_scriptDirty = false;
    m_scriptConflict = false;
}

void EditorApp::checkScriptOnDisk()
{
    if (ImGui::GetTime() < m_nextDiskCheck)
        return;
    m_nextDiskCheck = ImGui::GetTime() + 1.0;
    m_scripts = m_document.listScripts(); // scripts criados no VS Code aparecem sozinhos
    if (m_scriptPath.empty())
        return;
    try
    {
        const std::string disk = m_document.readScript(m_scriptPath);
        if (disk == m_scriptOnDisk)
            return;
        if (m_scriptDirty)
            m_scriptConflict = true;
        else
        {
            m_scriptText = disk;
            m_scriptOnDisk = disk;
            // Tira o foco para o campo de texto nao manter a versao antiga.
            ImGui::ClearActiveID();
        }
    }
    catch (const Error&)
    {
        if (!m_scriptDirty)
            closeScript(); // apagado ou renomeado
    }
}

void EditorApp::openInVsCode()
{
    const fs::path engine = easyrpg::detail::fromUtf8(EASYRPG_ENGINE_DIR);
    const fs::path file = m_scriptPath.empty() ? fs::path{} : m_document.scriptPath(m_scriptPath);
    if (launchVsCode(engine, file))
        setStatus("Abrindo no VS Code...");
    else
        setStatus("VS Code nao encontrado. Instale-o ou abra a pasta da engine manualmente.", true);
}

void EditorApp::drawScriptTab()
{
    ImGui::BeginChild("lista", {190.f * m_uiScale, 0.f}, ImGuiChildFlags_Borders);
    ImGui::SetNextItemWidth(-1.f);
    ImGui::InputTextWithHint("##novo", "NomeDoScript", &m_newScriptName);
    ImGui::SetNextItemWidth(-1.f);
    ImGui::Combo("##modelo", &m_templateIndex, "Em branco\0Movimento WASD\0Porta\0Item coletavel\0NPC patrulha\0");
    ImGui::Checkbox("Privado (so esta cena)", &m_newScriptPrivate);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Publico: funciona em todas as cenas.\nPrivado: so funciona na cena aberta e nao afeta as outras.");
    if (ImGui::Button("Criar script", {-1.f, 0.f}) && saveScript())
    {
        attempt([this] {
            const std::string name = m_document.createScript(
                m_newScriptName, static_cast<ScriptTemplate>(m_templateIndex),
                m_newScriptPrivate ? m_document.scene().name() : std::string{});
            m_newScriptName.clear();
            m_scripts = m_document.listScripts();
            openScript(name);
        });
    }
    if (ImGui::Button("Abrir no VS Code", {-1.f, 0.f}) && saveScript())
        openInVsCode();
    ImGui::Separator();
    for (const auto& script : m_scripts)
    {
        const bool isPrivate = script.find('/') != std::string::npos;
        const std::string label = (isPrivate ? "[privado] " : "[publico] ") + script + ".cpp";
        if (ImGui::Selectable(label.c_str(), script == m_scriptPath))
            openScript(script);
    }
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::BeginGroup();
    if (m_scriptPath.empty())
    {
        ImGui::TextWrapped("COMECE AQUI\n\n"
                           "1. Clique em um script na lista (ex.: Jogador.cpp).\n"
                           "2. Mude um valor, como a velocidade.\n"
                           "3. Aperte F5 para compilar e jogar.\n\n"
                           "Para um script novo: digite um nome, escolha um modelo, crie, selecione "
                           "uma entidade e use o campo Script do Inspector.");
    }
    else
    {
        ImGui::Text("%s.cpp%s", m_scriptPath.c_str(), m_scriptDirty ? " *" : "");
        ImGui::SameLine();
        if (ImGui::SmallButton("Salvar (Ctrl+S)"))
            saveScript();
        if (easyrpg::Entity* e = selected())
        {
            ImGui::SameLine();
            if (ImGui::SmallButton(("Usar em '" + e->name() + "'").c_str()))
            {
                const std::size_t slash = m_scriptPath.find('/');
                if (slash != std::string::npos && m_scriptPath.substr(0, slash) != m_document.scene().name())
                    setStatus("Script privado de outra cena: nao pode ser usado aqui", true);
                else
                {
                    e->setScript(m_scriptPath);
                    m_document.markDirty();
                    setStatus("Script ligado a " + e->name());
                }
            }
        }
        if (m_scriptConflict)
        {
            ImGui::TextColored({1.f, 0.75f, 0.3f, 1.f}, "Arquivo alterado fora do editor:");
            ImGui::SameLine();
            if (ImGui::SmallButton("Recarregar do disco"))
            {
                const std::string name = m_scriptPath;
                closeScript();
                openScript(name);
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("Manter a minha"))
            {
                attempt([this] { m_scriptOnDisk = m_document.readScript(m_scriptPath); });
                m_scriptConflict = false;
            }
        }
        // O id inclui o arquivo para nao reaproveitar o historico de outro script.
        if (ImGui::InputTextMultiline(("##codigo" + m_scriptPath).c_str(), &m_scriptText,
                                      {-1.f, std::max(60.f, ImGui::GetContentRegionAvail().y)},
                                      ImGuiInputTextFlags_AllowTabInput))
            m_scriptDirty = true;
    }
    ImGui::EndGroup();
}

void EditorApp::play()
{
    if (!saveScript())
        return;
    if (m_document.scenePath().empty())
    {
        saveScene(); // abre "Salvar como"
        setStatus("Salve a cena e aperte Jogar novamente", true);
        return;
    }
    if (m_document.scenePath().parent_path() != m_document.scenesDir())
    {
        setStatus("Para jogar, a cena precisa estar na pasta scenes/ do projeto", true);
        return;
    }
    if (m_document.isDirty() && !attempt([this] { m_document.save(); }))
        return;

    std::error_code sameError;
    if (!fs::equivalent(m_document.projectDir(), fs::u8path(EASYRPG_GAME_DIR), sameError))
    {
        setStatus("Jogar compila os scripts de " EASYRPG_GAME_DIR
                  ". Para usar outra pasta: cmake -B build -DEASYRPG_GAME_DIR=<pasta>",
                  true);
        return;
    }

    // 1a etapa: compilar. updatePlay() abre o jogo se der certo.
    m_game.stop();
    m_logPath = fs::u8path(EASYRPG_BUILD_DIR) / "easyrpg_log.txt";
    std::vector<fs::path> arguments{"--build", fs::u8path(EASYRPG_BUILD_DIR), "--target", "MeuJogo"};
    if (std::string(EASYRPG_CONFIG).size() > 0)
        arguments.insert(arguments.end(), {"--config", EASYRPG_CONFIG});
    m_building = attempt([&] { m_game.start(fs::u8path(EASYRPG_CMAKE), arguments, m_logPath); },
                         "Compilando... aguarde");
    m_focusConsoleTab = m_building;
}

void EditorApp::updatePlay()
{
    if (!m_building || m_game.isRunning())
        return;
    m_building = false;
    m_nextLogRead = 0.0;
    m_focusConsoleTab = true;
    if (m_game.exitCode() != 0)
    {
        setStatus("Erro de compilacao: veja o Console", true);
        return;
    }
#ifdef _WIN32
    const fs::path program = easyrpg::detail::executableDirectory() / "MeuJogo.exe";
#else
    const fs::path program = easyrpg::detail::executableDirectory() / "MeuJogo";
#endif
    m_logPath = fs::u8path(EASYRPG_BUILD_DIR) / "easyrpg_jogo.txt";
    attempt([&] {
        m_game.start(program, {m_document.projectDir(), m_document.scenePath().stem()}, m_logPath);
    }, "Jogo em execucao");
}

void EditorApp::drawConsole()
{
    // Le o log no maximo duas vezes por segundo.
    if (!m_logPath.empty() && ImGui::GetTime() >= m_nextLogRead)
    {
        m_nextLogRead = ImGui::GetTime() + 0.5;
        std::ifstream file(m_logPath, std::ios::binary);
        if (file)
        {
            file.seekg(0, std::ios::end);
            const auto size = static_cast<long long>(file.tellg());
            file.seekg(0);
            // O primeiro erro costuma ser a causa; os seguintes, consequencia.
            m_firstError.clear();
            for (std::string line; std::getline(file, line);)
                // GCC: "arquivo:1:2: error: ..."  MSVC: "arquivo(1,2): error C2143" / "error LNK2019".
                if (line.find(": error") != std::string::npos || line.find(": fatal error") != std::string::npos ||
                    line.find("error LNK") != std::string::npos)
                {
                    m_firstError = line;
                    break;
                }
            file.clear();
            file.seekg(std::max(0LL, size - 8000)); // somente o final
            m_log.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
        }
    }
    if (m_log.empty())
    {
        ImGui::TextDisabled("Mensagens de print() e erros aparecem aqui depois de Jogar (F5).");
        return;
    }
    ImGui::PushTextWrapPos(0.f);
    if (!m_firstError.empty())
    {
        ImGui::TextColored({1.f, 0.45f, 0.4f, 1.f}, "Primeiro erro: %s", m_firstError.c_str());
        ImGui::Separator();
    }
    ImGui::TextUnformatted(m_log.c_str());
    ImGui::PopTextWrapPos();
}
} // namespace editor
