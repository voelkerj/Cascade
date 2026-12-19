#ifndef CASCADE_GAME_H
#define CASCADE_GAME_H

#include <iostream>
#include <typeindex>

#include "scene.hpp"
#include "system.hpp"

#include "../external/entt/entt.hpp"
#include "../external/SDL/include/SDL3/SDL.h"
#include "../external/SDL_ttf/include/SDL3_ttf/SDL_ttf.h"

namespace Cascade
{
  class Game
  {
  public:
    Game();
    ~Game() {};

    void Run();
    void Quit();
    bool Continue(){return m_continue;};

    void StartFrame();
    void EndFrame();

    entt::entity CreateEntity();
    void DestroyEntity(entt::entity entity);
    void DestroyAllEntities();

    void AddActiveScene(std::string scene_name);
    void RemoveActiveScene(std::string scene_name);
    void SceneEnd() {m_scene_ending_needed = true;};

    entt::registry& GetRegistry(){return m_entt_registry;};
    std::string GetBasePath() { return m_base_path; };

    void SetFPS(int fps) {m_fps = fps; };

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
      if (EntityHasComponent<T>(entity))
      {
        return m_entt_registry.get<T>(entity);
      }

      std::cerr << "Entity does not have " << typeid(T).name() << "\n";
      exit(1);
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
    T *GetSystem()
    {
      if (!m_systems.contains(typeid(T)))
      {
        std::cerr << typeid(T).name() << " is not a currently registered system\n";
        exit(1);
      }

      return dynamic_cast<T *>(m_systems[typeid(T)].get());
    }

    struct CompareSystemPriority {
      Game& m_game;
      bool operator()(const std::type_index& a, const std::type_index& b) const {
        return m_game.m_systems.at(a)->m_priority < m_game.m_systems.at(b)->m_priority;
      }
    };

    template <typename T, typename... Args>
    void AddSystem(int priority, Args... args)
    {
      if (!std::is_base_of<System, T>::value)
      {
        std::cerr << typeid(T).name() << " must derive from System class.\n";
        exit(1);
      }

      if (m_systems.contains(typeid(T)))
      {
        std::cerr << "Only one instance of " << typeid(T).name() << " system allowed\n";
        exit(1);
      }

      auto new_system = m_systems.emplace(typeid(T), std::make_unique<T>(*this, std::forward<Args>(args)...));
      m_systems[typeid(T)]->m_priority = priority;

      m_system_update_order.push_back(typeid(T));
      std::sort(m_system_update_order.begin(), m_system_update_order.end(), CompareSystemPriority{*this});

      new_system.first->second->Load(); // Call the system's load function
    }

    template <typename T>
    void RemoveSystem()
    {
      if (!std::is_base_of<System, T>::value)
      {
        std::cerr << typeid(T).name() << " must derive from System class.\n";
        exit(1);
      }

      if (!m_systems.contains(typeid(T)))
      {
        std::cerr << typeid(T).name() << " is not a currently registered system\n";
        exit(1);
      }

      // Call system's cleanup function
      T* system = GetSystem<T>();
      system->Cleanup();

      // Erase from map
      m_systems.erase(typeid(T));

      // Erase from update order
      m_system_update_order.erase(std::remove(m_system_update_order.begin(), m_system_update_order.end(), typeid(T)), m_system_update_order.end());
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
        
  private:
    // Flow Control
    bool m_continue{true}; // true = continue running game, false = end game

    // ECS
    entt::registry m_entt_registry;
    std::unordered_map<std::type_index, std::unique_ptr<Cascade::System>> m_systems;
    std::vector<std::type_index> m_system_update_order;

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