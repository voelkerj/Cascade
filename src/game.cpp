#include "../include/game.hpp"
#include "../include/mouse.hpp"
#include "../include/keyboard.hpp"
#include "../include/ui.hpp"
#include "../include/physics.hpp"
#include "../include/events.hpp"
#include "../include/audio.hpp"
#include "../include/graphics.hpp"

Cascade::Game::Game()
{
  SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
  m_base_path = SDL_GetBasePath();
  TTF_Init();

  // Load events first since other systems use it
  AddSystem<Events>(101);
  
  // First Systems to run
  AddSystem<Mouse>(-100);
  AddSystem<Keyboard>(-99);
  AddSystem<UI>(-98);
  AddSystem<Physics>(-97);

  // Gap for user systems
  
  // Last systems to run
  AddSystem<Audio>(102);
  AddSystem<Graphics>(103);
}

void Cascade::Game::Run()
{ 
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
  
  SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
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