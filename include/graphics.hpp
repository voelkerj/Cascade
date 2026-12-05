#ifndef CASCADE_GRAPHICS_HPP
#define CASCADE_GRAPHICS_HPP

#include "system.hpp"

namespace Cascade
{
  // Graphics System
  class Graphics : public System
  {
  public:
    using System::System;

    void Load() override;
    void Update() override;
    void Cleanup() override;

    void LoadSpriteSheet(std::string sheet_name, std::string sheet_path);
    void StoreSpriteSheet(std::string sheet_name, SDL_Texture *sprite_sheet);
    void GetSpriteSheetSize(std::string sheet_name, float &width, float &height);
    SDL_Texture *GetSpriteSheet(std::string sheet_name) { return m_sprite_sheets[sheet_name]; };
    void CreateAnimation(std::string animation_name, std::string sheet_name, int update_interval);
    bool AnimationExists(std::string animation_name);
    void AddFrame(std::string animation_name, int x, int y, int w, int h);
    SDL_FRect &GetFrame(std::string animation_name, int frame_idx) { return m_animations[animation_name].frames[frame_idx]; };
    void SetAnimationOffset(std::string animation_name, int dx, int dy);
    void SetLayer(entt::entity entity, int layer);
    void SetDrawColliders(bool draw_colliders);
    void SetViewAngle(float view_angle) { m_view_angle = view_angle; };
    float GetViewAngle() { return m_view_angle; };

    void SetCurrentAnimation(entt::entity entity, std::string animation_name, int end_behavior);
    std::string GetCurrentAnimation(entt::entity entity);

    float GetCameraZoom() { return m_camera.zoom; };
    void SetCameraZoom(float zoom);
    void SetCameraPosition(const std::vector<float> &position);
    std::vector<float> GetCameraPosition();

    int GetScreenWidth();
    int GetScreenHeight();

    // Coordinate Conversions
    std::vector<float> WCS2uWCS(std::vector<float> &pos_WCS);
    std::vector<float> uWCS2WCS(std::vector<float> &pos_uWCS);
    std::vector<float> PCS2WCS(std::vector<float> &pos_PCS);
    std::vector<float> WCS2PCS(std::vector<float> &pos_WCS);
    std::vector<float> PCS2SDL(std::vector<float> &pos_PCS);
    std::vector<float> SDL2PCS(std::vector<float> &pos_SDL);

    void CalculateDestinations();
    void DrawEntities();
    void DrawColliders();
    void UpdateDrawingState(DrawingState &drawing_state);
    void DrawLineWCS(float a[2], float b[2], Cascade::Color color);
    void DrawLineWCS(std::vector<float> a, std::vector<float> b, Cascade::Color color);
    void DrawCircleWCS(const std::vector<float> center, const float radius, Cascade::Color color);

    void UpdateUIAnimations();

    void LoadFont(std::string font_name, std::string font_path, float font_size);
    void WriteText(std::string text, std::string font_name, float position[2], Cascade::Color color, int layer);

    SDL_Renderer *GetRenderer() { return m_renderer; };
    SDL_Window *GetWindow() { return m_window; };

  private:
    SDL_Window *m_window;
    SDL_Renderer *m_renderer;
    Camera m_camera;
    // float m_scale[2]; // X & Y scale
    std::map<std::string, SDL_Texture *> m_sprite_sheets;
    std::unordered_map<std::string, Animation> m_animations;
    bool m_draw_colliders{false};
    std::map<std::string, std::shared_ptr<TTF_Font>> m_fonts;
    float m_view_angle{0};

    // Line rendering storage
    std::vector<std::vector<float>> line_segment_starts;
    std::vector<std::vector<float>> line_segment_ends;
    std::vector<std::vector<int>> line_segment_colors;
  };
}

#endif