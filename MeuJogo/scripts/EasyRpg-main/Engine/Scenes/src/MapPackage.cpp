#include "EasyRPG/MapPackage.hpp"
#include "EasyRPG/Error.hpp"
#include "EasyRPG/SceneSerializer.hpp"

#include "Core/src/Paths.hpp"

#include <nlohmann/json.hpp>

#include <cctype>
#include <cstring>
#include <map>
#include <set>
#include <system_error>

namespace fs = std::filesystem;

namespace easyrpg
{
namespace
{
using Json = nlohmann::ordered_json;

constexpr const char* kPackageFormat = "easyrpg.mappackage";
constexpr const char* kProjectFormat = "easyrpg.projectpackage";
constexpr int         kPackageVersion = 1;

const char* kB64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string b64encode(const std::string& in)
{
    std::string out;
    out.reserve((in.size() + 2) / 3 * 4);
    for (std::size_t i = 0; i < in.size(); i += 3)
    {
        const unsigned n = (static_cast<unsigned char>(in[i]) << 16) |
                           (i + 1 < in.size() ? static_cast<unsigned char>(in[i + 1]) << 8 : 0) |
                           (i + 2 < in.size() ? static_cast<unsigned char>(in[i + 2]) : 0);
        out += kB64[(n >> 18) & 63];
        out += kB64[(n >> 12) & 63];
        out += i + 1 < in.size() ? kB64[(n >> 6) & 63] : '=';
        out += i + 2 < in.size() ? kB64[n & 63] : '=';
    }
    return out;
}

std::string b64decode(const std::string& in)
{
    std::string out;
    unsigned    acc = 0;
    int         bits = 0;
    for (const char c : in)
    {
        if (c == '=' || std::isspace(static_cast<unsigned char>(c)))
            continue;
        const char* p = std::strchr(kB64, c);
        if (!p || c == '\0')
            throw Error("pacote corrompido (base64 invalido)");
        acc = (acc << 6) | static_cast<unsigned>(p - kB64);
        bits += 6;
        if (bits >= 8)
        {
            bits -= 8;
            out += static_cast<char>((acc >> bits) & 0xFF);
        }
    }
    return out;
}

// Nome relativo seguro (sem "..", sem caminho absoluto, sem '\').
bool safeRelative(const std::string& name)
{
    if (name.empty() || name.find('\\') != std::string::npos || name.find("..") != std::string::npos ||
        name.front() == '/' || name.find(':') != std::string::npos)
        return false;
    return true;
}

bool validIdentifier(const std::string& name);
// Aceita "Nome" (publico) ou "cena/Nome" (privado).
bool validScriptName(const std::string& name)
{
    const std::size_t slash = name.find('/');
    if (slash == std::string::npos)
        return validIdentifier(name);
    return validIdentifier(name.substr(0, slash)) && validIdentifier(name.substr(slash + 1));
}

bool validIdentifier(const std::string& name)
{
    if (name.empty() || std::isdigit(static_cast<unsigned char>(name[0])))
        return false;
    for (const char c : name)
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_')
            return false;
    return true;
}

bool readIfExists(const fs::path& path, std::string& data)
{
    std::error_code ec;
    if (!fs::is_regular_file(path, ec))
        return false;
    data = detail::readFile(path);
    return true;
}

std::string stemOf(const std::string& name) { return fs::u8path(name).stem().u8string(); }
} // namespace

std::string MapPackage::pack(const Scene& scene, const fs::path& projectDir, bool withFiles)
{
    Json scenes = Json::parse(SceneSerializer::toJson(scene));
    Json package;
    package["format"] = kPackageFormat;
    package["packageVersion"] = kPackageVersion;
    package["engineVersion"] = kEngineVersion;
    package["scene"] = scenes;
    package["assets"] = Json::object();
    package["scripts"] = Json::object();

    std::set<std::string> textures, scripts;
    if (!withFiles)
        return package.dump(2) + "\n";
    for (const Json& m : scenes.value("tilemaps", Json::array()))
        if (m.value("tileset", std::string()).size())
            textures.insert(m["tileset"].get<std::string>());
    for (const Json& e : scenes.value("entities", Json::array()))
    {
        if (e.value("texture", std::string()).size())
            textures.insert(e["texture"].get<std::string>());
        if (e.value("script", std::string()).size())
            scripts.insert(e["script"].get<std::string>());
    }

    for (const std::string& texture : textures)
    {
        if (!safeRelative(texture))
            continue;
        std::string data;
        if (readIfExists(projectDir / "assets" / fs::u8path(texture), data))
            package["assets"][texture] = b64encode(data);
        const std::string sidecar = (fs::u8path(texture).parent_path() / (stemOf(texture) + ".tileset.json")).generic_u8string();
        if (readIfExists(projectDir / "assets" / fs::u8path(sidecar), data))
            package["assets"][sidecar] = b64encode(data);
    }
    for (const std::string& script : scripts)
    {
        std::string data;
        if (validScriptName(script) && readIfExists(projectDir / "scripts" / fs::u8path(script + ".cpp"), data))
            package["scripts"][script] = data;
    }
    return package.dump(2) + "\n";
}

std::string MapPackage::packProject(const fs::path& projectDir)
{
    Json package;
    package["format"] = kProjectFormat;
    package["packageVersion"] = kPackageVersion;
    package["engineVersion"] = kEngineVersion;
    package["scenes"] = Json::array();
    package["assets"] = Json::object();
    package["scripts"] = Json::object();
    std::error_code ec;
    for (fs::recursive_directory_iterator it(projectDir / "assets", ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(ec))
            package["assets"][fs::relative(it->path(), projectDir / "assets").generic_u8string()] = b64encode(detail::readFile(it->path()));
    ec.clear();
    for (fs::recursive_directory_iterator it(projectDir / "scripts", ec), end; !ec && it != end; it.increment(ec))
    {
        const std::string ext = it->path().extension().u8string();
        if (it->is_regular_file(ec) && (ext == ".cpp" || ext == ".hpp" || ext == ".h"))
        {
            // Privado vira "cena/Nome"; publico fica "Nome".
            std::string key = fs::relative(it->path(), projectDir / "scripts").replace_extension().generic_u8string();
            if (validScriptName(key))
                package["scripts"][key] = detail::readFile(it->path());
        }
    }
    ec.clear();
    for (fs::directory_iterator it(projectDir / "scenes", ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(ec) && it->path().extension() == ".json")
            package["scenes"].push_back(Json::parse(detail::readFile(it->path())));
    return package.dump(2) + "\n";
}

MapPackage::ImportResult MapPackage::unpack(const std::string& text, const fs::path& projectDir)
{
    Json package;
    try
    {
        package = Json::parse(text);
    }
    catch (const nlohmann::json::exception& error)
    {
        throw Error(std::string("arquivo .easymap invalido: ") + error.what());
    }
    const bool isProject = package.is_object() && package.value("format", std::string()) == kProjectFormat;
    if (!package.is_object() || (!isProject && package.value("format", std::string()) != kPackageFormat))
        throw Error("o arquivo nao e um pacote do EasyRPG (.easymap / .easyproject)");
    if (package.value("packageVersion", 0) > kPackageVersion)
        throw Error("pacote criado por uma versao mais nova da engine (" + package.value("engineVersion", std::string("?")) +
                    "); atualize o EasyRPG");

    ImportResult result;
    std::vector<Json> scenes;
    if (isProject)
        for (const Json& s : package.at("scenes"))
            scenes.push_back(s);
    else
        scenes.push_back(package.at("scene"));
    const std::string baseName = scenes.empty() ? std::string("projeto") : scenes.front().value("name", std::string("mapa"));

    // 1) assets: nunca sobrescreve um arquivo diferente; se ja existe outro, guarda com nome novo.
    std::map<std::string, std::string> renamed; // nome antigo -> novo
    std::map<std::string, std::string> renamedStem;
    const Json assets = package.value("assets", Json::object());
    for (int pass = 0; pass < 2; ++pass) // 0 = imagens, 1 = .tileset.json
        for (const auto& [name, value] : assets.items())
        {
            const bool sidecar = name.size() > 13 && name.compare(name.size() - 13, 13, ".tileset.json") == 0;
            if ((pass == 1) != sidecar)
                continue;
            if (!safeRelative(name) || !value.is_string())
            {
                result.notes.push_back("ignorado (nome invalido): " + name);
                continue;
            }
            const std::string data = b64decode(value.get<std::string>());
            std::string       finalName = name;
            if (sidecar)
            {
                const std::string dir = fs::u8path(name).parent_path().generic_u8string();
                const std::string stem = stemOf(stemOf(name)); // "vila.tileset" -> "vila"
                const auto        it = renamedStem.find(dir + "/" + stem);
                if (it != renamedStem.end())
                    finalName = (dir.empty() ? "" : dir + "/") + it->second + ".tileset.json";
            }
            fs::path    target = projectDir / "assets" / fs::u8path(finalName);
            std::string existing;
            if (readIfExists(target, existing))
            {
                if (existing == data)
                    continue; // ja temos exatamente esse arquivo
                if (sidecar)
                {
                    result.notes.push_back("mantido o " + finalName + " que voce ja tinha");
                    continue;
                }
                const fs::path p = fs::u8path(name);
                for (int n = 1;; ++n)
                {
                    const std::string candidate = (p.parent_path() / (p.stem().u8string() + "_" + baseName +
                                                   (n > 1 ? std::to_string(n) : "") + p.extension().u8string()))
                                                      .generic_u8string();
                    target = projectDir / "assets" / fs::u8path(candidate);
                    if (!fs::exists(target))
                    {
                        finalName = candidate;
                        break;
                    }
                }
                renamed[name] = finalName;
                renamedStem[(fs::u8path(name).parent_path().generic_u8string()) + "/" + stemOf(name)] = stemOf(finalName);
                result.notes.push_back(name + " ja existia diferente: importado como " + finalName);
            }
            std::error_code ec;
            fs::create_directories(target.parent_path(), ec);
            detail::writeFileAtomic(target, data);
        }

    // reaponta as cenas para os nomes novos
    for (Json& scene : scenes)
    {
        if (scene.contains("tilemaps") && scene["tilemaps"].is_array())
            for (Json& m : scene["tilemaps"])
            if (m.contains("tileset") && renamed.count(m["tileset"].get<std::string>()))
                m["tileset"] = renamed[m["tileset"].get<std::string>()];
        if (scene.contains("entities") && scene["entities"].is_array())
            for (Json& e : scene["entities"])
            if (e.contains("texture") && renamed.count(e["texture"].get<std::string>()))
                e["texture"] = renamed[e["texture"].get<std::string>()];
    }

    // 2) scripts: se ja existe um com o mesmo nome, fica o seu.
    const Json scriptsNode = package.value("scripts", Json::object());
    for (const auto& [name, value] : scriptsNode.items())
    {
        if (!validScriptName(name) || !value.is_string())
            continue;
        const fs::path path = projectDir / "scripts" / fs::u8path(name + ".cpp");
        std::error_code ec;
        if (fs::exists(path, ec))
        {
            result.notes.push_back("script " + name + " ja existe: mantido o seu");
            continue;
        }
        fs::create_directories(path.parent_path(), ec);
        detail::writeFileAtomic(path, value.get<std::string>());
        result.notes.push_back("script " + name + " adicionado (recompile o jogo)");
    }

    // 3) cenas: nome livre em scenes/ (nunca sobrescreve)
    std::error_code ec;
    fs::create_directories(projectDir / "scenes", ec);
    for (Json& scene : scenes)
    {
        const std::string original = scene.value("name", std::string("mapa"));
        std::string       sceneName = original;
        for (int n = 1; fs::exists(projectDir / "scenes" / fs::u8path(sceneName + ".json")); ++n)
            sceneName = original + "_importado" + (n > 1 ? std::to_string(n) : "");
        scene["name"] = sceneName;
        const std::string sceneText = scene.dump(2) + "\n";
        (void)SceneSerializer::fromJson(sceneText); // valida (aceita versoes antigas de cena)
        detail::writeFileAtomic(projectDir / "scenes" / fs::u8path(sceneName + ".json"), sceneText);
        if (result.sceneName.empty())
            result.sceneName = sceneName;
        ++result.sceneCount;
    }
    return result;
}
} // namespace easyrpg
