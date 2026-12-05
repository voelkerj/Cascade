#include "../include/audio.hpp"

void Cascade::Audio::Load()
{
  m_audio_device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);

  if (m_audio_device == 0)
  {
    std::cerr << "Unable to open audio device: " << SDL_GetError();
    exit(1);
  }
}

void Cascade::Audio::Update()
{
  for (auto& pair : m_sounds)
  {
    if (pair.second->play == true)
    {
      // There are 2 types of sounds: single and looping
      if (!pair.second->loop_sound)
      {
        // Single Sound
        // Play the sound once, reset the play value
        SDL_PutAudioStreamData(pair.second->stream, pair.second->wav_data, (int)pair.second->wav_data_length);
        pair.second->play = false;
      } else {
        // Looping Sound
        // If audio stream contains less than the length of this sound, add a copy of it to the stream
        // Do not reset the play value
        if (SDL_GetAudioStreamQueued(pair.second->stream) < (int)pair.second->wav_data_length)
        {
          SDL_PutAudioStreamData(pair.second->stream, pair.second->wav_data, (int)pair.second->wav_data_length);
        }
      }
    }
  }
}

void Cascade::Audio::Cleanup()
{
  SDL_CloseAudioDevice(m_audio_device);
  for (auto& pair : m_sounds)
  {
    if (pair.second->stream)
    {
      SDL_DestroyAudioStream(pair.second->stream);
    }

    SDL_free(pair.second->wav_data);
  }
}

void Cascade::Audio::LoadSound(std::string sound_name, std::string sound_path)
{
  std::unique_ptr<Cascade::Sound> sound = std::make_unique<Sound>();

  SDL_AudioSpec spec;

  if(!SDL_LoadWAV(sound_path.c_str(), &spec, &sound->wav_data, &sound->wav_data_length))
  {
    std::cerr << "Unable to load .wav file: " << SDL_GetError();
    exit(1);
  }

  sound->stream = SDL_CreateAudioStream(&spec, NULL);
  SDL_BindAudioStream(m_audio_device, sound->stream);

  m_sounds[sound_name] = std::move(sound);
}

void Cascade::Audio::PlaySound(std::string sound_name, bool loop_sound)
{
  m_sounds[sound_name]->play = true;
  m_sounds[sound_name]->loop_sound = loop_sound;
}

void Cascade::Audio::SetFrequencyRatio(std::string sound_name, float ratio)
{
  if (ratio < 0.01 || ratio > 100)
  {
    std::cerr << sound_name << ": Sound frequency ratio must be between 0.1 and 100\n";
    exit(1);
  }

  SDL_SetAudioStreamFrequencyRatio(m_sounds[sound_name]->stream, ratio);
}

bool Cascade::Audio::IsSoundPlaying(std::string sound_name) 
{
  if (SDL_GetAudioStreamAvailable(m_sounds[sound_name]->stream) > 0)
  {
    return true;
  }
  return false;
}

void Cascade::Audio::StopSound(std::string sound_name)
{
  SDL_ClearAudioStream(m_sounds[sound_name]->stream);
  m_sounds[sound_name]->play = false;
}

void Cascade::Audio::StopAllSounds()
{
  for (auto& pair : m_sounds)
  {
    StopSound(pair.first);
  }
}