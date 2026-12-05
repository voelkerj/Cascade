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

void Cascade::Game::UpdateCollider(entt::entity entity)
{
  // Make sure this entity has a collider
  if (auto collider = m_entt_registry.try_get<NonRotatingCollider>(entity))
  {
    // Make sure this entity has a state
    if (auto state = m_entt_registry.try_get<State>(entity))
    {
      collider->X = state->X;
      collider->Y = state->Y;
    } else {
      std::cerr << "Requested entity does not have a state!\n";
      exit(1);
    }
  } else {
    std::cerr << "Requested entity does not have a collider!\n";
    exit(1);
  }
}

std::bitset<4> Cascade::Game::GetAABBCollisions(entt::entity entity_1)
{  
  std::bitset<4> return_value{0000};
  // Make sure this entity has a collider
  if (auto collider_1 = m_entt_registry.try_get<NonRotatingCollider>(entity_1))
  {
    UpdateCollider(entity_1);

    auto view = m_entt_registry.view<NonRotatingCollider>();

    for (auto [entity_2, collider_2] : view.each())
    {
      if (entity_1 != entity_2)
      {
        if (collider_1->X - collider_1->width / 2  < (collider_2.X + collider_2.width / 2) &&   // C1 left wall is to the left of C2 right wall
            collider_1->X + collider_1->width / 2  > (collider_2.X - collider_2.width / 2) &&   // C1 right wall is to the right of C2 left wall
            collider_1->Y + collider_1->height / 2 > (collider_2.Y - collider_2.height / 2) && // C1 bottom wall is below C2 top wall
            collider_1->Y - collider_1->height / 2 < (collider_2.Y + collider_2.height / 2))   // C1 top wall is above C2 bottom wall
        {
          // Collision detected
          
          // Determine X and Y overlap
          float x_overlap = (collider_1->width / 2 + collider_2.width / 2) - std::abs(collider_1->X - collider_2.X);
          float y_overlap = (collider_1->height / 2 + collider_2.height / 2) - std::abs(collider_1->Y - collider_2.Y);

          State& state_1 = m_entt_registry.get<State>(entity_1);

          if (x_overlap < y_overlap)
          {
            // Horizontal Collision
            if (!return_value[0] && collider_1->X > collider_2.X) // West Collision
            {

              return_value[0] = true;
              state_1.X = collider_2.X + collider_2.width / 2 + (collider_1->width / 2);

            } else if (!return_value[1]) { // East Collision

              return_value[1] = true;
              state_1.X = collider_2.X - collider_2.width / 2 - (collider_1->width / 2);

            }
          } else {
            // Vertical Collision
            if (!return_value[2] && collider_1->Y < collider_2.Y) // South Collision
            {

              return_value[2] = true;
              state_1.Y = collider_2.Y - collider_2.height / 2 - (collider_1->height / 2);
              
            } else if (!return_value[3]) { // North Collision

              return_value[3] = true;
              state_1.Y = collider_2.Y + collider_2.height / 2 + (collider_1->height / 2);
              
            }
          }
          UpdateCollider(entity_1);
        }
      }
    }
  } else {
    std::cerr << "Requested entity does not have a collider!\n";
    exit(1);
  }

  return return_value;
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