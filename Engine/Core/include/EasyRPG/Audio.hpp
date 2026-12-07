#pragma once

#include "EasyRPG/ResourceManager.hpp"

#include <memory>
#include <string>

namespace easyrpg
{
/// Sons curtos (wav/ogg) e uma musica de fundo. Arquivos ficam em assets/.
/// Falhas (arquivo ausente, sem placa de som) so imprimem um aviso: o jogo continua.
class Audio
{
public:
    explicit Audio(ResourceManager& resources);
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    /// pitch: 1 = normal, 0.5 = metade da velocidade (mais grave), 2 = dobro (mais agudo).
    void playSound(const std::string& file, float volume = 100.f, float pitch = 1.f);
    /// Troca a musica de fundo. Tocar a mesma que ja esta tocando nao reinicia.
    void playMusic(const std::string& file, bool loop = true, float volume = 100.f);
    void stopMusic();
    void setMusicVolume(float volume);
    float musicVolume() const;
    void setMusicPitch(float pitch);
    void pauseMusic();
    void resumeMusic();
    bool isMusicPlaying() const;
    /// Arquivo da musica de fundo atual ("" se nao ha). Serve para retomar a trilha depois de uma cutscene em video.
    std::string currentMusic() const;
    bool        currentMusicLoops() const;

    /// Muda o volume da musica gradualmente ate 'volume' (0-100) em 'seconds' segundos.
    void fadeMusicTo(float volume, float seconds);
    /// Abaixa ate 0 e para a musica ao final.
    void fadeOutMusic(float seconds);
    /// Comeca em 0 e sobe ate 'volume'.
    void playMusicFadeIn(const std::string& file, float seconds, bool loop = true, float volume = 100.f);
    /// Chamado pela engine todo quadro (aplica os fades).
    void update(float dt);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
    float m_volume = 100.f;   ///< volume atual da musica (0-100)
    float m_fadeFrom = 100.f, m_fadeTo = 100.f, m_fadeTime = 0.f, m_fadeLen = 0.f;
    bool  m_fading = false, m_stopAtEnd = false;
};
} // namespace easyrpg
