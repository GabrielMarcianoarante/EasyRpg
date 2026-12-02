#include "Graphics/src/WorldRenderer.hpp"
#include "Resources/src/ResourceAccess.hpp"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace easyrpg::detail
{
namespace
{
// Desenha so os tiles que aparecem na tela (mapas grandes continuam rapidos).
void drawTilemap(sf::RenderTarget& target, const Tilemap& map, ResourceManager& resources)
{
    if (!map.visible || map.width <= 0 || map.height <= 0 || map.tileSize <= 0)
        return;
    const sf::Texture* texture = map.tileset.empty() ? nullptr : ResourceAccess::texture(resources, map.tileset);
    const sf::Vector2u size = texture ? texture->getSize() : sf::Vector2u{};
    const int          columns = texture ? static_cast<int>(size.x) / map.tileSize : 0;
    const int          rows = texture ? static_cast<int>(size.y) / map.tileSize : 0;

    const sf::View view = target.getView();
    const sf::Vector2f half = view.getSize() / 2.f;
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    map.worldToCell({view.getCenter().x - half.x, view.getCenter().y - half.y}, x0, y0);
    map.worldToCell({view.getCenter().x + half.x, view.getCenter().y + half.y}, x1, y1);
    x0 = std::max(x0, 0);
    y0 = std::max(y0, 0);
    x1 = std::min(x1, map.width - 1);
    y1 = std::min(y1, map.height - 1);

    sf::VertexArray quads(sf::PrimitiveType::Triangles);
    const float     ts = static_cast<float>(map.tileSize);
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x)
        {
            const int id = map.get(x, y);
            if (id < 0)
                continue;
            const Rect         r = map.cellRect(x, y);
            const sf::Vector2f a{r.x, r.y}, b{r.right(), r.y}, c{r.right(), r.bottom()}, d{r.x, r.bottom()};
            const bool         valid = texture && columns > 0 && id < columns * rows;
            sf::Vector2f       ta, tb, tc, td;
            sf::Color          color = sf::Color::White;
            if (valid)
            {
                const float u = static_cast<float>((id % columns) * map.tileSize);
                const float v = static_cast<float>((id / columns) * map.tileSize);
                ta = {u, v};
                tb = {u + ts, v};
                tc = {u + ts, v + ts};
                td = {u, v + ts};
            }
            else
                color = sf::Color(255, 0, 255, 140); // tile fora da imagem ou imagem ausente
            const std::pair<sf::Vector2f, sf::Vector2f> corners[6] = {{a, ta}, {b, tb}, {c, tc}, {a, ta}, {c, tc}, {d, td}};
            for (const auto& corner : corners)
                quads.append({corner.first, color, corner.second});
        }
    if (quads.getVertexCount() == 0)
        return;
    sf::RenderStates states;
    if (texture)
        states.texture = texture;
    target.draw(quads, states);
}
} // namespace

void drawWorld(sf::RenderTarget& target, const World& world, ResourceManager& resources)
{
    std::vector<const Tilemap*> maps;
    for (const Tilemap& map : world.tilemaps())
        maps.push_back(&map);
    std::stable_sort(maps.begin(), maps.end(), [](const Tilemap* a, const Tilemap* b) { return a->layer < b->layer; });
    std::size_t nextMap = 0;

    for (const Entity* e : world.entitiesByDrawOrder())
    {
        // Mapas com camada menor ou igual ficam atras da entidade.
        while (nextMap < maps.size() && maps[nextMap]->layer <= e->layer())
            drawTilemap(target, *maps[nextMap++], resources);
        if (!e->visible() || e->texture().empty())
            continue;

        const sf::Vector2f position{e->position().x, e->position().y};
        const sf::Vector2f scale{e->scale().x, e->scale().y};

        if (const sf::Texture* texture = ResourceAccess::texture(resources, e->texture()))
        {
            sf::Sprite sprite(*texture);
            if (e->frameColumns() * e->frameRows() > 1)
            {
                const int fw = static_cast<int>(texture->getSize().x) / e->frameColumns();
                const int fh = static_cast<int>(texture->getSize().y) / e->frameRows();
                sprite.setTextureRect(sf::IntRect({(e->frame() % e->frameColumns()) * fw, (e->frame() / e->frameColumns()) * fh}, {fw, fh}));
            }
            sprite.setPosition(position);
            sprite.setScale(scale);
            sprite.setRotation(sf::degrees(e->rotation()));
            target.draw(sprite);
        }
        else
        {
            sf::RectangleShape placeholder({e->collider().size.x, e->collider().size.y});
            placeholder.setPosition(position);
            placeholder.setScale(scale);
            placeholder.setRotation(sf::degrees(e->rotation()));
            placeholder.setFillColor(sf::Color(255, 0, 255, 180));
            target.draw(placeholder);
        }
    }
    while (nextMap < maps.size())
        drawTilemap(target, *maps[nextMap++], resources);
}

Vec2 visualSize(const Entity& entity, ResourceManager& resources)
{
    if (const sf::Texture* texture = ResourceAccess::texture(resources, entity.texture()))
    {
        const auto size = texture->getSize();
        return {static_cast<float>(size.x / static_cast<unsigned>(std::max(entity.frameColumns(), 1))),
                static_cast<float>(size.y / static_cast<unsigned>(std::max(entity.frameRows(), 1)))};
    }
    return entity.collider().size;
}

Vec2 snapToPixel(Vec2 center, Vec2 viewPixels, float zoom)
{
    // Alinha a borda superior esquerda da view (correto tambem para tamanhos impares).
    const Vec2  half{viewPixels.x * 0.5f / zoom, viewPixels.y * 0.5f / zoom};
    const float left = std::round((center.x - half.x) * zoom) / zoom;
    const float top = std::round((center.y - half.y) * zoom) / zoom;
    return {left + half.x, top + half.y};
}
} // namespace easyrpg::detail
