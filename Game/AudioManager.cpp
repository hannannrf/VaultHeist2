#include "AudioManager.h"
#include <cmath>
#include <cstdint>
#include <fstream>
#include "../Model/Rng.h"

using namespace std;

// Synth: tiny additive synthesiser that writes into a float buffer (-1..1).
class Synth {
public:
    static const int SINE = 0;
    static const int SQUARE = 1;
    static const int SAW = 2;
    static const int TRIANGLE = 3;

    // Adds one note. The pitch glides from f0 to f1. The envelope rises over 'attack'
    // seconds and falls as (1 - t)^fall, so a larger 'fall' gives a shorter pluck.
    static void tone(DynArray<float>& wave, int rate, float start, float seconds, float f0, float f1, int shape,
                     float volume, float attack, float fall, bool wrap) {
        int first = (int)(start * rate);
        int count = (int)(seconds * rate);
        grow(wave, first + count, wrap);
        float phase = 0;
        for (int i = 0; i < count; i++) {
            float t = (float)i / count;
            float freq = f0 + (f1 - f0) * t;
            phase += freq / rate;
            phase -= floor(phase);
            float value = 0;
            if (shape == SINE) {
                value = sin(phase * 6.2831853f);
            } else if (shape == SQUARE) {
                value = 1;
                if (phase > 0.5f) {
                    value = -1;
                }
            } else if (shape == SAW) {
                value = phase * 2 - 1;
            } else {
                value = 4 * fabs(phase - 0.5f) - 1;
            }
            float env = pow(1 - t, fall);
            float time = (float)i / rate;
            if (time < attack) {
                env *= time / attack;
            }
            put(wave, first + i, value * env * volume, wrap);
        }
    }

    // Adds noise. smooth near 1 = dark rumble, near 0 = bright hiss. highPass removes the rumble.
    static void noise(DynArray<float>& wave, int rate, float start, float seconds, float volume, float smooth, bool highPass,
                      float fall, unsigned int seed, bool wrap) {
        Rng rng(seed);
        int first = (int)(start * rate);
        int count = (int)(seconds * rate);
        grow(wave, first + count, wrap);
        float low = 0;
        for (int i = 0; i < count; i++) {
            float t = (float)i / count;
            float white = rng.range(-1000, 1000) / 1000.0f;
            low += (white - low) * (1 - smooth);
            float value = low;
            if (highPass) {
                value = white - low;
            }
            put(wave, first + i, value * pow(1 - t, fall) * volume, wrap);
        }
    }

private:
    static void grow(DynArray<float>& wave, int length, bool wrap) {
        if (!wrap && wave.size() < length) {
            wave.resize(length, 0.0f);
        }
    }

    static void put(DynArray<float>& wave, int index, float value, bool wrap) {
        if (wrap) {
            index = index % wave.size();
        }
        wave[index] += value;
    }
};

AudioManager::AudioManager() {
    for (int i = 0; i < VOICES; i++) {
        voices[i] = nullptr;
    }
    music = nullptr;
    nextVoice = 0;
    musicLevel = 60;
    soundLevel = 80;
    mute = false;
    ducked = false;
    ready = false;
    samples = 0;
    recording = false;
    recordTime = 0;
    musicStart = -1;
}

AudioManager::~AudioManager() {
    for (int i = 0; i < VOICES; i++) {
        delete voices[i];
    }
    delete music;
}

bool AudioManager::fill(sf::SoundBuffer& buffer, const DynArray<float>& wave) {
    DynArray<int16_t> data;
    data.resize(wave.size(), 0);
    for (int i = 0; i < wave.size(); i++) {
        float v = wave[i];
        if (v > 1) v = 1;
        if (v < -1) v = -1;
        data[i] = (int16_t)(v * 30000);
    }
    samples += wave.size();
    return buffer.loadFromSamples(&data[0], (uint64_t)data.size(), 1, RATE, { sf::SoundChannel::Mono });
}

void AudioManager::makeSound(int sound, DynArray<float>& wave) const {
    const int R = RATE;
    if (sound == CLICK) {
        Synth::tone(wave, R, 0, 0.03f, 1200, 1100, Synth::SQUARE, 0.25f, 0.002f, 2, false);
    } else if (sound == STEP) {
        Synth::tone(wave, R, 0, 0.07f, 660, 880, Synth::SINE, 0.5f, 0.004f, 1.5f, false);
    } else if (sound == GOOD) {
        Synth::tone(wave, R, 0, 0.12f, 523, 523, Synth::TRIANGLE, 0.5f, 0.005f, 1.2f, false);
        Synth::tone(wave, R, 0.09f, 0.22f, 784, 784, Synth::TRIANGLE, 0.5f, 0.005f, 1.5f, false);
    } else if (sound == WRONG) {
        Synth::tone(wave, R, 0, 0.2f, 200, 110, Synth::SAW, 0.45f, 0.005f, 1, false);
        Synth::noise(wave, R, 0, 0.08f, 0.3f, 0.6f, false, 2, 7, false);
    } else if (sound == WIPE) {
        // Filtered noise that brightens: a whoosh.
        Synth::noise(wave, R, 0, 0.12f, 0.25f, 0.95f, false, 0.3f, 11, false);
        Synth::noise(wave, R, 0.08f, 0.22f, 0.3f, 0.7f, false, 2, 12, false);
    } else if (sound == STAR) {
        Synth::tone(wave, R, 0, 0.16f, 120, 55, Synth::SINE, 0.9f, 0.002f, 2, false);
        Synth::noise(wave, R, 0, 0.05f, 0.4f, 0.3f, false, 3, 13, false);
        Synth::tone(wave, R, 0.03f, 0.3f, 1568, 1568, Synth::SINE, 0.18f, 0.003f, 3, false);
    } else if (sound == SIREN) {
        for (int i = 0; i < 4; i++) {
            float f = 700;
            if (i % 2 == 1) {
                f = 940;
            }
            Synth::tone(wave, R, i * 0.3f, 0.32f, f, f, Synth::TRIANGLE, 0.35f, 0.02f, 0.3f, false);
        }
    } else if (sound == RADIO) {
        // Squelch: crackle, then a short beep, like a police scanner opening.
        Synth::noise(wave, R, 0, 0.09f, 0.22f, 0.2f, true, 1.5f, 17, false);
        Synth::tone(wave, R, 0.07f, 0.05f, 1020, 1020, Synth::SQUARE, 0.12f, 0.003f, 0.5f, false);
    } else if (sound == WIN) {
        float notes[] = { 523, 659, 784, 1046 };
        for (int i = 0; i < 4; i++) {
            Synth::tone(wave, R, i * 0.1f, 0.35f, notes[i], notes[i], Synth::TRIANGLE, 0.4f, 0.005f, 1.2f, false);
        }
    } else if (sound == BUST) {
        Synth::tone(wave, R, 0, 0.7f, 147, 98, Synth::SAW, 0.4f, 0.01f, 1, false);
        Synth::tone(wave, R, 0, 0.7f, 175, 117, Synth::SAW, 0.25f, 0.01f, 1, false);
    } else {
        Synth::tone(wave, R, 0, 0.018f, 2400, 1800, Synth::SQUARE, 0.12f, 0.001f, 2, false);
        Synth::noise(wave, R, 0, 0.015f, 0.15f, 0.1f, true, 2, 19, false);
    }
}

void AudioManager::makeMusic(DynArray<float>& wave) const {
    // Slow noir loop in D minor: walking bass, brushed snare, ride taps, soft chord pads and rain.
    const int R = RATE;
    float beat = 0.6f;   // 100 beats per minute
    int beats = 16;
    wave.resize((int)(beat * beats * R), 0.0f);
    float bass[] = { 73.42f, 87.31f, 110.0f, 130.81f, 98.0f, 116.54f, 146.83f, 87.31f,
                     110.0f, 138.59f, 164.81f, 98.0f, 73.42f, 110.0f, 87.31f, 82.41f };
    for (int i = 0; i < beats; i++) {
        Synth::tone(wave, R, i * beat, 0.55f, bass[i], bass[i], Synth::TRIANGLE, 0.42f, 0.01f, 1.6f, true);
        // Ride: a tap on each beat and a swung tap before the next one.
        Synth::noise(wave, R, i * beat, 0.07f, 0.07f, 0.1f, true, 3, 100 + i, true);
        Synth::noise(wave, R, i * beat + beat * 0.66f, 0.05f, 0.04f, 0.1f, true, 3, 200 + i, true);
        if (i % 2 == 1) {
            Synth::noise(wave, R, i * beat, 0.28f, 0.1f, 0.55f, false, 1.5f, 300 + i, true);
        }
    }
    float chords[4][4] = { { 146.83f, 174.61f, 220.0f, 261.63f },
                           { 98.0f, 116.54f, 146.83f, 174.61f },
                           { 110.0f, 138.59f, 164.81f, 196.0f },
                           { 146.83f, 174.61f, 220.0f, 293.66f } };
    for (int bar = 0; bar < 4; bar++) {
        for (int k = 0; k < 4; k++) {
            float f = chords[bar][k];
            Synth::tone(wave, R, bar * beat * 4, beat * 4.2f, f, f, Synth::SINE, 0.045f, 0.5f, 0.8f, true);
        }
    }
    // A lonely muted-horn phrase in the last bar.
    float horn[] = { 440.0f, 523.25f, 587.33f, 523.25f };
    for (int i = 0; i < 4; i++) {
        Synth::tone(wave, R, (12 + i) * beat, beat * 0.9f, horn[i], horn[i] * 0.995f, Synth::TRIANGLE, 0.09f, 0.06f, 1, true);
    }
    // Rain bed under everything.
    Synth::noise(wave, R, 0, beat * beats, 0.05f, 0.93f, false, 0, 999, true);
}

void AudioManager::load() {
    bool ok = true;
    const char* names[] = { "click", "step", "good", "wrong", "wipe", "star", "siren", "radio", "win", "bust", "type" };
    for (int i = 0; i < COUNT; i++) {
        // A file in assets/audio/sfx replaces the generated sound.
        string path = string("assets/audio/sfx/") + names[i] + ".wav";
        ifstream probe(path);
        if (probe.good() && buffers[i].loadFromFile(path)) {
            continue;
        }
        DynArray<float> wave;
        makeSound(i, wave);
        ok = fill(buffers[i], wave) && ok;
    }
    ifstream musicFile("assets/audio/music/theme.ogg");
    if (!(musicFile.good() && musicBuffer.loadFromFile("assets/audio/music/theme.ogg"))) {
        DynArray<float> wave;
        makeMusic(wave);
        ok = fill(musicBuffer, wave) && ok;
    }
    for (int i = 0; i < VOICES; i++) {
        voices[i] = new sf::Sound(buffers[0]);
    }
    music = new sf::Sound(musicBuffer);
    music->setLooping(true);
    applyMusicVolume();
    ready = ok;
}

void AudioManager::play(int sound) {
    play(sound, 1);
}

void AudioManager::play(int sound, float pitch) {
    if (!ready || mute || soundLevel == 0 || sound < 0 || sound >= COUNT) {
        return;
    }
    if (recording) {
        Event event;
        event.sound = sound;
        event.pitch = pitch;
        event.volume = soundLevel / 100.0f;
        event.time = recordTime;
        events.push(event);
        return;
    }
    // Round-robin voices so a new sound never cuts off the one just started.
    sf::Sound* voice = voices[nextVoice];
    nextVoice = (nextVoice + 1) % VOICES;
    voice->stop();
    voice->setBuffer(buffers[sound]);
    voice->setPitch(pitch);
    voice->setVolume((float)soundLevel);
    voice->play();
}

void AudioManager::startMusic() {
    if (recording) {
        if (musicStart < 0) {
            musicStart = recordTime;
        }
        return;
    }
    if (music != nullptr && music->getStatus() != sf::Sound::Status::Playing) {
        music->play();
    }
}

void AudioManager::setMusicDuck(bool on) {
    ducked = on;
    applyMusicVolume();
}

float AudioManager::musicGain() const {
    float level = (float)musicLevel;
    if (ducked) {
        level *= 0.45f;
    }
    if (mute) {
        level = 0;
    }
    return level;
}

void AudioManager::applyMusicVolume() {
    if (recording) {
        Event event;
        event.sound = -1;
        event.pitch = 1;
        event.volume = musicGain() / 100.0f;
        event.time = recordTime;
        events.push(event);
        return;
    }
    if (music == nullptr) {
        return;
    }
    music->setVolume(musicGain());
}

void AudioManager::setMusicVolume(int level) {
    if (level < 0) level = 0;
    if (level > 100) level = 100;
    musicLevel = level;
    applyMusicVolume();
}

void AudioManager::setSoundVolume(int level) {
    if (level < 0) level = 0;
    if (level > 100) level = 100;
    soundLevel = level;
}

void AudioManager::setMuted(bool on) {
    mute = on;
    applyMusicVolume();
}

void AudioManager::loadSettings(const string& path) {
    ifstream file(path);
    int musicValue = 0;
    int soundValue = 0;
    int muteValue = 0;
    if (file >> musicValue >> soundValue >> muteValue) {
        setMusicVolume(musicValue);
        setSoundVolume(soundValue);
        setMuted(muteValue == 1);
    }
}

void AudioManager::saveSettings(const string& path) const {
    ofstream file(path);
    int muteValue = 0;
    if (mute) {
        muteValue = 1;
    }
    file << musicLevel << " " << soundLevel << " " << muteValue << "\n";
}

int AudioManager::sampleCount() const {
    return samples;
}

void AudioManager::startRecording() {
    if (music != nullptr) {
        music->stop();
    }
    recording = true;
    recordTime = 0;
    musicStart = -1;
    events.clear();
    applyMusicVolume();
}

// Adds one sound into 'out' from sample 'first', resampled for its pitch (linear interpolation).
void AudioManager::addSamples(DynArray<float>& out, const sf::SoundBuffer& buffer, int first, float pitch, float volume) const {
    const int16_t* data = buffer.getSamples();
    int channels = (int)buffer.getChannelCount();
    int frames = (int)(buffer.getSampleCount() / channels);
    if (frames < 2) {
        return;
    }
    // A replacement file may use another sample rate; fold that into the step.
    float step = pitch * buffer.getSampleRate() / RATE;
    float pos = 0;
    int i = first;
    while (i < out.size() && pos < frames - 1) {
        if (i >= 0) {
            int a = (int)pos;
            float f = pos - a;
            float value = data[a * channels] * (1 - f) + data[(a + 1) * channels] * f;
            out[i] += value / 32768.0f * volume;
        }
        pos += step;
        i++;
    }
}

bool AudioManager::writeRecording(const string& path, float seconds) const {
    int total = (int)(seconds * RATE);
    DynArray<float> out;
    out.resize(total, 0.0f);

    // Music: the loop repeats from musicStart; its gain follows the logged changes, smoothed
    // over about 50 ms so a duck never clicks.
    if (musicStart >= 0) {
        const int16_t* data = musicBuffer.getSamples();
        int channels = (int)musicBuffer.getChannelCount();
        int frames = (int)(musicBuffer.getSampleCount() / channels);
        float target = 0;
        float gain = 0;
        int next = 0;
        int begin = (int)(musicStart * RATE);
        for (int i = 0; i < total && frames > 0; i++) {
            while (next < events.size() && events[next].time * RATE <= i) {
                if (events[next].sound == -1) {
                    target = events[next].volume;
                }
                next++;
            }
            gain += (target - gain) * 0.001f;
            if (i >= begin) {
                int at = (int)((long long)(i - begin) * musicBuffer.getSampleRate() / RATE % frames);
                out[i] += data[at * channels] / 32768.0f * gain;
            }
        }
    }
    for (int k = 0; k < events.size(); k++) {
        if (events[k].sound >= 0) {
            addSamples(out, buffers[events[k].sound], (int)(events[k].time * RATE), events[k].pitch, events[k].volume);
        }
    }

    // Scale down only if the mix would clip.
    float peak = 0;
    for (int i = 0; i < total; i++) {
        if (fabs(out[i]) > peak) {
            peak = fabs(out[i]);
        }
    }
    float scale = 1;
    if (peak > 0.95f) {
        scale = 0.95f / peak;
    }

    ofstream file(path, ios::binary);
    if (!file) {
        return false;
    }
    // 16-bit mono PCM WAV header.
    int dataBytes = total * 2;
    int header[] = { 0x46464952, 36 + dataBytes, 0x45564157, 0x20746d66, 16 };
    file.write((const char*)header, sizeof(header));
    int16_t format[] = { 1, 1 };
    file.write((const char*)format, sizeof(format));
    int rates[] = { RATE, RATE * 2 };
    file.write((const char*)rates, sizeof(rates));
    int16_t layout[] = { 2, 16 };
    file.write((const char*)layout, sizeof(layout));
    int dataHeader[] = { 0x61746164, dataBytes };
    file.write((const char*)dataHeader, sizeof(dataHeader));
    for (int i = 0; i < total; i++) {
        int16_t value = (int16_t)(out[i] * scale * 32767);
        file.write((const char*)&value, 2);
    }
    return (bool)file;
}
