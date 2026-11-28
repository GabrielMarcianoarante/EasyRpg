#include "EasyRPG/SceneSerializer.hpp"
#include "EasyRPG/Error.hpp"

#include "Core/src/Paths.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>
#include <system_error>

namespace easyrpg
{
namespace
{
// ordered_json mantem as chaves em ordem legivel (bom para diffs no Git).
using Json = nlohmann::ordered_json;

constexpr const char* kFormat = "easyrpg.scene";
constexpr int         kVersion = 1;

Json writeVec(Vec2 v) { return Json::array({v.x, v.y}); }

float readFloat(const Json& value)
{
    if (!value.is_number())
        throw Error("numero esperado, encontrado: " + value.dump());
    const double d = value.get<double>();
    if (!std::isfinite(d) || std::fabs(d) > std::numeric_limits<float>::max())
        throw Error("numero fora do intervalo");
    return static_cast<float>(d);
}

Vec2 readVec(const Json& value)
{
    if (!value.is_array() || value.size() != 2)
        throw Error("esperado um par [x, y]");
    return {readFloat(value[0]), readFloat(value[1])};
}

int readInt(const Json& value, long long min, long long max)
{
    if (!value.is_number_integer())
        throw Error("inteiro esperado, encontrado: " + value.dump());
    const auto n = value.get<long long>();
    if (n < min || n > max)
        throw Error("inteiro fora do intervalo: " + std::to_string(n));
    return static_cast<int>(n);
}

void readEntity(const Json& node, World& world)
{
    const Json& idNode = node.at("id");
    if (!idNode.is_number_unsigned())
        throw Error("'id' deve ser um inteiro positivo");

    // Somente "id" e obrigatorio: facilita editar o JSON a mao.
    Entity& e = world.createEntityWithId(idNode.get<EntityId>(), node.value("name", std::string("Entidade")));
    e.setTexture(node.value("texture", std::string()));
    e.setScript(node.value("script", std::string()));
    if (node.contains("position")) e.setPosition(readVec(node["position"]));
    if (node.contains("scale")) e.setScale(readVec(node["scale"]));
    if (node.contains("rotation")) e.setRotation(readFloat(node["rotation"]));
    if (node.contains("layer")) e.setLayer(readInt(node["layer"], -1000000, 1000000));
    e.setVisible(node.value("visible", true));
    if (node.contains("frames"))
    {
        const Json& f = node["frames"];
        if (f.is_array() && f.size() == 2)
            e.setFrames(readInt(f[0], 1, 4096), readInt(f[1], 1, 4096));
        e.setFrame(node.value("frame", 0));
    }

    if (node.contains("collider"))
    {
        const Json& c = node["collider"];
        if (!c.is_object())
            throw Error("'collider' deve ser um objeto");
        Collider collider;
        collider.enabled = c.value("enabled", false);
        collider.solid = c.value("solid", true);
        if (c.contains("offset")) collider.offset = readVec(c["offset"]);
        if (c.contains("size")) collider.size = readVec(c["size"]);
        e.setCollider(collider);
    }
}

void readTilemap(const Json& node, World& world)
{
    Tilemap t;
    t.name = node.value("name", std::string("mapa"));
    t.tileset = node.value("tileset", std::string());
    if (node.contains("tileSize")) t.tileSize = readInt(node["tileSize"], 1, 1024);
    if (node.contains("position")) t.position = readVec(node["position"]);
    if (node.contains("layer")) t.layer = readInt(node["layer"], -1000000, 1000000);
    t.visible = node.value("visible", true);
    if (node.contains("solid"))
    {
        if (!node["solid"].is_array())
            throw Error("'solid' deve ser uma lista de numeros");
        for (const Json& id : node["solid"])
            t.setSolidTile(readInt(id, 0, 10000000), true);
    }
    if (node.contains("tiles"))
    {
        const Json& rows = node["tiles"];
        if (!rows.is_array() || rows.size() > static_cast<std::size_t>(Tilemap::kMaxSide))
            throw Error("'tiles' deve ser uma lista de linhas");
        const std::size_t width = rows.empty() ? 0 : rows[0].size();
        if (width > static_cast<std::size_t>(Tilemap::kMaxSide))
            throw Error("mapa largo demais");
        t.resize(static_cast<int>(width), static_cast<int>(rows.size()));
        for (std::size_t y = 0; y < rows.size(); ++y)
        {
            if (!rows[y].is_array() || rows[y].size() != width)
                throw Error("todas as linhas de 'tiles' devem ter o mesmo tamanho");
            for (std::size_t x = 0; x < width; ++x)
                t.set(static_cast<int>(x), static_cast<int>(y), readInt(rows[y][x], -1, 10000000));
        }
    }
    world.tilemaps().push_back(std::move(t));
}
} // namespace

std::string SceneSerializer::toJson(const Scene& scene)
{
    const Color bg = scene.background();
    Json        root;
    root["format"] = kFormat;
    root["version"] = kVersion;
    root["name"] = scene.name();
    root["background"] = Json::array({bg.r, bg.g, bg.b, bg.a});
    const CameraSettings& cam = scene.camera();
    root["camera"] = {{"zoom", cam.zoom}, {"follow", cam.follow}, {"smooth", cam.smooth}, {"clampToMap", cam.clampToMap}};

    root["tilemaps"] = Json::array();
    for (const Tilemap& t : scene.world().tilemaps())
    {
        Json node;
        node["name"] = t.name;
        node["tileset"] = t.tileset;
        node["tileSize"] = t.tileSize;
        node["position"] = writeVec(t.position);
        node["layer"] = t.layer;
        node["visible"] = t.visible;
        node["solid"] = t.solid;
        Json rows = Json::array();
        for (int y = 0; y < t.height; ++y)
        {
            Json row = Json::array();
            for (int x = 0; x < t.width; ++x)
                row.push_back(t.get(x, y));
            rows.push_back(std::move(row));
        }
        node["tiles"] = std::move(rows);
        root["tilemaps"].push_back(std::move(node));
    }

    root["entities"] = Json::array();

    for (const Entity* e : scene.world().entities())
    {
        const Collider& c = e->collider();
        Json            node;
        node["id"] = e->id();
        node["name"] = e->name();
        node["texture"] = e->texture();
        if (!e->script().empty())
            node["script"] = e->script();
        node["position"] = writeVec(e->position());
        node["scale"] = writeVec(e->scale());
        node["rotation"] = e->rotation();
        node["layer"] = e->layer();
        node["visible"] = e->visible();
        if (e->frameColumns() * e->frameRows() > 1)
        {
            node["frames"] = {e->frameColumns(), e->frameRows()};
            node["frame"] = e->frame();
        }
        node["collider"] = {{"enabled", c.enabled},
                            {"solid", c.solid},
                            {"offset", writeVec(c.offset)},
                            {"size", writeVec(c.size)}};
        root["entities"].push_back(std::move(node));
    }

    try
    {
        return root.dump(2) + "\n";
    }
    catch (const nlohmann::json::exception& error)
    {
        throw Error(std::string("Nao foi possivel gerar o JSON (texto nao e UTF-8?): ") + error.what());
    }
}

std::unique_ptr<Scene> SceneSerializer::fromJson(const std::string& text)
{
    try
    {
        const Json root = Json::parse(text);
        if (!root.is_object() || root.value("format", std::string()) != kFormat)
            throw Error("o arquivo nao e uma cena do EasyRPG");
        // Cenas antigas continuam abrindo (campos novos sao opcionais). Se um dia o formato mudar,
        // converter aqui (migrar 'root' de 'version' ate kVersion). So recusamos cenas MAIS NOVAS.
        if (readInt(root.at("version"), 0, 1000000) > kVersion)
            throw Error("cena criada por uma versao mais nova da engine; atualize o EasyRPG");

        const auto name = root.at("name").get<std::string>();
        if (name.empty())
            throw Error("o nome da cena esta vazio");
        auto scene = std::make_unique<Scene>(name);

        if (root.contains("background"))
        {
            const Json& bg = root["background"];
            if (!bg.is_array() || bg.size() != 4)
                throw Error("'background' deve ser [r, g, b, a]");
            const auto channel = [&bg](std::size_t i) { return static_cast<std::uint8_t>(readInt(bg[i], 0, 255)); };
            scene->setBackground({channel(0), channel(1), channel(2), channel(3)});
        }

        if (root.contains("camera"))
        {
            const Json& c = root["camera"];
            if (!c.is_object())
                throw Error("'camera' deve ser um objeto");
            CameraSettings& cam = scene->camera();
            if (c.contains("zoom")) cam.zoom = std::clamp(readFloat(c["zoom"]), 0.05f, 64.f);
            cam.follow = c.value("follow", std::string());
            if (c.contains("smooth")) cam.smooth = std::clamp(readFloat(c["smooth"]), 0.f, 50.f);
            cam.clampToMap = c.value("clampToMap", false);
        }

        if (root.contains("tilemaps"))
        {
            if (!root["tilemaps"].is_array())
                throw Error("'tilemaps' deve ser uma lista");
            for (const Json& node : root["tilemaps"])
                readTilemap(node, scene->world());
        }

        const Json& entities = root.at("entities");
        if (!entities.is_array())
            throw Error("'entities' deve ser uma lista");
        for (const Json& node : entities)
            readEntity(node, scene->world());
        return scene;
    }
    catch (const nlohmann::json::exception& error)
    {
        throw Error(std::string("Cena invalida: ") + error.what());
    }
    catch (const Error& error)
    {
        throw Error(std::string("Cena invalida: ") + error.what());
    }
}

void SceneSerializer::save(const Scene& scene, const std::string& path)
{
    detail::writeFileAtomic(detail::fromUtf8(path), toJson(scene));
}

std::unique_ptr<Scene> SceneSerializer::load(const std::string& path)
{
    const std::string text = detail::readFile(detail::fromUtf8(path));
    try
    {
        return fromJson(text);
    }
    catch (const Error& error)
    {
        throw Error(path + ": " + error.what());
    }
}

namespace
{
std::filesystem::path tilesetInfoPath(const std::string& imagePath)
{
    auto p = detail::fromUtf8(imagePath);
    p.replace_extension(".tileset.json");
    return p;
}
} // namespace

bool SceneSerializer::loadTilesetInfo(const std::string& imagePath, TilesetInfo& info)
{
    std::error_code ec;
    const auto      path = tilesetInfoPath(imagePath);
    if (!std::filesystem::is_regular_file(path, ec))
        return false;
    try
    {
        const Json root = Json::parse(detail::readFile(path));
        TilesetInfo result;
        if (root.contains("tileSize")) result.tileSize = readInt(root["tileSize"], 1, 1024);
        if (root.contains("solid"))
            for (const Json& id : root["solid"])
                result.solid.push_back(readInt(id, 0, 10000000));
        std::sort(result.solid.begin(), result.solid.end());
        info = std::move(result);
        return true;
    }
    catch (const std::exception&)
    {
        return false;
    }
}

void SceneSerializer::saveTilesetInfo(const std::string& imagePath, const TilesetInfo& info)
{
    Json root;
    root["tileSize"] = info.tileSize;
    root["solid"] = info.solid;
    detail::writeFileAtomic(tilesetInfoPath(imagePath), root.dump(2) + "\n");
}
} // namespace easyrpg
