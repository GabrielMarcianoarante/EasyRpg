// Operacoes do editor (sem interface). Precisa de contexto grafico para decodificar PNGs.
#include "TestFramework.hpp"

#include "EditorDocument.hpp"
#include "EasyRPG/SceneSerializer.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;
using easyrpg::Vec2;

namespace
{
const fs::path kHero = fs::u8path(EASYRPG_SOURCE_DIR) / "Examples/rpg_demo/assets/hero.png";
const fs::path kRock = fs::u8path(EASYRPG_SOURCE_DIR) / "Examples/rpg_demo/assets/rock.png";

fs::path freshDir()
{
    const fs::path dir = fs::temp_directory_path() / fs::u8path("easyrpg_editor_cora\xc3\xa7\xc3\xa3o");
    fs::remove_all(dir);
    fs::create_directories(dir);
    return dir;
}
} // namespace

TEST(importar_adicionar_salvar_e_reabrir)
{
    const fs::path           dir = freshDir();
    easyrpg::ResourceManager resources;
    editor::EditorDocument   doc(resources);
    doc.openProject(dir);
    CHECK(doc.listAssets().empty());

    CHECK(doc.importPng(kHero) == "hero.png");
    CHECK(doc.importPng(kHero) == "hero.png"); // identico: reutiliza
    fs::copy_file(kRock, dir / "hero.png");
    CHECK(doc.importPng(dir / "hero.png") == "hero_1.png"); // diferente: nao sobrescreve
    CHECK(doc.listAssets().size() == 2);

    const auto id = doc.addSprite("hero.png", {10, 20});
    CHECK(doc.isDirty());
    CHECK(doc.scene().world().find(id)->collider().size == (Vec2{16, 20}));
    CHECK_THROWS(doc.save()); // sem nome ainda
    CHECK_THROWS(doc.saveAs("../fora"));
    CHECK_THROWS(doc.saveAs(""));
    doc.saveAs("floresta");
    CHECK(!doc.isDirty() && doc.listScenes().size() == 1);

    doc.newScene();
    CHECK(doc.scene().world().size() == 0);
    doc.openScene(dir / "scenes" / "floresta.json");
    CHECK(doc.scene().name() == "floresta" && doc.scene().world().size() == 1);

    std::ofstream(dir / "scenes" / "ruim.json") << "{";
    CHECK_THROWS(doc.openScene(dir / "scenes" / "ruim.json"));
    CHECK(doc.scene().name() == "floresta"); // preservada
    fs::remove_all(dir);
}

TEST(importacao_rejeita_arquivos_invalidos)
{
    const fs::path           dir = freshDir();
    easyrpg::ResourceManager resources;
    editor::EditorDocument   doc(resources);
    doc.openProject(dir);
    std::ofstream(dir / "falso.png") << "texto";
    std::ofstream(dir / "cortado.png", std::ios::binary) << "\x89PNG\r\n\x1a\n";
    std::ofstream(dir / "nota.txt") << "texto";
    CHECK_THROWS(doc.importPng(dir / "falso.png"));
    CHECK_THROWS(doc.importPng(dir / "cortado.png"));
    CHECK_THROWS(doc.importPng(dir / "nota.txt"));
    CHECK_THROWS(doc.importPng(dir / "sumiu.png"));
    CHECK(doc.listAssets().empty());
    fs::remove_all(dir);
}

TEST(selecao_respeita_camada_escala_e_rotacao)
{
    const fs::path           dir = freshDir();
    easyrpg::ResourceManager resources;
    editor::EditorDocument   doc(resources);
    doc.openProject(dir);
    doc.importPng(kRock);
    const auto bottom = doc.addSprite("rock.png", {0, 0});
    const auto top = doc.addSprite("rock.png", {0, 0});
    CHECK(doc.pick({8, 8}) == top);
    doc.scene().world().find(bottom)->setLayer(1);
    CHECK(doc.pick({8, 8}) == bottom);
    doc.scene().world().find(bottom)->setVisible(false);
    CHECK(doc.pick({8, 8}) == top);
    doc.scene().world().find(top)->setScale({3, 3});
    CHECK(doc.pick({40, 40}) == top);
    doc.scene().world().find(top)->setRotation(90);
    CHECK(doc.pick({40, 40}) == 0);
    CHECK(doc.pick({-40, 40}) == top);
    fs::remove_all(dir);
}

TEST(modelos_de_script_tem_sintaxe_valida)
{
    const fs::path           dir = freshDir();
    easyrpg::ResourceManager resources;
    editor::EditorDocument   doc(resources);
    doc.openProject(dir);
    for (int i = 0; i < 5; ++i)
    {
        const auto path = doc.createScript("s" + std::to_string(i), static_cast<editor::ScriptTemplate>(i));
        CHECK(doc.readScript(path).find("EASYRPG_SCRIPT(" + path + ")") != std::string::npos);
    }
    CHECK(doc.listScripts().size() == 5);
    CHECK_THROWS(doc.createScript("s0", editor::ScriptTemplate::Empty));
    CHECK_THROWS(doc.createScript("../x", editor::ScriptTemplate::Empty));
    CHECK_THROWS(doc.createScript("1abc", editor::ScriptTemplate::Empty));
    CHECK_THROWS(doc.createScript("Game", editor::ScriptTemplate::Empty));
    fs::remove_all(dir);
}

int main()
{
#if defined(__linux__)
    if (!std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY"))
        return 77;
#endif
    return test::runAll();
}
