// PUBLICO: neblina que vagueia devagar. Entidade "nevoa_N" com uma textura nevoa_1..3.png (camada alta, acima do escuro).
#include <EasyRPG.hpp>

namespace
{
class Nevoa : public easyrpg::Script
{
    Vec2  base{};
    float t = 0.f, fase = 0.f, vel = 0.1f;

    void onStart() override
    {
        base = self.position();
        const std::string n = self.entity().name();
        const int i = std::atoi(n.c_str() + n.find_last_of('_') + 1);
        fase = static_cast<float>(i) * 1.7f;
        vel = 0.07f + 0.02f * static_cast<float>(i % 3);
    }
    void onUpdate(float dt) override
    {
        t += dt;
        self.setPosition(base.x + std::sin(t * vel + fase) * 90.f, base.y + std::sin(t * vel * 0.6f + fase * 2.f) * 12.f);
    }
};
} // namespace

EASYRPG_SCRIPT(Nevoa)
