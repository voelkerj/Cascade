#ifndef CASCADE_AUDIO_HPP
#define CASCADE_AUDIO_HPP

#include "system.hpp"

namespace Cascade
{
  struct Sound
  {
    Uint8 *wav_data;
    Uint32 wav_data_length;
    SDL_AudioStream *stream;
    bool loop_sound;
    bool play{false}; // if true, schedule this sound to be played
  };

  class Audio : public System
  {
  public:
    using System::System;

    void Load() override;
    void Update() override;
    void Cleanup() override;

    void LoadSound(std::string sound_name, std::string sound_path);
    void PlaySound(std::string sound_name, bool loop_sound);
    void SetFrequencyRatio(std::string sound_name, float ratio);
    bool IsSoundPlaying(std::string sound_name);
    void StopSound(std::string sound_name);
    void StopAllSounds();

  private:
    SDL_AudioDeviceID m_audio_device;
    std::map<std::string, std::unique_ptr<Sound>> m_sounds;
  };
}

#endif