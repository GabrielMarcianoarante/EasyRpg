#pragma once

#include "EasyRPG/Scene.hpp"

#include <memory>
#include <string>
#include <vector>

namespace easyrpg
{
/// Conversao de cenas de/para JSON. Falhas lancam Error.
class SceneSerializer
{
public:
    static std::string            toJson(const Scene& scene);
    static std::unique_ptr<Scene> fromJson(const std::string& text);

    /// Grava em arquivo temporario e depois substitui o destino,
    /// para uma falha nao corromper a cena existente. Cria as pastas necessarias.
    static void save(const Scene& scene, const std::string& path);
    static std::unique_ptr<Scene> load(const std::string& path);

    /// Informacoes opcionais de um tileset, guardadas ao lado da imagem:
    /// vila.png -> vila.tileset.json. Assim cada mapa novo ja nasce com os tiles solidos.
    struct TilesetInfo
    {
        int              tileSize = 0; ///< 0 = nao informado
        std::vector<int> solid;
    };
    /// Retorna false se o arquivo nao existir ou for invalido.
    static bool loadTilesetInfo(const std::string& imagePath, TilesetInfo& info);
    static void saveTilesetInfo(const std::string& imagePath, const TilesetInfo& info);
};
} // namespace easyrpg
