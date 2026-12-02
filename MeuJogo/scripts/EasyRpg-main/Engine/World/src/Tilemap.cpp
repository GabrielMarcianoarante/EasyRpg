#include "EasyRPG/Tilemap.hpp"
#include "EasyRPG/Error.hpp"

#include <algorithm>
#include <cmath>

namespace easyrpg
{
void Tilemap::resize(int newWidth, int newHeight)
{
    if (newWidth < 0 || newHeight < 0 || newWidth > kMaxSide || newHeight > kMaxSide)
        throw Error("Tamanho de mapa invalido (0 a " + std::to_string(kMaxSide) + " tiles)");
    std::vector<int> next(static_cast<std::size_t>(newWidth) * static_cast<std::size_t>(newHeight), kEmpty);
    for (int y = 0; y < std::min(height, newHeight); ++y)
        for (int x = 0; x < std::min(width, newWidth); ++x)
            next[static_cast<std::size_t>(y) * static_cast<std::size_t>(newWidth) + static_cast<std::size_t>(x)] =
                get(x, y);
    tiles = std::move(next);
    width = newWidth;
    height = newHeight;
}

int Tilemap::get(int x, int y) const
{
    if (!inside(x, y))
        return kEmpty;
    const auto index = static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x);
    return index < tiles.size() ? tiles[index] : kEmpty;
}

void Tilemap::set(int x, int y, int id)
{
    if (!inside(x, y))
        return;
    const auto index = static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x);
    if (index < tiles.size())
        tiles[index] = std::max(id, kEmpty);
}

void Tilemap::fill(int x, int y, int id)
{
    if (!inside(x, y))
        return;
    const int target = get(x, y);
    id = std::max(id, kEmpty);
    if (target == id)
        return;
    std::vector<std::pair<int, int>> pending{{x, y}};
    while (!pending.empty())
    {
        const auto [cx, cy] = pending.back();
        pending.pop_back();
        if (!inside(cx, cy) || get(cx, cy) != target)
            continue;
        set(cx, cy, id);
        pending.push_back({cx + 1, cy});
        pending.push_back({cx - 1, cy});
        pending.push_back({cx, cy + 1});
        pending.push_back({cx, cy - 1});
    }
}

bool Tilemap::isSolidTile(int id) const
{
    return id >= 0 && std::find(solid.begin(), solid.end(), id) != solid.end();
}

void Tilemap::setSolidTile(int id, bool value)
{
    if (id < 0)
        return;
    const auto it = std::find(solid.begin(), solid.end(), id);
    if (value && it == solid.end())
    {
        solid.push_back(id);
        std::sort(solid.begin(), solid.end());
    }
    else if (!value && it != solid.end())
        solid.erase(it);
}

void Tilemap::worldToCell(Vec2 point, int& x, int& y) const
{
    const float size = static_cast<float>(std::max(tileSize, 1));
    x = static_cast<int>(std::floor((point.x - position.x) / size));
    y = static_cast<int>(std::floor((point.y - position.y) / size));
}

Rect Tilemap::cellRect(int x, int y) const
{
    const float size = static_cast<float>(tileSize);
    return {position.x + static_cast<float>(x) * size, position.y + static_cast<float>(y) * size, size, size};
}

Rect Tilemap::bounds() const
{
    const float size = static_cast<float>(tileSize);
    return {position.x, position.y, static_cast<float>(width) * size, static_cast<float>(height) * size};
}

void Tilemap::solidRectsIn(const Rect& area, std::vector<Rect>& out) const
{
    if (solid.empty() || width == 0 || height == 0 || tileSize <= 0)
        return;
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    worldToCell({area.x, area.y}, x0, y0);
    worldToCell({area.right(), area.bottom()}, x1, y1);
    for (int y = std::max(y0, 0); y <= std::min(y1, height - 1); ++y)
        for (int x = std::max(x0, 0); x <= std::min(x1, width - 1); ++x)
            if (isSolidAt(x, y))
                out.push_back(cellRect(x, y));
}
} // namespace easyrpg
