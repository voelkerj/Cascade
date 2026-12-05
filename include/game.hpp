#ifndef CASCADE_GAME_H
#define CASCADE_GAME_H

#include <iostream>
#include <concepts>
#include <bitset>

#include "scene.hpp"

#include "../external/entt/entt.hpp"
#include "../external/SDL/include/SDL3/SDL.h"
#include "../external/SDL_ttf/include/SDL3_ttf/SDL_ttf.h"

namespace Cascade
{
  class Game
  {
  public:
    Game() {};
    ~Game() {};

    void Run();
    void Quit();
    bool Continue(){return m_continue;};

    entt::entity CreateEntity();
    void DestroyEntity(entt::entity entity);
    void DestroyAllEntities();

    entt::registry& GetRegistry(){return m_entt_registry;};

    template <typename T>
    void AddComponent(entt::entity entity, T component_data)
    {
      m_entt_registry.emplace<T>(entity, component_data);
    }

    template <typename T>
    void RemoveComponent(entt::entity entity)
    {
      m_entt_registry.remove<T>(entity);
    }

    template <typename T>
    T &GetComponent(entt::entity entity)
    {
      return m_entt_registry.get<T>(entity);
    }

    template <typename T>
    bool EntityHasComponent(entt::entity entity)
    {
      if (m_entt_registry.all_of<T>(entity))
      {
        return true;
      }
      return false;
    }

    template <typename T>
    T *GetSystem(std::string system_name)
    {
      return dynamic_cast<T *>(m_systems[system_name].get());
    }

    struct CompareSystemPriority {
      Game& m_game;
      bool operator()(const std::string& a, const std::string& b) const {
        return m_game.m_systems[a]->m_priority < m_game.m_systems[b]->m_priority;
      }
    };

    // TODO: Upgrade to use concepts to check base class at compile time
    template <typename T, typename... Args>
    void AddSystem(std::string system_name, int priority, Args... args)
    {
      if (!std::is_base_of<System, T>::value)
      {
        std::cerr << system_name << " must derive from System class.\n";
        exit(1);
      }

      auto new_system = m_systems.emplace(system_name, std::make_unique<T>(*this, std::forward<Args>(args)...));
      m_systems[system_name]->m_priority = priority;

      m_system_update_order.push_back(system_name);
      std::sort(m_system_update_order.begin(), m_system_update_order.end(), CompareSystemPriority{*this});

      new_system.first->second->Load(); // Call the system's load function
    }

    // TODO: Upgrade to use concepts to check base class at compile time
    template <typename T, typename... Args>
    void RemoveSystem(std::string system_name, Args... args)
    {
      if (!std::is_base_of<System, T>::value)
      {
        std::cerr << system_name << " must derive from System class.\n";
        exit(1);
      }

      // Call system's cleanup function
      T* system = GetSystem<T>(system_name);
      system->Cleanup();

      // Erase from map
      m_systems.erase(system_name);
    }

    template <typename T, typename... Args>
    void AddScene(std::string scene_name, Args... args)
    {
      if (!std::is_base_of<Scene, T>::value)
      {
        std::cerr << scene_name << " must derive from Scene class.\n";
        exit(1);
      }

      m_scenes.emplace(scene_name, std::make_unique<T>(*this, std::forward<Args>(args)...));
    }

    template <typename T>
    T *GetScene(std::string scene_name)
    {
      return dynamic_cast<T *>(m_scenes[scene_name].get());
    }

    std::vector<std::vector<int>> ReadTileFile(std::string tile_file);
    std::string ExtractTileLayerName(const std::string tile_file);
    void LoadTileLayer(std::string tile_file, int tile_size, std::string sprite_sheet_name, int drawing_layer);
    void LoadHexTileLayer(std::string tile_file, int tile_size, std::string sprite_sheet_name, int drawing_layer);
    void SetColliderTiles(std::string tile_file, int tile_width, std::vector<int> collider_tiles);
    std::vector<HexMath::Hex> GetObstacleHexes(std::string tile_file, std::vector<int> obstacle_hexes);
    void SortDrawingLayers();
    void SetColor(entt::entity entity, Cascade::Color color);
    void FlipHorizontal(entt::entity entity);
    void FlipVertical(entt::entity entity);
    void ResetFlipHorizontal(entt::entity entity);
    void ResetFlipVertical(entt::entity entity);
    void ResetColor(entt::entity entity);
    
    void SetHoverAnimation(entt::entity button, std::string animation_name);
    void SetClickAnimation(entt::entity button, std::string animation_name);

    void UpdateCollider(entt::entity entity);
    std::bitset<4> GetAABBCollisions(entt::entity entity_1);

    void StartFrame();
    void EndFrame();

    void AddActiveScene(std::string scene_name);
    void RemoveActiveScene(std::string scene_name);
    void SceneEnd() {m_scene_ending_needed = true;};

    std::string GetBasePath() { return m_base_path; };

    void SetFPS(int fps) {m_fps = fps; };

  private:
    // Flow Control
    bool m_continue{true}; // true = continue running game, false = end game

    // ECS
    entt::registry m_entt_registry;
    std::map<std::string, std::unique_ptr<System>> m_systems;
    std::vector<std::string> m_system_update_order;

    // SDL Stuff
    std::string m_base_path;

    // Frames
    bool m_first_frame{true};
    int m_fps{60};
    Uint32 m_frame_start_ticks{0};
    Uint32 m_frame_end_ticks{1};
    void EnforceFPS();

    // Scenes
    std::map<std::string, std::unique_ptr<Scene>> m_scenes; // don't access directly, use GetScene()
    std::map<std::string, bool> m_active_scenes; // bool is false until scene is loaded
    bool m_scene_loading_needed{false};
    bool m_scene_ending_needed{false};
  };
}

#endif