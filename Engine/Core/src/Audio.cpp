#include "EasyRPG/Audio.hpp"
#include "Core/src/Paths.hpp"

#include <algorithm>
#include <iostream>
#include <list>
#include <map>
#include <set>

#ifdef EASYRPG_HAS_AUDIO
#include <SFML/Audio/Music.hpp>
#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>
#endif

namespace easyrpg
{
struct Audio::Impl
{
    ResourceManager& resources;
    std::set<std::string> warned;
#ifdef EASYRPG_HAS_AUDIO
    std::map<std::string, std::unique_ptr<sf::SoundBuffer>> buffers;
    std::list<sf::Sound>                                    sounds;
    std::unique_ptr<sf::Music>                              music;
    std::string                                             musicFile;
#endif
    explicit Impl(ResourceManager& r) : resources(r) {}

    void warn(const std::string& message)
    {
        if (warned.insert(message).second)
            std::cout << "[aviso de audio] " << message << std::endl;
    }
};

Audio::Audio(ResourceManager& resources) : m_impl(std::make_unique<Impl>(resources)) {}
Audio::~Audio() = default;

#ifdef EASYRPG_HAS_AUDIO
void Audio::playSound(const std::string& file, float volume, float pitch)
{
    auto& buffer = m_impl->buffers[file];
    if (!buffer)
    {
        auto loaded = std::make_unique<sf::SoundBuffer>();
        if (!loaded->loadFromFile(detail::fromUtf8(m_impl->resources.resolve(file))))
        {
            m_impl->buffers.erase(file);
            m_impl->warn("nao consegui abrir o som '" + file + "' (precisa estar em assets/, formato wav/ogg/flac)");
            return;
        }
        buffer = std::move(loaded);
    }
    m_impl->sounds.remove_if([](const sf::Sound& s) { return s.getStatus() == sf::SoundSource::Status::Stopped; });
    sf::Sound& sound = m_impl->sounds.emplace_back(*buffer);
    sound.setVolume(std::clamp(volume, 0.f, 100.f));
    sound.setPitch(std::clamp(pitch, 0.1f, 4.f));
    sound.play();
}

void Audio::playMusic(const std::string& file, bool loop, float volume)
{
    if (m_impl->music && m_impl->musicFile == file && m_impl->music->getStatus() == sf::SoundSource::Status::Playing)
        return;
    auto music = std::make_unique<sf::Music>();
    if (!music->openFromFile(detail::fromUtf8(m_impl->resources.resolve(file))))
    {
        m_impl->warn("nao consegui abrir a musica '" + file + "' (precisa estar em assets/, formato ogg/wav/flac)");
        return;
    }
    music->setLooping(loop);
    m_volume = std::clamp(volume, 0.f, 100.f);
    m_fading = false;
    music->setVolume(m_volume);
    music->play();
    m_impl->music = std::move(music);
    m_impl->musicFile = file;
}

void Audio::stopMusic()
{
    m_fading = false;
    if (m_impl->music)
        m_impl->music->stop();
    m_impl->music.reset();
    m_impl->musicFile.clear();
}

void Audio::setMusicVolume(float volume)
{
    m_fading = false;
    m_volume = std::clamp(volume, 0.f, 100.f);
    if (m_impl->music)
        m_impl->music->setVolume(m_volume);
}
void Audio::setMusicPitch(float pitch)
{
    if (m_impl->music)
        m_impl->music->setPitch(std::clamp(pitch, 0.1f, 4.f));
}
void Audio::pauseMusic()
{
    if (m_impl->music)
        m_impl->music->pause();
}
void Audio::resumeMusic()
{
    if (m_impl->music && m_impl->music->getStatus() == sf::SoundSource::Status::Paused)
        m_impl->music->play();
}
bool Audio::isMusicPlaying() const
{
    return m_impl->music && m_impl->music->getStatus() == sf::SoundSource::Status::Playing;
}
std::string Audio::currentMusic() const
{
    return m_impl->music && m_impl->music->getStatus() != sf::SoundSource::Status::Stopped ? m_impl->musicFile : std::string();
}
bool Audio::currentMusicLoops() const { return m_impl->music && m_impl->music->isLooping(); }
void Audio::update(float dt)
{
    if (!m_fading || !m_impl->music)
        return;
    m_fadeTime += dt;
    const float t = m_fadeLen <= 0.f ? 1.f : std::min(1.f, m_fadeTime / m_fadeLen);
    m_volume = m_fadeFrom + (m_fadeTo - m_fadeFrom) * t;
    m_impl->music->setVolume(m_volume);
    if (t >= 1.f)
    {
        m_fading = false;
        if (m_stopAtEnd)
            stopMusic();
    }
}
#else
void Audio::setMusicPitch(float) {}
void Audio::pauseMusic() {}
void Audio::resumeMusic() {}
bool Audio::isMusicPlaying() const { return false; }
std::string Audio::currentMusic() const { return {}; }
bool Audio::currentMusicLoops() const { return false; }
void Audio::update(float) {}
void Audio::playSound(const std::string&, float, float) { m_impl->warn("engine compilada sem audio (EASYRPG_AUDIO=OFF)"); }
void Audio::playMusic(const std::string&, bool, float) { m_impl->warn("engine compilada sem audio (EASYRPG_AUDIO=OFF)"); }
void Audio::stopMusic() {}
void Audio::setMusicVolume(float) {}
#endif

float Audio::musicVolume() const { return m_volume; }

void Audio::fadeMusicTo(float volume, float seconds)
{
    m_fadeFrom = m_volume;
    m_fadeTo = std::clamp(volume, 0.f, 100.f);
    m_fadeTime = 0.f;
    m_fadeLen = seconds;
    m_stopAtEnd = false;
    m_fading = true;
}

void Audio::fadeOutMusic(float seconds)
{
    fadeMusicTo(0.f, seconds);
    m_stopAtEnd = true;
}

void Audio::playMusicFadeIn(const std::string& file, float seconds, bool loop, float volume)
{
    playMusic(file, loop, 0.f);
    fadeMusicTo(volume, seconds);
}
} // namespace easyrpg
