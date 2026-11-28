#pragma once

#include "EasyRPG/Math.hpp"

#include <string>
#include <vector>

namespace easyrpg
{
/// Mapa de blocos (tiles) feito a partir de uma imagem "tileset": uma grade de quadradinhos
/// de tamanho igual. O tile 0 e o canto superior esquerdo da imagem, depois vai para a
/// direita e desce uma linha (id = linha * colunas + coluna). -1 = vazio.
struct Tilemap
{
    std::string name = "mapa";
    std::string tileset; ///< PNG em assets/
    int         tileSize = 16;
    int         width = 0;  ///< em tiles
    int         height = 0; ///< em tiles
    Vec2        position;   ///< canto superior esquerdo no mundo
    int         layer = -10; ///< como a camada das entidades: maior aparece na frente
    bool        visible = true;
    std::vector<int> tiles; ///< width * height ids, linha por linha
    std::vector<int> solid; ///< ids de tile que bloqueiam o movimento

    static constexpr int kEmpty = -1;
    static constexpr int kMaxSide = 2048;

    /// Muda o tamanho preservando o que cabe. Lanca Error se for invalido.
    void resize(int newWidth, int newHeight);

    bool inside(int x, int y) const { return x >= 0 && y >= 0 && x < width && y < height; }
    /// -1 fora do mapa ou vazio.
    int  get(int x, int y) const;
    /// Ignora posicoes fora do mapa.
    void set(int x, int y, int id);
    /// Balde de tinta: troca a regiao conectada de mesmo tile por 'id'.
    void fill(int x, int y, int id);

    bool isSolidTile(int id) const;
    void setSolidTile(int id, bool solid);
    /// true se a celula tem um tile marcado como solido.
    bool isSolidAt(int x, int y) const { return isSolidTile(get(x, y)); }

    /// Posicao (em tiles) sob um ponto do mundo. Pode cair fora do mapa.
    void worldToCell(Vec2 point, int& x, int& y) const;
    Rect cellRect(int x, int y) const;
    Rect bounds() const;

    /// Adiciona os retangulos solidos que tocam 'area'.
    void solidRectsIn(const Rect& area, std::vector<Rect>& out) const;
};
} // namespace easyrpg
