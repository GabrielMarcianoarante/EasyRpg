#pragma once

#include "EasyRPG/Scene.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace easyrpg
{
/// Pacote de mapa (.easymap): UM arquivo com a cena + PNGs (e .tileset.json) + scripts usados.
/// Serve para levar um mapa entre projetos e entre versoes da engine.
/// Formato: JSON; versoes novas da engine sempre leem pacotes antigos.
class MapPackage
{
public:
    static constexpr const char* kEngineVersion = "0.4.0";

    struct ImportResult
    {
        std::string              sceneName; ///< (projeto: a primeira cena)
    int                      sceneCount = 0;
        std::vector<std::string> notes; ///< avisos (arquivo renomeado, script ja existia...)
    };

    /// Pacote de UMA cena. withFiles=true leva junto os PNGs e scripts que ela usa;
    /// withFiles=false leva so a cena (para quem ja tem os mesmos assets/scripts, ex.: equipe).
    static std::string pack(const Scene& scene, const std::filesystem::path& projectDir, bool withFiles = true);
    /// Pacote do PROJETO INTEIRO: todas as cenas salvas em scenes/, tudo de assets/ e todos os scripts/.
    static std::string packProject(const std::filesystem::path& projectDir);
    /// Instala o pacote em projectDir (assets/, scripts/, scenes/). Nunca sobrescreve arquivos diferentes.
    static ImportResult unpack(const std::string& text, const std::filesystem::path& projectDir);
};
} // namespace easyrpg
