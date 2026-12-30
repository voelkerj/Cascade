#ifndef CASCADE_GRAPHICS_HPP
#define CASCADE_GRAPHICS_HPP

#include "system.hpp"

namespace Cascade
{
  struct Camera
  {
    // Unrotated World Coordinates X & Y of Camera's origin point (center of screen)
    std::vector<float> pos_uWCS{0, 0};
    float zoom{1}; // Camera zoom factor. Ratio of pixels per world unit.
  };

  struct Animation
  {
    int update_interval; // milliseconds
    std::vector<SDL_FRect> frames;
    std::string sprite_sheet;
    int offset[2]{0, 0};
  };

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

    void SetHoverAnimation(entt::entity button, std::string animation_name);
    void SetClickAnimation(entt::entity button, std::string animation_name);

    float GetCameraZoom() { return m_camera.zoom; };
    void SetCameraZoom(float zoom);
    void SetCameraPosition(const std::vector<float> &position);
    std::vector<float> GetCameraPosition();

    int GetScreenWidth();
    int GetScreenHeight();

    void SortDrawingLayers();

    void SetColor(entt::entity entity, Cascade::Color color);
    Cascade::Color GetColor(entt::entity entity);
    void ResetColor(entt::entity entity);

    void FlipHorizontal(entt::entity entity);
    void FlipVertical(entt::entity entity);
    void ResetFlipHorizontal(entt::entity entity);
    void ResetFlipVertical(entt::entity entity);
    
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
    entt::entity WriteText(std::string text, std::string font_name, float position[2], bool use_WCS, Cascade::Color color, int layer);

    std::vector<std::vector<int>> ReadTileFile(std::string tile_file);
    std::string ExtractTileLayerName(const std::string tile_file);
    void LoadTileLayer(std::string tile_file, int tile_size, std::string sprite_sheet_name, int drawing_layer);
    void LoadHexTileLayer(std::string tile_file, int tile_size, std::string sprite_sheet_name, int drawing_layer);
    void SetColliderTiles(std::string tile_file, int tile_width, std::vector<int> collider_tiles);

  private:
    SDL_Window *m_window;
    SDL_Renderer *m_renderer;
    Camera m_camera;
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