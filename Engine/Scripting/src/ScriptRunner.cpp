#include "EasyRPG/ScriptRunner.hpp"
#include "EasyRPG/Error.hpp"

#include "Core/src/Paths.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <map>
#include <optional>
#include <system_error>
#include <set>
#include <utility>
#include <vector>

namespace easyrpg
{
using Json = nlohmann::json;

namespace
{
std::map<std::string, detail::ScriptFactory>& registry()
{
    static std::map<std::string, detail::ScriptFactory> all; // pronto antes de qualquer registro
    return all;
}

struct Instance
{
    std::weak_ptr<Entity>   entity;
    std::string             name;
    std::unique_ptr<Script> script; // nulo = desativado
    std::set<EntityId>      touching;
};
} // namespace

bool detail::registerScript(const char* name, const char* file, ScriptFactory factory)
{
    // Publico: scripts/Nome.cpp -> "Nome". Privado: scripts/<cena>/Nome.cpp -> "<cena>/Nome".
    std::string path = file;
    std::replace(path.begin(), path.end(), '\\', '/');
    std::string key = name;
    const std::size_t at = path.rfind("/scripts/");
    if (at != std::string::npos)
    {
        std::string relative = path.substr(at + 9);
        const std::size_t slash = relative.find('/');
        if (slash != std::string::npos)
            key = relative.substr(0, slash) + "/" + name;
    }
    registry()[key] = factory;
    return true;
}

struct ScriptRunner::Impl
{
    Game& game;
    // Chave: (cena, id). Cada cena preserva o estado dos seus scripts.
    std::map<std::pair<std::string, EntityId>, Instance> instances;
    std::map<std::string, int>                           values;
    std::set<std::string>                                loadedScenes;
    std::string                                          nextScene;
    std::string                                          nextEntrance;
    std::function<bool(const std::string&, const std::string&)> sceneGate;
    bool                                                 bypassGate = false;
    int                                                  errors = 0;
    std::optional<Vec2>                                  pendingPlayer;
    std::vector<std::string>                             sharedPrefixes;
    std::map<std::string, int>                           sharedSeen; // ultimo valor enviado/recebido (evita eco)

    bool isShared(const std::string& k) const
    {
        for (const auto& p : sharedPrefixes)
            if (k.compare(0, p.size(), p) == 0)
                return false;
        return true;
    }
    // Missoes/puzzles feitos por um valem para o outro. Valor so sobe (max): ninguem "desfaz" o progresso do parceiro.
    void syncShared()
    {
        if (!game.online())
        {
            sharedSeen.clear(); // ao reconectar, tudo que ja existe e reenviado
            return;
        }
        Game::NetMsg m;
        while (game.netTake(m, "flag:"))
        {
            const std::string k = m.key.substr(5);
            if (!isShared(k))
                continue;
            int& v = values[k];
            if (m.a > v)
                v = m.a;
            sharedSeen[k] = v;
        }
        for (const auto& [k, v] : values)
            if (v != 0 && isShared(k) && sharedSeen[k] != v)
            {
                sharedSeen[k] = v;
                game.netSend("flag:" + k, v);
            }
    }

    std::string savePath(int slot) const { return game.projectPath("saves/slot" + std::to_string(slot) + ".json"); }

    bool save(int slot)
    {
        try
        {
            Json root;
            root["scene"] = game.scene().name();
            root["values"] = values;
            Json inventory = Json::array();
            for (const InventoryItem& item : game.inventory().items())
                inventory.push_back({{"name", item.name}, {"count", item.count}, {"icon", item.icon}});
            root["inventory"] = inventory;
            if (Sprite player = game.findSprite("player"))
                root["player"] = {player.position().x, player.position().y};
            detail::writeFileAtomic(detail::fromUtf8(savePath(slot)), root.dump(2) + "\n");
            return true;
        }
        catch (const std::exception& e)
        {
            report(std::string("nao consegui salvar: ") + e.what());
            return false;
        }
    }

    bool load(int slot)
    {
        try
        {
            const Json root = Json::parse(detail::readFile(detail::fromUtf8(savePath(slot))));
            std::map<std::string, int> newValues;
            for (const auto& [key, v] : root.at("values").items())
                newValues[key] = v.get<int>();
            std::vector<InventoryItem> items;
            for (const Json& i : root.at("inventory"))
                items.push_back({i.at("name").get<std::string>(), i.at("count").get<int>(), i.value("icon", std::string())});
            const std::string scene = root.at("scene").get<std::string>();
            values = std::move(newValues);
            game.inventory().clear();
            for (const InventoryItem& i : items)
                game.inventory().addQuiet(i.name, i.count, i.icon);
            nextScene = scene;
            nextEntrance.clear();
            bypassGate = true; // carregar save nao espera o parceiro
            if (root.contains("player"))
                pendingPlayer = Vec2{root["player"][0].get<float>(), root["player"][1].get<float>()};
            return true;
        }
        catch (const std::exception& e)
        {
            report(std::string("nao consegui carregar o slot ") + std::to_string(slot) + ": " + e.what());
            return false;
        }
    }

    explicit Impl(Game& g) : game(g) {}

    void report(const std::string& message)
    {
        ++errors;
        std::cout << "[erro de script] " << message << std::endl;
    }

    // Executa um callback; uma excecao desativa a instancia (sem repetir o erro).
    template <class Action>
    void run(Instance& instance, Action action)
    {
        if (!instance.script || instance.entity.expired())
            return;
        try
        {
            action(*instance.script);
        }
        catch (const std::exception& e)
        {
            report(instance.name + ": " + e.what());
            instance.script.reset();
        }
    }
};

void Script::changeScene(const std::string& scene, const std::string& entrance)
{
    m_runner->m_impl->nextScene = scene;
    m_runner->m_impl->nextEntrance = entrance;
}

int& Script::value(const std::string& name) { return m_runner->m_impl->values[name]; }

bool Script::saveGame(int slot) { return m_runner->m_impl->save(slot); }
bool Script::loadGame(int slot) { return m_runner->m_impl->load(slot); }
bool Script::hasSave(int slot) const
{
    std::error_code ec;
    return std::filesystem::exists(detail::fromUtf8(m_runner->m_impl->savePath(slot)), ec);
}

void Script::tick(float dt)
{
    if (m_animOn && self.isValid())
    {
        m_animTime += dt;
        const int count = std::max(m_animLast - m_animFirst + 1, 1);
        self.setFrame(m_animFirst + static_cast<int>(m_animTime * m_animFps) % count);
    }
    std::vector<std::function<void()>> due;
    for (std::size_t i = 0; i < m_timers.size();)
    {
        Timer& t = m_timers[i];
        t.left -= dt;
        if (t.left > 0.f)
        {
            ++i;
            continue;
        }
        due.push_back(t.action);
        if (t.repeat)
        {
            t.left += std::max(t.interval, 0.001f);
            ++i;
        }
        else
            m_timers.erase(m_timers.begin() + static_cast<std::ptrdiff_t>(i));
    }
    for (auto& action : due)
        action();
}

ScriptRunner::ScriptRunner(Game& game) : m_impl(std::make_unique<Impl>(game)) {}
ScriptRunner::~ScriptRunner() = default;

int ScriptRunner::errorCount() const { return m_impl->errors; }

void ScriptRunner::setSceneGate(std::function<bool(const std::string&, const std::string&)> gate) { m_impl->sceneGate = std::move(gate); }

void ScriptRunner::shareValuesExcept(std::vector<std::string> localPrefixes) { m_impl->sharedPrefixes = std::move(localPrefixes); }

void ScriptRunner::syncValues() { m_impl->syncShared(); }

void ScriptRunner::unstick()
{
    m_impl->values["cutscene"] = 0;
    m_impl->values["fuga"] = 0;
    m_impl->game.setPaused(false);
}

void ScriptRunner::goScene(const std::string& scene, const std::string& entrance)
{
    m_impl->nextScene = scene;
    m_impl->nextEntrance = entrance;
    m_impl->bypassGate = true;
}

void ScriptRunner::changeScene(const std::string& name)
{
    // Cena ja carregada mantem o estado (itens coletados continuam coletados).
    if (m_impl->loadedScenes.count(name) != 0)
    {
        m_impl->game.scenes().switchTo(name);
        return;
    }
    Scene& scene = m_impl->game.loadScene("scenes/" + name + ".json");
    if (scene.name() != name)
        throw Error("O arquivo scenes/" + name + ".json declara o nome '" + scene.name() + "'");
    m_impl->loadedScenes.insert(name);
}

void ScriptRunner::updateUI(float dt)
{
    Impl&             impl = *m_impl;
    const std::string sceneName = impl.game.scene().name();
    for (auto& [key, instance] : impl.instances)
    {
        if (key.first != sceneName || !impl.nextScene.empty())
            continue;
        impl.run(instance, [dt](Script& s) { s.onUI(dt); });
    }
}

void ScriptRunner::update(float dt)
{
    Impl&             impl = *m_impl;
    const std::string sceneName = impl.game.scene().name();

    std::vector<EntityId> ids;
    for (const Entity* e : impl.game.world().entities())
        if (!e->script().empty())
            ids.push_back(e->id());

    for (const EntityId id : ids)
    {
        if (!impl.nextScene.empty())
            break;
        Entity* e = impl.game.world().find(id);
        if (!e)
            continue; // destruida por outro script

        Instance& instance = impl.instances[{sceneName, id}];
        if (instance.entity.lock().get() != e || instance.name != e->script())
        {
            instance = Instance{};
            instance.entity = impl.game.world().track(id);
            instance.name = e->script();
            const auto factory = registry().find(instance.name);
            const std::size_t slash = instance.name.find('/');
            if (slash != std::string::npos && instance.name.substr(0, slash) != sceneName)
                impl.report("script privado '" + instance.name + "' so funciona na cena '" +
                            instance.name.substr(0, slash) + "'.");
            else if (factory == registry().end())
                impl.report("script '" + instance.name +
                            "' nao existe. Confira o nome em EASYRPG_SCRIPT(...) e compile novamente.");
            else
            {
                instance.script = factory->second();
                instance.script->m_game = &impl.game;
                instance.script->m_runner = this;
                instance.script->self = Sprite(instance.entity);
                impl.run(instance, [](Script& s) { s.onStart(); });
            }
        }

        impl.run(instance, [dt](Script& s) { s.tick(dt); });
        impl.run(instance, [dt](Script& s) { s.onUpdate(dt); });

        // onTouch dispara uma vez quando o contato comeca. O script pode ter se destruido.
        if (!instance.script || instance.entity.expired() || !impl.nextScene.empty())
            continue;
        std::set<EntityId>  now;
        std::vector<Sprite> started;
        for (const Entity* other : impl.game.world().overlapping(*instance.entity.lock()))
        {
            now.insert(other->id());
            if (instance.touching.count(other->id()) == 0)
                started.emplace_back(impl.game.world().track(other->id()));
        }
        instance.touching = std::move(now);
        for (const Sprite& other : started)
            if (other.isValid() && impl.nextScene.empty())
                impl.run(instance, [&other](Script& s) { s.onTouch(other); });
    }

    if (!impl.nextScene.empty())
    {
        const bool bypass = std::exchange(impl.bypassGate, false);
        if (!bypass && impl.sceneGate && !impl.sceneGate(impl.nextScene, impl.nextEntrance))
        {
            impl.nextScene.clear(); // segurou: esperando o parceiro chegar na mesma porta
            impl.nextEntrance.clear();
            return;
        }
        const std::string target = std::exchange(impl.nextScene, {});
        const std::string entrance = std::exchange(impl.nextEntrance, {});
        try
        {
            changeScene(target);
            if (impl.pendingPlayer)
            {
                Sprite player = impl.game.findSprite("player");
                if (player)
                    player.setPosition(*impl.pendingPlayer);
                impl.pendingPlayer.reset();
            }
            if (!entrance.empty())
            {
                const Sprite marker = impl.game.findSprite(entrance);
                Sprite       player = impl.game.findSprite("player");
                if (!marker || !player)
                    throw Error("A cena '" + target + "' precisa de 'player' e '" + entrance + "'");
                player.setPosition(marker.position());
            }
        }
        catch (const Error& e)
        {
            impl.report(e.what());
        }
    }
}
} // namespace easyrpg
