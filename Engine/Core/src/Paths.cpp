#include "Core/src/Paths.hpp"
#include "EasyRPG/Error.hpp"

#include <fstream>
#include <iterator>
#include <system_error>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace easyrpg::detail
{
std::filesystem::path fromUtf8(const std::string& text)
{
    return std::filesystem::u8path(text);
}

std::string toUtf8(const std::filesystem::path& path)
{
    return path.generic_u8string();
}

std::filesystem::path executableDirectory()
{
#ifdef _WIN32
    std::vector<wchar_t> buffer(32768);
    const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (length == 0 || length >= buffer.size())
        return {};
    return std::filesystem::path(std::wstring(buffer.data(), length)).parent_path();
#else
    std::error_code ec;
    const auto      exe = std::filesystem::read_symlink("/proc/self/exe", ec);
    return ec ? std::filesystem::path{} : exe.parent_path();
#endif
}

std::string readFile(const std::filesystem::path& path)
{
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec))
        throw Error("Arquivo nao encontrado: " + toUtf8(path));
    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw Error("Nao foi possivel abrir: " + toUtf8(path));
    std::string data{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    if (file.bad())
        throw Error("Erro de leitura: " + toUtf8(path));
    return data;
}

void writeFileAtomic(const std::filesystem::path& target, const std::string& data)
{
    auto temporary = target;
    temporary += ".tmp";
    std::error_code ec;
    if (target.has_parent_path())
    {
        std::filesystem::create_directories(target.parent_path(), ec);
        if (ec)
            throw Error("Nao foi possivel criar a pasta: " + ec.message());
    }
    {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        file << data;
        file.close();
        if (!file)
        {
            std::filesystem::remove(temporary, ec);
            throw Error("Falha ao gravar: " + toUtf8(target));
        }
    }
#ifdef _WIN32
    // std::filesystem::rename nao substitui arquivos em todas as bibliotecas do Windows.
    const bool replaced = MoveFileExW(temporary.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
#else
    std::filesystem::rename(temporary, target, ec);
    const bool replaced = !ec;
#endif
    if (!replaced)
    {
        std::filesystem::remove(temporary, ec);
        throw Error("Nao foi possivel substituir: " + toUtf8(target));
    }
}
} // namespace easyrpg::detail
