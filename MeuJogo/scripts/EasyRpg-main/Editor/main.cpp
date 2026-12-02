// EasyRPGEditor [pasta_do_projeto] [cena.json]
#include "EditorApp.hpp"

#include <exception>
#include <filesystem>
#include <iostream>

#ifdef _WIN32
// wmain recebe os argumentos em Unicode (pastas com acento).
#define EASYRPG_MAIN int wmain(int argc, wchar_t** argv)
#else
#define EASYRPG_MAIN int main(int argc, char** argv)
#endif

EASYRPG_MAIN
{
    try
    {
        std::filesystem::path project;
        if (argc > 1)
            project = argv[1];
        else
        {
            // Sem argumento: usa a pasta atual se ela for um projeto; senao procura o MeuJogo
            // na pasta atual ou ao lado do editor.
            namespace fs = std::filesystem;
            project = fs::current_path();
            const fs::path exeDir = fs::path(argv[0]).parent_path();
            for (const fs::path& c : {fs::current_path(), fs::current_path() / "MeuJogo", exeDir, exeDir / "MeuJogo"})
                if (fs::is_directory(c / "scenes"))
                {
                    project = c;
                    break;
                }
        }
        const std::filesystem::path scene = argc > 2 ? std::filesystem::path(argv[2]) : std::filesystem::path{};
        editor::EditorApp app;
        return app.run(project, scene);
    }
    catch (const std::exception& error)
    {
        std::cerr << "Erro no editor: " << error.what() << '\n';
        return 1;
    }
}
