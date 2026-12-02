#pragma once

#include <filesystem>
#include <string>

namespace easyrpg::detail
{
// Todas as strings da API sao UTF-8 (importante para pastas com acento no Windows).
std::filesystem::path fromUtf8(const std::string& text);
std::string           toUtf8(const std::filesystem::path& path); // sempre com '/'
std::filesystem::path executableDirectory();                     // vazio se desconhecido

/// Le o arquivo inteiro. Lanca easyrpg::Error em caso de falha.
std::string readFile(const std::filesystem::path& path);

/// Grava em arquivo temporario e substitui o destino. Cria as pastas necessarias.
void writeFileAtomic(const std::filesystem::path& path, const std::string& data);
} // namespace easyrpg::detail
