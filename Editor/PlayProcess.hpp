#pragma once

// Executa o jogo em um processo separado: um erro no jogo nao derruba o editor.
#include <filesystem>
#include <string>
#include <vector>

namespace editor
{
class PlayProcess
{
public:
    ~PlayProcess() { stop(); }
    /// Inicia o programa gravando a saida em logFile. Lanca easyrpg::Error em caso de falha.
    void start(const std::filesystem::path& program, const std::vector<std::filesystem::path>& arguments,
               const std::filesystem::path& logFile);
    bool isRunning();
    /// Codigo de saida do ultimo processo (valido quando isRunning() for false).
    int exitCode() const { return m_exitCode; }
    void stop();

private:
    void* m_handle = nullptr; // Windows
    long  m_pid = 0;          // demais sistemas
    int   m_exitCode = 0;
};

/// Abre o VS Code na pasta (e no arquivo, se informado). false se nao for encontrado.
bool launchVsCode(const std::filesystem::path& folder, const std::filesystem::path& file);
} // namespace editor
