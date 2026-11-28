#include "PlayProcess.hpp"

#include "EasyRPG/Error.hpp"

#include <cstdlib>
#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#else
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace editor
{
void PlayProcess::start(const std::filesystem::path& program, const std::vector<std::filesystem::path>& arguments,
                        const std::filesystem::path& logFile)
{
    stop();
    std::error_code ec;
    if (!std::filesystem::is_regular_file(program, ec))
        throw easyrpg::Error("Programa nao encontrado: " + program.u8string() + " (compile o projeto inteiro)");

#ifdef _WIN32
    SECURITY_ATTRIBUTES inherit{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    const HANDLE log = CreateFileW(logFile.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherit, CREATE_ALWAYS,
                                   FILE_ATTRIBUTE_NORMAL, nullptr);
    if (log == INVALID_HANDLE_VALUE)
        throw easyrpg::Error("Nao foi possivel criar o log do jogo");

    const auto quote = [](const std::filesystem::path& p) {
        std::wstring text = p.wstring();
        // Barra no fim escaparia a aspa final.
        if (!text.empty() && text.back() == L'\\')
            text += L'\\';
        return L"\"" + text + L"\"";
    };
    std::wstring command = quote(program);
    for (const auto& a : arguments)
        command += L" " + quote(a);

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdOutput = log;
    startup.hStdError = log;
    PROCESS_INFORMATION info{};
    const BOOL ok = CreateProcessW(program.c_str(), command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr,
                                   nullptr, &startup, &info);
    CloseHandle(log);
    if (!ok)
        throw easyrpg::Error("Nao foi possivel iniciar o jogo (erro " + std::to_string(GetLastError()) + ")");
    CloseHandle(info.hThread);
    m_handle = info.hProcess;
#else
    const int log = ::open(logFile.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (log < 0)
        throw easyrpg::Error("Nao foi possivel criar o log do jogo");

    std::vector<std::string> storage{program.string()};
    for (const auto& a : arguments)
        storage.push_back(a.string());
    std::vector<char*> argv;
    for (auto& s : storage)
        argv.push_back(s.data());
    argv.push_back(nullptr);

    const pid_t pid = ::fork();
    if (pid == 0)
    {
        ::dup2(log, STDOUT_FILENO);
        ::dup2(log, STDERR_FILENO);
        ::execv(argv[0], argv.data());
        ::_exit(127);
    }
    ::close(log);
    if (pid < 0)
        throw easyrpg::Error("Nao foi possivel iniciar o jogo");
    m_pid = pid;
#endif
}

bool PlayProcess::isRunning()
{
#ifdef _WIN32
    if (!m_handle)
        return false;
    if (WaitForSingleObject(m_handle, 0) == WAIT_TIMEOUT)
        return true;
    DWORD code = 1;
    GetExitCodeProcess(m_handle, &code);
    m_exitCode = static_cast<int>(code);
    CloseHandle(m_handle);
    m_handle = nullptr;
    return false;
#else
    if (m_pid == 0)
        return false;
    int status = 0;
    if (::waitpid(static_cast<pid_t>(m_pid), &status, WNOHANG) == 0)
        return true;
    m_exitCode = WIFEXITED(status) ? WEXITSTATUS(status) : 1;
    m_pid = 0;
    return false;
#endif
}

void PlayProcess::stop()
{
    if (!isRunning())
        return;
#ifdef _WIN32
    TerminateProcess(m_handle, 0);
    WaitForSingleObject(m_handle, 2000);
    CloseHandle(m_handle);
    m_handle = nullptr;
#else
    ::kill(static_cast<pid_t>(m_pid), SIGKILL);
    int status = 0;
    ::waitpid(static_cast<pid_t>(m_pid), &status, 0);
    m_pid = 0;
#endif
}

bool launchVsCode(const std::filesystem::path& folder, const std::filesystem::path& file)
{
#ifdef _WIN32
    std::wstring arguments = L"\"" + folder.wstring() + L"\"";
    if (!file.empty())
        arguments += L" \"" + file.wstring() + L"\"";
    // "code.cmd" e instalado no PATH pelo instalador do VS Code.
    const auto result = ShellExecuteW(nullptr, L"open", L"code.cmd", arguments.c_str(), nullptr, SW_HIDE);
    return reinterpret_cast<INT_PTR>(result) > 32;
#else
    if (std::system("command -v code >/dev/null 2>&1") != 0)
        return false;
    const pid_t pid = ::fork();
    if (pid == 0)
    {
        if (file.empty())
            ::execlp("code", "code", folder.c_str(), static_cast<char*>(nullptr));
        else
            ::execlp("code", "code", folder.c_str(), file.c_str(), static_cast<char*>(nullptr));
        ::_exit(127);
    }
    return pid > 0;
#endif
}
} // namespace editor
