#pragma once
#include <string>
#include <SFML/Audio.hpp>
#include "../Model/DynArray.h"

// AudioManager: every sound and the music loop are generated in code at start-up
// (sine, square, saw and noise with envelopes), so no audio file can ever be missing.
// Files in assets/audio/sfx/<name>.wav or assets/audio/music/theme.ogg replace them if present.
class AudioManager {
public:
    static const int CLICK = 0;
    static const int STEP = 1;
    static const int GOOD = 2;
    static const int WRONG = 3;
    static const int WIPE = 4;
    static const int STAR = 5;
    static const int SIREN = 6;
    static const int RADIO = 7;
    static const int WIN = 8;
    static const int BUST = 9;
    static const int TYPE = 10;
    static const int COUNT = 11;

    AudioManager();
    ~AudioManager();

    void load();
    void play(int sound);
    void play(int sound, float pitch);
    void startMusic();
    void setMusicDuck(bool ducked);   // quieter music during missions

    int musicVolume() const { return musicLevel; }
    int soundVolume() const { return soundLevel; }
    bool muted() const { return mute; }
    void setMusicVolume(int level);   // 0..100
    void setSoundVolume(int level);   // 0..100
    void setMuted(bool on);

    void loadSettings(const std::string& path);
    void saveSettings(const std::string& path) const;

    // Only for the report: total generated samples.
    int sampleCount() const;

    // Demo recording: instead of playing, every sound and music change is logged with its
    // time, then mixed into one WAV file for the demo video.
    void startRecording();
    void setRecordTime(float seconds) { recordTime = seconds; }
    bool writeRecording(const std::string& path, float seconds) const;

private:
    static const int VOICES = 10;
    static const int RATE = 22050;

    sf::SoundBuffer buffers[COUNT];
    sf::SoundBuffer musicBuffer;
    sf::Sound* voices[VOICES];
    sf::Sound* music;
    int nextVoice;
    int musicLevel;
    int soundLevel;
    bool mute;
    bool ducked;
    bool ready;
    int samples;

    // One logged sound for the demo recording. sound = -1 means "music gain changed to 'volume'".
    struct Event {
        int sound;
        float pitch;
        float volume;   // 0..1
        float time;
    };
    bool recording;
    float recordTime;
    float musicStart;   // recording time the music started, -1 = not started
    DynArray<Event> events;

    void applyMusicVolume();
    float musicGain() const;
    void addSamples(DynArray<float>& out, const sf::SoundBuffer& buffer, int first, float pitch, float volume) const;
    bool fill(sf::SoundBuffer& buffer, const DynArray<float>& wave);
    void makeSound(int sound, DynArray<float>& wave) const;
    void makeMusic(DynArray<float>& wave) const;
};
