#include "EditorDocument.hpp"

#include "EasyRPG/SceneSerializer.hpp"

#include "Core/src/Paths.hpp"
#include "Graphics/src/WorldRenderer.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <system_error>

namespace fs = std::filesystem;
using easyrpg::Entity;
using easyrpg::EntityId;
using easyrpg::Error;
using easyrpg::Vec2;
using easyrpg::detail::toUtf8;

namespace editor
{
namespace
{
std::string scriptTemplateText(ScriptTemplate model, const std::string& name)
{
    std::string fields;
    std::string body;
    switch (model)
    {
        case ScriptTemplate::Movement:
            fields = "    float velocidade = 80.f;\n\n";
            body = R"cpp(    void onStart() override
    {
        cameraZoom(3.f);
    }

    void onUpdate(float dt) override
    {
        Vec2 direcao;
        if (keyDown(Key::W)) direcao.y -= 1.f;
        if (keyDown(Key::S)) direcao.y += 1.f;
        if (keyDown(Key::A)) direcao.x -= 1.f;
        if (keyDown(Key::D)) direcao.x += 1.f;
        const Vec2 passo = easyrpg::normalized(direcao) * (velocidade * dt);
        move(passo.x, passo.y);
        cameraFollow(self);
    }
)cpp";
            break;
        case ScriptTemplate::Door:
            body = R"cpp(    // Colisor habilitado e NAO solido.
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() == "player")
            changeScene("house", "entrada_casa"); // cena, ponto de chegada
    }
)cpp";
            break;
        case ScriptTemplate::Item:
            body = R"cpp(    // Colisor habilitado e NAO solido.
    void onTouch(Sprite outro) override
    {
        if (outro.entity().name() != "player")
            return;
        inventory().add("Moeda"); // nome do item
        message("Voce pegou uma moeda!");
        self.destroy();
    }
)cpp";
            break;
        case ScriptTemplate::Patrol:
            fields = "    float velocidade = 30.f;\n    float distancia = 48.f;\n    float inicio = 0.f;\n"
                     "    float direcao = 1.f;\n\n";
            body = R"cpp(    void onStart() override
    {
        inicio = self.position().x;
    }

    void onUpdate(float dt) override
    {
        const bool  bateu = move(direcao * velocidade * dt, 0.f);
        const float x = self.position().x;
        if (bateu) direcao = -direcao;
        else if (x > inicio + distancia) direcao = -1.f;
        else if (x < inicio) direcao = 1.f;
    }
)cpp";
            break;
        case ScriptTemplate::Empty:
            body = R"cpp(    void onStart() override
    {
    }

    void onUpdate(float dt) override
    {
        (void)dt;
    }

    void onTouch(Sprite outro) override
    {
        (void)outro;
    }
)cpp";
            break;
    }
    return "#include <EasyRPG.hpp>\n\nclass " + name + " : public easyrpg::Script\n{\n" + fields + body +
           "};\n\nEASYRPG_SCRIPT(" + name + ")\n";
}
// Script privado: a classe vai para um namespace anonimo, assim "PortaComChave" pode existir
// em varias cenas (e tambem como publico) sem o compilador misturar as versoes.
std::string isolateClass(const std::string& text)
{
    const std::size_t reg = text.rfind("EASYRPG_SCRIPT(");
    if (reg == std::string::npos || text.find("[privado]") != std::string::npos)
        return text;
    std::size_t after = 0, i = 0;
    while ((i = text.find("#include", i)) != std::string::npos && i < reg)
    {
        const std::size_t end = text.find('\n', i);
        after = end == std::string::npos ? text.size() : end + 1;
        i = after;
    }
    return text.substr(0, after) + "\n// [privado] classe isolada: pode ter o mesmo nome em outra cena.\nnamespace\n{\n" +
           text.substr(after, reg - after) + "} // namespace\n\n" + text.substr(reg);
}
} // namespace

bool isValidClassName(const std::string& name)
{
    if (name.empty() || name.size() > 60 || !std::isalpha(static_cast<unsigned char>(name[0])))
        return false;
    // Nomes que colidem com a engine ou com palavras do C++.
    for (const char* reserved : {"Game", "Sprite", "Vec2", "Key", "MouseButton", "Script", "class", "int", "float",
                                 "new", "delete", "default", "switch", "return", "auto", "bool", "char", "double",
                                 "if", "else", "for", "while", "main"})
        if (name == reserved)
            return false;
    return std::all_of(name.begin(), name.end(),
                       [](unsigned char c) { return c < 128 && (std::isalnum(c) || c == '_'); });
}

bool isValidFileName(const std::string& name)
{
    if (name.empty() || name.size() > 100 || name.front() == ' ' || name.back() == ' ' || name.back() == '.' ||
        name.front() == '.')
        return false;
    return std::none_of(name.begin(), name.end(), [](unsigned char c) {
        return c < 32 || std::string("<>:\"/\\|?*").find(static_cast<char>(c)) != std::string::npos;
    });
}

bool hasExtension(const fs::path& path, const std::string& lowercaseExtension)
{
    std::string ext = path.extension().u8string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext == lowercaseExtension;
}

EditorDocument::EditorDocument(easyrpg::ResourceManager& resources)
    : m_resources(resources), m_scene(std::make_unique<easyrpg::Scene>("nova_cena"))
{
}

void EditorDocument::openProject(const fs::path& directory)
{
    std::error_code ec;
    const fs::path  absolute = fs::absolute(directory, ec);
    if (ec || !fs::is_directory(absolute, ec))
        throw Error("Pasta nao encontrada: " + toUtf8(directory));
    m_projectDir = absolute.lexically_normal();
    m_resources.setRoot(toUtf8(assetsDir()));
    newScene();
}

void EditorDocument::newScene()
{
    m_scene = std::make_unique<easyrpg::Scene>("nova_cena");
    m_scenePath.clear();
    m_dirty = false;
}

void EditorDocument::openScene(const fs::path& path)
{
    auto loaded = easyrpg::SceneSerializer::load(toUtf8(path));
    m_scene = std::move(loaded);
    m_scenePath = path;
    m_dirty = false;
}

void EditorDocument::save()
{
    if (m_scenePath.empty())
        throw Error("A cena ainda nao tem arquivo; use 'Salvar como'");
    easyrpg::SceneSerializer::save(*m_scene, toUtf8(m_scenePath));
    m_dirty = false;
}

fs::path EditorDocument::pathForSceneName(const std::string& name) const
{
    return scenesDir() / fs::u8path(name + ".json");
}

void EditorDocument::saveAs(const std::string& name)
{
    if (!isValidFileName(name))
        throw Error("Nome de cena invalido: use um nome simples, sem / \\ : * ? \" < > |");
    const std::string previousName = m_scene->name();
    const fs::path    previousPath = m_scenePath;
    m_scene->setName(name);
    m_scenePath = pathForSceneName(name);
    try
    {
        save();
    }
    catch (const Error&)
    {
        m_scene->setName(previousName);
        m_scenePath = previousPath;
        throw;
    }
}

std::vector<std::string> EditorDocument::listAssets() const
{
    std::vector<std::string> result;
    std::error_code          ec;
    for (fs::recursive_directory_iterator it(assetsDir(), fs::directory_options::skip_permission_denied, ec), end;
         !ec && it != end; it.increment(ec))
    {
        std::error_code entryError;
        if (it->is_regular_file(entryError) && hasExtension(it->path(), ".png"))
            result.push_back(toUtf8(it->path().lexically_relative(assetsDir())));
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<std::string> EditorDocument::listScenes() const
{
    std::vector<std::string> result;
    std::error_code          ec;
    for (fs::directory_iterator it(scenesDir(), ec), end; !ec && it != end; it.increment(ec))
    {
        std::error_code entryError;
        if (it->is_regular_file(entryError) && hasExtension(it->path(), ".json"))
            result.push_back(it->path().filename().u8string());
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::string EditorDocument::importPng(const fs::path& source)
{
    if (!hasExtension(source, ".png"))
        throw Error("Somente arquivos .png podem ser importados");

    const std::string data = easyrpg::detail::readFile(source);
    const std::string signature = "\x89PNG\r\n\x1a\n";
    if (data.compare(0, signature.size(), signature) != 0)
        throw Error("O arquivo nao e um PNG valido: " + toUtf8(source));
    {
        // Decodifica para rejeitar arquivos truncados antes de copiar.
        easyrpg::ResourceManager probe;
        probe.loadTexture(toUtf8(fs::absolute(source)));
    }

    std::error_code ec;
    fs::create_directories(assetsDir(), ec);
    if (ec)
        throw Error("Nao foi possivel criar a pasta assets: " + ec.message());

    const std::string stem = source.stem().u8string();
    for (int n = 0; n < 1000; ++n)
    {
        const std::string name = stem + (n == 0 ? "" : "_" + std::to_string(n)) + ".png";
        const fs::path    target = assetsDir() / fs::u8path(name);
        if (fs::exists(target, ec))
        {
            if (fs::is_regular_file(target, ec) && easyrpg::detail::readFile(target) == data)
                return name; // mesmo conteudo: reutiliza
            continue;
        }
        fs::copy_file(source, target, ec);
        if (ec)
            throw Error("Falha ao copiar a imagem: " + ec.message());
        if (!m_resources.isLoaded(name))
            m_resources.unload(name); // esquece uma falha de carregamento anterior
        return name;
    }
    throw Error("Existem arquivos demais com o nome " + stem);
}

std::vector<std::string> EditorDocument::listScripts() const
{
    std::vector<std::string> result;
    std::error_code          ec;
    // Publico: "Nome". Privado (pasta da cena): "cena/Nome".
    for (fs::recursive_directory_iterator it(m_projectDir / "scripts", ec), end; !ec && it != end; it.increment(ec))
    {
        std::error_code entryError;
        if (it->is_regular_file(entryError) && hasExtension(it->path(), ".cpp"))
            result.push_back(fs::relative(it->path(), m_projectDir / "scripts").replace_extension().generic_u8string());
    }
    std::sort(result.begin(), result.end());
    return result;
}

fs::path EditorDocument::scriptPath(const std::string& name) const
{
    return m_projectDir / "scripts" / fs::u8path(name + ".cpp");
}

std::string EditorDocument::createScript(const std::string& baseName, ScriptTemplate model, const std::string& privateScene)
{
    const std::string name = privateScene.empty() ? baseName : privateScene + "/" + baseName;
    if (!isValidClassName(baseName))
        throw Error("Nome invalido: comece com letra e use apenas letras sem acento, numeros e _ (ex.: Inimigo)");
    std::error_code ec;
    if (fs::exists(scriptPath(name), ec))
        throw Error("Ja existe um script com esse nome");
    writeScript(name, privateScene.empty() ? scriptTemplateText(model, baseName) : isolateClass(scriptTemplateText(model, baseName)));
    return name;
}

std::string EditorDocument::readScript(const std::string& name) const
{
    return easyrpg::detail::readFile(scriptPath(name));
}

std::string EditorDocument::makeScriptPrivate(const std::string& publicName, const std::string& scene)
{
    // Copia scripts/Nome.cpp para scripts/<cena>/Nome.cpp; a classe continua com o mesmo nome.
    if (publicName.find('/') != std::string::npos)
        return publicName; // ja e privado
    const std::string name = scene + "/" + publicName;
    std::error_code ec;
    if (!fs::exists(scriptPath(name), ec))
        writeScript(name, isolateClass(readScript(publicName)));
    return name;
}

void EditorDocument::writeScript(const std::string& name, const std::string& text) const
{
    easyrpg::detail::writeFileAtomic(scriptPath(name), text);
}

EntityId EditorDocument::addSprite(const std::string& asset, Vec2 position)
{
    const auto info = m_resources.loadTexture(asset);
    Entity&    e = m_scene->world().createEntity(fs::u8path(asset).stem().u8string());
    e.setTexture(asset);
    e.setPosition(position);
    easyrpg::Collider collider = e.collider();
    collider.size = {static_cast<float>(info.width), static_cast<float>(info.height)};
    e.setCollider(collider);
    m_dirty = true;
    return e.id();
}

EntityId EditorDocument::addEmpty(Vec2 position)
{
    Entity& e = m_scene->world().createEntity("Entidade");
    e.setPosition(position);
    m_dirty = true;
    return e.id();
}

void EditorDocument::fitCollider(Entity& entity)
{
    easyrpg::Collider collider = entity.collider();
    collider.offset = {};
    collider.size = easyrpg::detail::visualSize(entity, m_resources);
    entity.setCollider(collider);
    m_dirty = true;
}

EntityId EditorDocument::pick(Vec2 point)
{
    const auto order = m_scene->world().entitiesByDrawOrder();
    for (auto it = order.rbegin(); it != order.rend(); ++it)
    {
        const Entity& e = **it;
        const Vec2    scale = e.scale();
        if (!e.visible() || scale.x == 0.f || scale.y == 0.f)
            continue;

        // Leva o ponto para o espaco da imagem (desfaz translacao, rotacao e escala).
        const Vec2  d = point - e.position();
        const float radians = -e.rotation() * 3.14159265f / 180.f;
        const float c = std::cos(radians);
        const float s = std::sin(radians);
        const Vec2  local{(d.x * c - d.y * s) / scale.x, (d.x * s + d.y * c) / scale.y};

        // Entidades sem imagem sao selecionadas pela area do colisor.
        const Vec2          origin = e.texture().empty() ? e.collider().offset : Vec2{};
        const Vec2          size = easyrpg::detail::visualSize(e, m_resources);
        const easyrpg::Rect area{origin.x, origin.y, size.x, size.y};
        if (area.contains(local))
            return e.id();
    }
    return 0;
}
} // namespace editor
