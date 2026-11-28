// Testes que nao precisam de janela nem de placa de video.
#include "TestFramework.hpp"

#include <EasyRPG.hpp>
#include <EasyRPG/SceneManager.hpp>

#include <filesystem>
#include <fstream>
#include <limits>

using namespace easyrpg;
namespace fs = std::filesystem;

namespace
{
Entity& box(World& w, Vec2 pos, Vec2 size, bool solid = true)
{
    Entity& e = w.createEntity("box");
    e.setPosition(pos);
    e.setCollider({true, solid, {}, size});
    return e;
}
} // namespace

TEST(retangulos_encostados_nao_colidem)
{
    const Rect a{0, 0, 10, 10};
    CHECK(!a.intersects({10, 0, 5, 5}));
    CHECK(a.intersects({9.9f, 9.9f, 5, 5}));
    CHECK_NEAR(length(normalized({1, 1})), 1.f);
    CHECK(normalized({0, 0}) == Vec2{});
}

TEST(parede_bloqueia_nos_quatro_lados)
{
    const Vec2 starts[] = {{-20, 0}, {30, 0}, {0, -20}, {0, 30}};
    const Vec2 deltas[] = {{50, 0}, {-50, 0}, {0, 50}, {0, -50}};
    const Vec2 expected[] = {{-10, 0}, {10, 0}, {0, -10}, {0, 10}};
    for (int i = 0; i < 4; ++i)
    {
        World w;
        box(w, {0, 0}, {10, 10});
        Entity&    mover = box(w, starts[i], {10, 10});
        const auto r = w.moveAndCollide(mover, deltas[i]);
        CHECK_NEAR(mover.position().x, expected[i].x);
        CHECK_NEAR(mover.position().y, expected[i].y);
        CHECK(r.blockedX == (deltas[i].x != 0));
        CHECK(r.blockedY == (deltas[i].y != 0));
    }
}

TEST(nao_atravessa_parede_fina_com_passo_grande)
{
    World w;
    box(w, {100, 0}, {1, 100});
    Entity& mover = box(w, {0, 10}, {10, 10});
    w.moveAndCollide(mover, {100000, 0});
    CHECK_NEAR(mover.position().x, 90.f);
}

TEST(desliza_na_parede_e_continua_encostado)
{
    World w;
    box(w, {20, -100}, {10, 300});
    Entity& mover = box(w, {0, 0}, {10, 10});
    for (int i = 0; i < 200; ++i)
        w.moveAndCollide(mover, {0.7f, 0.3f});
    CHECK_NEAR(mover.position().x, 10.f);
    CHECK_NEAR(mover.position().y, 60.f);
    w.moveAndCollide(mover, {-5, 0});
    CHECK_NEAR(mover.position().x, 5.f);
}

TEST(movimento_fracionario_nao_penetra)
{
    World w;
    Entity& wall = box(w, {33.3f, 0}, {10, 10});
    Entity& mover = box(w, {0.1f, 0}, {7.7f, 10});
    for (int i = 0; i < 500; ++i)
    {
        w.moveAndCollide(mover, {0.173f, 0});
        CHECK(mover.bounds().right() <= wall.bounds().x + 0.001f);
    }
}

TEST(gatilho_nao_bloqueia_mas_e_detectado)
{
    World   w;
    Entity& trigger = box(w, {20, 0}, {10, 10}, false);
    Entity& mover = box(w, {0, 0}, {10, 10});
    w.moveAndCollide(mover, {20, 0});
    CHECK_NEAR(mover.position().x, 20.f);
    const auto hits = w.overlapping(mover);
    CHECK(hits.size() == 1 && hits[0] == &trigger);
}

TEST(quem_ja_esta_sobreposto_consegue_sair)
{
    World w;
    box(w, {0, 0}, {10, 10});
    Entity& mover = box(w, {5, 0}, {10, 10});
    w.moveAndCollide(mover, {20, 0});
    CHECK_NEAR(mover.position().x, 25.f);
}

TEST(colisor_respeita_escala_inclusive_negativa)
{
    World   w;
    Entity& e = w.createEntity();
    e.setPosition({100, 100});
    e.setCollider({true, true, {2, 3}, {10, 5}});
    e.setScale({2, 2});
    CHECK_NEAR(e.bounds().x, 104.f);
    CHECK_NEAR(e.bounds().width, 20.f);
    e.setScale({-1, 1});
    CHECK_NEAR(e.bounds().x, 88.f);
    CHECK_NEAR(e.bounds().width, 10.f);
}

TEST(valores_invalidos_sao_rejeitados)
{
    World   w;
    Entity& e = w.createEntity();
    CHECK_THROWS(e.setPosition({std::numeric_limits<float>::quiet_NaN(), 0}));
    CHECK_THROWS(e.setScale({std::numeric_limits<float>::infinity(), 1}));
    CHECK_THROWS(e.setCollider({true, true, {}, {-1, 1}}));
    CHECK_THROWS(w.createEntityWithId(e.id(), "repetido"));
    CHECK_THROWS(w.createEntityWithId(0, "zero"));
    World other;
    CHECK_THROWS(other.moveAndCollide(e, {1, 1}));
}

TEST(sprite_expira_com_seguranca)
{
    World   w;
    Entity& e = w.createEntity("a");
    Sprite  sprite(w.track(e.id()));
    Sprite  copy = sprite;
    copy.setPosition(4, 5);
    CHECK(sprite.position() == (Vec2{4, 5}));
    sprite.destroy();
    CHECK(!copy.isValid());
    CHECK_THROWS(copy.position());
    CHECK_THROWS(Sprite().entity());
    CHECK(w.size() == 0);
}

TEST(duplicar_ordenar_e_transferir)
{
    World   w;
    Entity& a = w.createEntity("a");
    a.setLayer(5);
    a.setTexture("x.png");
    Entity& b = w.createEntity("b");
    Entity* c = w.duplicate(a.id());
    CHECK(c && c->id() != a.id() && c->texture() == "x.png" && c->layer() == 5);
    const auto order = w.entitiesByDrawOrder();
    CHECK(order[0] == &b && order[1] == &a && order[2] == c);

    World target;
    target.takeFrom(w);
    CHECK(target.size() == 3 && w.size() == 0);
    CHECK(&target.find(b.id())->world() == &target);
    CHECK(target.createEntity().id() > c->id());
}

TEST(input_diferencia_pressionar_segurar_e_soltar)
{
    Input in;
    in.beginFrame();
    in.setKey(Key::W, true);
    CHECK(in.isKeyDown(Key::W) && in.wasKeyPressed(Key::W));
    in.beginFrame();
    in.setKey(Key::W, true); // repeticao
    CHECK(in.isKeyDown(Key::W) && !in.wasKeyPressed(Key::W));
    in.releaseAll();
    CHECK(!in.isKeyDown(Key::W) && in.wasKeyReleased(Key::W));
    in.beginFrame();
    in.setMouseButton(MouseButton::Left, true);
    in.setMouseButton(MouseButton::Left, false); // clique dentro do mesmo quadro
    CHECK(in.wasMousePressed(MouseButton::Left) && in.wasMouseReleased(MouseButton::Left));
    CHECK(!in.isKeyDown(Key::Count));
}

TEST(gerenciador_de_cenas)
{
    SceneManager scenes;
    CHECK(scenes.current().name() == "main");
    Scene& second = scenes.create("dungeon");
    CHECK(scenes.current().name() == "main");
    scenes.switchTo("dungeon");
    CHECK(&scenes.current() == &second);
    CHECK(!scenes.remove("dungeon"));
    CHECK(scenes.remove("main"));
    CHECK_THROWS(scenes.create("dungeon"));
    CHECK_THROWS(scenes.create(""));
    CHECK_THROWS(scenes.switchTo("nada"));
    CHECK(scenes.names().size() == 1);
}

TEST(cena_ida_e_volta_em_json)
{
    Scene scene("vila \xc3\xa7");
    scene.setBackground({1, 2, 3, 4});
    Entity& e = scene.world().createEntityWithId(42, "her\xc3\xb3i");
    e.setTexture("sprites/hero.png");
    e.setPosition({1.5f, -2.25f});
    e.setScale({-3, 3});
    e.setRotation(90);
    e.setLayer(-7);
    e.setVisible(false);
    e.setCollider({true, false, {1, 2}, {3, 4}});

    const std::string json = SceneSerializer::toJson(scene);
    const auto        copy = SceneSerializer::fromJson(json);
    CHECK(SceneSerializer::toJson(*copy) == json);
    CHECK(copy->name() == scene.name());
    const Entity* r = copy->world().find(42);
    CHECK(r && r->name() == e.name() && r->position() == e.position() && !r->visible() && r->layer() == -7);
    CHECK(r && !r->collider().solid && r->collider().size == (Vec2{3, 4}));
}

TEST(json_invalido_gera_erro_claro)
{
    const std::string head = R"({"format":"easyrpg.scene","version":1,"name":"x","entities":)";
    const std::string bad[] = {
        "", "nao e json", "[]", "{}",
        R"({"format":"easyrpg.scene","version":2,"name":"x","entities":[]})",
        R"({"format":"easyrpg.scene","version":1,"name":"","entities":[]})",
        head + "{}}",
        head + R"([{"name":"sem id"}]})",
        head + R"([{"id":-1}]})",
        head + R"([{"id":1},{"id":1}]})",
        head + R"([{"id":1,"position":[1]}]})",
        head + R"([{"id":1,"position":["a",2]}]})",
        head + R"([{"id":1,"position":[1e300,2]}]})",
        head + R"([{"id":1,"layer":1.5}]})",
        head + R"([{"id":1,"visible":"sim"}]})",
        head + R"([{"id":1,"collider":{"size":[-1,1]}}]})",
        R"({"format":"easyrpg.scene","version":1,"name":"x","background":[0,0,0,300],"entities":[]})"};
    for (const auto& text : bad)
        CHECK_THROWS(SceneSerializer::fromJson(text));
    CHECK(SceneSerializer::fromJson(head + R"([{"id":9}]})")->world().size() == 1);
}

TEST(salva_sobrescreve_e_carrega_em_pasta_com_acento)
{
    const fs::path dir = fs::temp_directory_path() / fs::u8path("easyrpg_teste_a\xc3\xa7\xc3\xa3o");
    fs::remove_all(dir);
    const std::string path = (dir / "sub" / "cena.json").u8string();

    Scene scene("a");
    SceneSerializer::save(scene, path);
    scene.world().createEntity("novo");
    SceneSerializer::save(scene, path); // sobrescrever precisa funcionar no Windows
    CHECK(SceneSerializer::load(path)->world().size() == 1);
    CHECK(!fs::exists(fs::u8path(path + ".tmp")));

    CHECK_THROWS(SceneSerializer::load((dir / "falta.json").u8string()));
    CHECK_THROWS(SceneSerializer::save(scene, dir.u8string())); // destino e uma pasta
    fs::remove_all(dir);
}

TEST(cenas_da_demo_sao_validas)
{
    const fs::path root = fs::u8path(EASYRPG_SOURCE_DIR) / "Examples" / "rpg_demo";
    for (const char* name : {"village", "house"})
    {
        const auto scene = SceneSerializer::load((root / "scenes" / (std::string(name) + ".json")).u8string());
        CHECK(scene->name() == name);
        CHECK(scene->world().findByName("player") != nullptr);
        for (const Entity* e : scene->world().entities())
            if (!e->texture().empty())
                CHECK(fs::exists(root / "assets" / e->texture()));
    }
}

TEST(tilemap_pinta_enche_e_redimensiona)
{
    Tilemap t;
    t.resize(4, 3);
    CHECK(t.get(0, 0) == -1);
    t.set(1, 1, 5);
    t.set(9, 9, 5); // fora: ignorado
    CHECK(t.get(1, 1) == 5);
    t.fill(0, 0, 2); // balde: tudo menos a celula pintada
    CHECK(t.get(3, 2) == 2 && t.get(1, 1) == 5);
    t.resize(2, 2);
    CHECK(t.get(1, 1) == 5 && t.get(3, 2) == -1);
    t.setSolidTile(5, true);
    t.setSolidTile(5, true);
    CHECK(t.solid.size() == 1 && t.isSolidAt(1, 1) && !t.isSolidAt(0, 0));
    CHECK_THROWS(t.resize(-1, 4));
}

TEST(tiles_solidos_bloqueiam_e_tiles_livres_nao)
{
    World w;
    Tilemap& t = w.tilemaps().emplace_back();
    t.tileSize = 16;
    t.resize(5, 3);
    t.position = {0.f, 0.f};
    t.set(3, 1, 7);
    t.setSolidTile(7, true);
    Entity& e = box(w, {0.f, 16.f}, {10.f, 10.f});
    const MoveResult r = w.moveAndCollide(e, {100.f, 0.f});
    CHECK(r.blockedX);
    CHECK(std::fabs(e.position().x - 38.f) < 0.01f); // encosta no tile 3 (x = 48) com 10 px de largura
    Entity& f = box(w, {0.f, 0.f}, {10.f, 10.f}); // linha de cima: livre
    CHECK(!w.moveAndCollide(f, {60.f, 0.f}).blockedX);
}

TEST(cena_guarda_camera_e_tilemaps_no_json)
{
    Scene scene("teste");
    scene.camera() = {3.f, "player", 4.f, true};
    Tilemap& t = scene.world().tilemaps().emplace_back();
    t.name = "chao";
    t.tileset = "vila.png";
    t.layer = -3;
    t.resize(3, 2);
    t.set(2, 1, 9);
    t.setSolidTile(9, true);
    const auto back = SceneSerializer::fromJson(SceneSerializer::toJson(scene));
    CHECK(back->camera().zoom == 3.f && back->camera().follow == "player" && back->camera().clampToMap);
    CHECK(back->world().tilemaps().size() == 1);
    const Tilemap& u = back->world().tilemaps()[0];
    CHECK(u.name == "chao" && u.tileset == "vila.png" && u.layer == -3);
    CHECK(u.width == 3 && u.height == 2 && u.get(2, 1) == 9 && u.isSolidTile(9));
    CHECK_THROWS(SceneSerializer::fromJson(
        R"({"format":"easyrpg.scene","version":1,"name":"x","entities":[],"tilemaps":[{"tiles":[[1,2],[3]]}]})"));
}

TEST(mochila_soma_remove_e_confere)
{
    Inventory bag;
    bag.add("Pocao", 2);
    bag.add("Chave");
    bag.add("Pocao");
    CHECK(bag.count("Pocao") == 3 && bag.has("Chave") && !bag.has("Chave", 2));
    CHECK(!bag.remove("Chave", 5) && bag.count("Chave") == 1); // nao tira o que nao tem
    CHECK(bag.remove("Chave") && !bag.has("Chave") && bag.items().size() == 1);
    bag.setEnabled(false);
    bag.open();
    CHECK(!bag.isOpen());
}

TEST(cenas_de_exemplo_com_tilemaps_apontam_para_arquivos_que_existem)
{
    const fs::path root = fs::path(EASYRPG_SOURCE_DIR) / "MeuJogo";
    for (const char* name : {"vila", "masmorra"})
    {
        const auto scene = SceneSerializer::load((root / "scenes" / (std::string(name) + ".json")).string());
        CHECK(scene->world().tilemaps().size() == 2);
        CHECK(scene->world().findByName("player") != nullptr);
        for (const Tilemap& t : scene->world().tilemaps())
        {
            CHECK(fs::exists(root / "assets" / t.tileset));
            CHECK(t.width > 0 && t.height > 0);
        }
    }
}

TEST(encostar_em_objeto_solido_conta_como_contato)
{
    World w;
    Entity& a = box(w, {0.f, 0.f}, {10.f, 10.f});
    box(w, {10.f, 0.f}, {10.f, 10.f}); // encostado, sem sobrepor
    CHECK(w.overlapping(a).size() == 1);
    Entity& far = box(w, {0.f, 50.f}, {10.f, 10.f});
    CHECK(w.overlapping(far).empty());
}

int main() { return test::runAll(); }
