#include <iostream>

#include <fstream>
#include <sstream>
#include <cmath>
#include <bitset>

#include "game.hpp"
#include "components.hpp"
#include "../include/events.hpp"

#include "system.hpp"
#include "keyboard.hpp"
#include "mouse.hpp"
#include "ui.hpp"
#include "audio.hpp"
#include "graphics.hpp"

void Cascade::Game::Run()
{
  // Initialize SDL
  SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
  m_base_path = SDL_GetBasePath();

  // Initialize SLD_ttf
  TTF_Init();

  AddSystem<Mouse>("mouse", -100);
  AddSystem<Keyboard>("keyboard", -99);
  AddSystem<UI>("ui", -98);
  
  AddSystem<Events>("events", 99998);
  AddSystem<Audio>("audio", 99999);
  AddSystem<Graphics>("graphics", 100000);

  while (Continue())
  {
    StartFrame();
    EndFrame();
  }
}

void Cascade::Game::Quit()
{
  m_continue = false;
  DestroyAllEntities();
  SDL_Quit();
}

entt::entity Cascade::Game::CreateEntity()
{
  return m_entt_registry.create();
}

void Cascade::Game::DestroyEntity(entt::entity entity)
{
  m_entt_registry.destroy(entity);
}

void Cascade::Game::DestroyAllEntities()
{
  m_entt_registry.clear();
}

void Cascade::Game::StartFrame()
{
  // Load scenes if needed
  if (m_scene_loading_needed)
  {
    for (const auto &pair : m_active_scenes)
    {
      // if scene not loaded, load it
      if (!pair.second)
      {
        GetScene<Scene>(pair.first)->Load();
      }
    }

    m_scene_loading_needed = false;
  }

  m_frame_start_ticks = SDL_GetTicks();
  SDL_RenderClear(GetSystem<Graphics>("graphics")->GetRenderer());
}

void Cascade::Game::EndFrame()
{
  if (!m_continue)
  {
    return;
  }

  // Update all systems
  for (const auto& system_name : m_system_update_order)
  {
    m_systems[system_name]->Update();
  }

  // End scenes
  if (m_scene_ending_needed)
  {
    for (const auto &pair : m_active_scenes)
    {
      if (m_scenes[pair.first]->m_end_scene)
      {
        RemoveActiveScene(pair.first);
      }
    }

    m_scene_ending_needed = false;
  }

  m_frame_end_ticks = SDL_GetTicks();
  EnforceFPS();
}

void Cascade::Game::EnforceFPS()
{
  float elapsed_time = (m_frame_end_ticks - m_frame_start_ticks) / 1000.f;

  if (elapsed_time < (1.0 / m_fps))
  {
    SDL_Delay((1.0 / m_fps) - elapsed_time);
    elapsed_time = 1.0 / m_fps;
  }
}

void Cascade::Game::AddActiveScene(std::string scene_name)
{
  // Enforce scene can only be added once
  if (m_active_scenes.find(scene_name) != m_active_scenes.end())
  {
    std::cerr << "Cannot add same scene to active scenes more than once!\n";
    exit(1);
  }

  // Add scene
  m_active_scenes[scene_name] = false;

  // Tell game we have a new scene to load
  m_scene_loading_needed = true;
}

void Cascade::Game::RemoveActiveScene(std::string scene_name)
{
  GetScene<Scene>(scene_name)->Cleanup();
  GetScene<Scene>(scene_name)->m_end_scene = false;
  m_active_scenes.erase(scene_name);
}