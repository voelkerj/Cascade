#include <numbers>
#include <cmath>
#include "../include/graphics.hpp"
#include "../include/game.hpp"
#include "../include/hexmath.hpp"

#include <fstream>

void Cascade::Graphics::Load()
{
  // Initialize Window
  m_window = SDL_CreateWindow("Cascade", 0, 0, SDL_WINDOW_FULLSCREEN);
  if (m_window == nullptr)
  {
    std::cerr << SDL_GetError() << std::endl;
    exit(1);
  }
  
  // Initialize Renderer
  m_renderer = SDL_CreateRenderer(m_window, NULL);
  if (m_renderer == nullptr)
  {
    std::cerr << SDL_GetError() << std::endl;
    exit(1);
  }

  SDL_SetRenderDrawColor(m_renderer, 0x01, 0x06, 0x0d, 0xFF);
}

void Cascade::Graphics::Cleanup()
{
  SDL_DestroyWindow(m_window);
}

void Cascade::Graphics::Update()
{
  // Update all drawing states
  // this MUST happen before calling CalculateDestinations()
  auto view = m_game.GetRegistry().view<DrawingState>();
  for (auto [entity, drawing_state] : view.each())
  {
    UpdateDrawingState(drawing_state);
  }

  UpdateUIAnimations();
  CalculateDestinations();
  DrawEntities();
  
  if (m_draw_colliders)
  {
    DrawColliders();
  }

  for (int line_idx = 0; line_idx < line_segment_starts.size(); line_idx++)
  {
    SDL_SetRenderDrawColor(m_renderer, line_segment_colors[line_idx][0], line_segment_colors[line_idx][1], line_segment_colors[line_idx][2], line_segment_colors[line_idx][3]);
    SDL_RenderLine(m_renderer, line_segment_starts[line_idx][0], line_segment_starts[line_idx][1], line_segment_ends[line_idx][0], line_segment_ends[line_idx][1]);
  }

  line_segment_starts.clear();
  line_segment_ends.clear();
  line_segment_colors.clear();

  SDL_SetRenderDrawColor(m_renderer, 0x01, 0x06, 0x0d, 0xFF);
  SDL_RenderPresent(m_renderer);
}

void Cascade::Graphics::LoadSpriteSheet(std::string sheet_name, std::string sheet_path)
{
  SDL_Texture *sprite_sheet = IMG_LoadTexture(m_renderer, sheet_path.c_str());

  // Skip if we've already loaded this sheet
  if (m_sprite_sheets.find(sheet_name) != m_sprite_sheets.end())
  {
    return;
  }

  // Invalid sheet
  if (!sprite_sheet)
  {
    std::cerr << "Failed to load file " << sheet_path << "\n";
    std::cerr << SDL_GetError() << std::endl;
    exit(1);    
  }

  StoreSpriteSheet(sheet_name, sprite_sheet);
}

void Cascade::Graphics::StoreSpriteSheet(std::string sheet_name, SDL_Texture *sprite_sheet)
{
  SDL_SetTextureScaleMode(sprite_sheet, SDL_SCALEMODE_NEAREST); // use nearest pixel scaling
  SDL_SetTextureBlendMode(sprite_sheet, SDL_BLENDMODE_BLEND);
  m_sprite_sheets.emplace(sheet_name, sprite_sheet);
}

void Cascade::Graphics::GetSpriteSheetSize(std::string sheet_name, float &width, float &height)
{
  SDL_GetTextureSize(m_sprite_sheets[sheet_name], &width, &height);
}

void Cascade::Graphics::CreateAnimation(std::string animation_name, std::string sheet_name, int update_interval)
{
  Animation new_animation;
  new_animation.sprite_sheet = sheet_name;
  new_animation.update_interval = update_interval;

  m_animations.emplace(animation_name, new_animation);
}

bool Cascade::Graphics::AnimationExists(std::string animation_name)
{
  if (m_animations.find(animation_name) == m_animations.end())
  {
    return false;
  }

  return true;
}

void Cascade::Graphics::AddFrame(std::string animation_name, int x, int y, int w, int h)
{
  SDL_FRect frame;
  frame.x = x;
  frame.y = y;
  frame.w = w;
  frame.h = h;

  m_animations[animation_name].frames.push_back(frame);
}

void Cascade::Graphics::SetAnimationOffset(std::string animation_name, int dx, int dy)
{
  m_animations[animation_name].offset[0] = dx;
  m_animations[animation_name].offset[1] = dy;
}

void Cascade::Graphics::SetLayer(entt::entity entity, int layer)
{
  if (auto drawing_state = m_game.GetRegistry().try_get<DrawingState>(entity))
  {
    drawing_state->layer = layer;
    return;
  }
}

void Cascade::Graphics::SetDrawColliders(bool draw_colliders)
{
  m_draw_colliders = draw_colliders;
}

void Cascade::Graphics::SetCurrentAnimation(entt::entity entity, std::string animation_name, int end_behavior)
{
  // First check if this is a valid animation name
  if (!AnimationExists(animation_name))
  {
    std::cerr << animation_name << " is not a valid animation!\n";
    exit(1);
  }

  if (auto drawing_state = m_game.GetRegistry().try_get<DrawingState>(entity))
  {
    drawing_state->animation_name = animation_name;

    drawing_state->current_animation_end_behavior = end_behavior;

    drawing_state->frame_idx = 0;

    // Reset prev_update_ticks so a run-once animation starts its update interval from this
    // trigger (instead of counting from a stale timestamp)
    if (end_behavior == 1)
    {
      drawing_state->prev_update_ticks = SDL_GetTicks();
    }

    return;
  }

  if (end_behavior == 1)
  {
    std::cerr << "Cannot set animation to run once if it has no previous animation!\n";
    exit(1);
  }

  DrawingState new_drawing_state;
  new_drawing_state.animation_name = animation_name;
  new_drawing_state.default_animation_name = animation_name;

  m_game.GetRegistry().emplace<DrawingState>(entity, new_drawing_state);
}

std::string Cascade::Graphics::GetCurrentAnimation(entt::entity entity)
{
  if (auto drawing_state = m_game.GetRegistry().try_get<DrawingState>(entity))
  {
    return drawing_state->animation_name;
  }

  return "";
}

void Cascade::Graphics::SetCameraZoom(float zoom)
{
  if (zoom > 0)
  {
    m_camera.zoom = zoom;
  }
}

void Cascade::Graphics::SetCameraPosition(const std::vector<float> &position)
{
  m_camera.pos_uWCS = position;
}

std::vector<float> Cascade::Graphics::GetCameraPosition()
{
  return m_camera.pos_uWCS;
}

int Cascade::Graphics::GetScreenWidth()
{
  int screen_width, screen_height;
  SDL_GetCurrentRenderOutputSize(m_renderer, &screen_width, &screen_height);
  return screen_width;
}

int Cascade::Graphics::GetScreenHeight()
{
  int screen_width, screen_height;
  SDL_GetCurrentRenderOutputSize(m_renderer, &screen_width, &screen_height);
  return screen_height;
}

void Cascade::Graphics::SortDrawingLayers()
{
  // Sort registry by layer
  // Higher layers are drawn first. Lower layers will be drawn on top of higher ones.
  m_game.GetRegistry().sort<DrawingState>([](const DrawingState &a, const DrawingState &b)
                                     { return a.layer > b.layer; });
}

void Cascade::Graphics::SetColor(entt::entity entity, Cascade::Color color)
{
  Cascade::DrawingState& drawing_state = m_game.GetRegistry().get<Cascade::DrawingState>(entity);
  drawing_state.enable_tint = true;
  drawing_state.color = color;
}

void Cascade::Graphics::FlipHorizontal(entt::entity entity)
{
  Cascade::DrawingState& drawing_state = m_game.GetRegistry().get<Cascade::DrawingState>(entity);
  if (drawing_state.flip == SDL_FLIP_NONE)
    drawing_state.flip = SDL_FLIP_HORIZONTAL;
  if (drawing_state.flip == SDL_FLIP_VERTICAL)
    drawing_state.flip = SDL_FLIP_HORIZONTAL_AND_VERTICAL;
}

void Cascade::Graphics::FlipVertical(entt::entity entity)
{
  Cascade::DrawingState& drawing_state = m_game.GetRegistry().get<Cascade::DrawingState>(entity);
  if (drawing_state.flip == SDL_FLIP_NONE)
    drawing_state.flip = SDL_FLIP_VERTICAL;
  if (drawing_state.flip == SDL_FLIP_HORIZONTAL)
    drawing_state.flip = SDL_FLIP_HORIZONTAL_AND_VERTICAL;
}

void Cascade::Graphics::ResetFlipHorizontal(entt::entity entity)
{
  Cascade::DrawingState& drawing_state = m_game.GetRegistry().get<Cascade::DrawingState>(entity);
  if (drawing_state.flip == SDL_FLIP_HORIZONTAL)
    drawing_state.flip = SDL_FLIP_NONE;
  if (drawing_state.flip == SDL_FLIP_HORIZONTAL_AND_VERTICAL)
    drawing_state.flip = SDL_FLIP_VERTICAL;
}

void Cascade::Graphics::ResetFlipVertical(entt::entity entity)
{
  Cascade::DrawingState& drawing_state = m_game.GetRegistry().get<Cascade::DrawingState>(entity);
  if (drawing_state.flip == SDL_FLIP_VERTICAL)
    drawing_state.flip = SDL_FLIP_NONE;
  if (drawing_state.flip == SDL_FLIP_HORIZONTAL_AND_VERTICAL)
    drawing_state.flip = SDL_FLIP_HORIZONTAL;
}

void Cascade::Graphics::ResetColor(entt::entity entity)
{
  Cascade::DrawingState& drawing_state = m_game.GetRegistry().get<Cascade::DrawingState>(entity);
  drawing_state.enable_tint = false;
}

// World Coordinate System (WCS)
// Units are "world units" (arbitrary)
// Rotated about x-axis by view angle

// Unrotated WCS
// Same as WCS, but not rotated about x-axis by view angle
// Ratio of pixels to unrotated world units is camera zoom
// Camera position is unrotated WCS

// Pixel Coordinate System (PCS)
// Origin is center of screen
// x is positive right
// y is positive up

// SDL Coordinate System
// Origin is top-left of screen
// x is positive right
// y is positive down

std::vector<float> Cascade::Graphics::WCS2uWCS(std::vector<float> &pos_WCS)
{
  return {pos_WCS[0],
          pos_WCS[1] * (float)cos(GetViewAngle() * (std::numbers::pi / 180.0))};
}

std::vector<float> Cascade::Graphics::uWCS2WCS(std::vector<float> &pos_uWCS)
{
  return {pos_uWCS[0],
          pos_uWCS[1] / (float)cos(GetViewAngle() * (std::numbers::pi / 180.0))};
}

std::vector<float> Cascade::Graphics::PCS2WCS(std::vector<float> &pos_PCS)
{
  std::vector<float> pos_uWCS = {pos_PCS[0] / m_camera.zoom + m_camera.pos_uWCS[0],
                                 pos_PCS[1] / m_camera.zoom + m_camera.pos_uWCS[1]};

  return uWCS2WCS(pos_uWCS);
}

std::vector<float> Cascade::Graphics::WCS2PCS(std::vector<float> &pos_WCS)
{
  std::vector<float> pos_uWCS = WCS2uWCS(pos_WCS);

  return {(pos_uWCS[0] - m_camera.pos_uWCS[0]) * m_camera.zoom,
          (pos_uWCS[1] - m_camera.pos_uWCS[1]) * m_camera.zoom};
}

std::vector<float> Cascade::Graphics::PCS2SDL(std::vector<float> &pos_PCS)
{
  return {GetScreenWidth() / 2 + pos_PCS[0],
          GetScreenHeight() / 2 - pos_PCS[1]};
}

std::vector<float> Cascade::Graphics::SDL2PCS(std::vector<float> &pos_SDL)
{
  return {pos_SDL[0] - GetScreenWidth() / 2,
          GetScreenHeight() / 2 - pos_SDL[1]};
}

void Cascade::Graphics::CalculateDestinations()
{
  SDL_FRect clipping_rect;
  std::vector<float> point_WCS;
  std::vector<float> point_PCS;
  std::vector<float> point_SDL;

  // World Entities
  auto view = m_game.GetRegistry().view<DrawingState, const State>();

  for (auto [entity, drawing_state, state] : view.each())
  {
    // Get clipping rectangle based on frame index
    clipping_rect = m_animations[drawing_state.animation_name].frames[drawing_state.frame_idx];

    point_WCS = {state.X, state.Y};
    point_PCS = WCS2PCS(point_WCS);
    point_SDL = PCS2SDL(point_PCS);
    
    point_SDL[0] = point_SDL[0] - (clipping_rect.w / 2) * m_camera.zoom * state.ScaleX;
    point_SDL[1] = point_SDL[1] - (clipping_rect.h / 2) * m_camera.zoom * state.ScaleY;

    drawing_state.destination_rect.x = point_SDL[0];
    drawing_state.destination_rect.y = point_SDL[1];
    drawing_state.destination_rect.w = clipping_rect.w * state.ScaleX * m_camera.zoom;
    drawing_state.destination_rect.h = clipping_rect.h * state.ScaleY * m_camera.zoom;

    // if entity is a tiltable
    if (m_game.GetRegistry().all_of<Tiltable>(entity))
    {
      // Adjust Y coordinate by half on required compression
      drawing_state.destination_rect.y += (drawing_state.destination_rect.h - drawing_state.destination_rect.h * (float)cos(m_view_angle * (std::numbers::pi / 180.0))) / 2;

      // Compress height
      drawing_state.destination_rect.h *= cos(m_view_angle * (std::numbers::pi / 180.0));
    }

    drawing_state.angle = -state.Angle;
  }

  // UI Entities
  auto view2 = m_game.GetRegistry().view<DrawingState, UIElement>();

  for (auto [entity, drawing_state, ui_element] : view2.each())
  {
    // Get clipping rectangle based on frame index
    clipping_rect = m_animations[drawing_state.animation_name].frames[drawing_state.frame_idx]; 

    // Check if we need to change size
    if (ui_element.size[0] == 0)
    {
      ui_element.size[0] = clipping_rect.w;
    }

    if (ui_element.size[1] == 0)
    {
      ui_element.size[0] = clipping_rect.h;
    }

    drawing_state.destination_rect.w = ui_element.size[0];
    drawing_state.destination_rect.h = ui_element.size[1];

    // Get destination rectangle
    if (!ui_element.use_WCS)
    {
      // UI Element Drawing is based on % location on screen
      drawing_state.destination_rect.x = GetScreenWidth() * ui_element.position[0] - drawing_state.destination_rect.w / 2;
      drawing_state.destination_rect.y = GetScreenHeight() * ui_element.position[1] - drawing_state.destination_rect.h / 2;
    } else {
      point_WCS = {ui_element.position[0], ui_element.position[1]};
      point_PCS = WCS2PCS(point_WCS);
      point_SDL = PCS2SDL(point_PCS);
      drawing_state.destination_rect.x = point_SDL[0];
      drawing_state.destination_rect.y = point_SDL[1];
    }

    // If we clicked and the animation is done
    if (!ui_element.click_animation_done && (drawing_state.animation_name == drawing_state.default_animation_name))
    {
      ui_element.click_animation_done = true;
    }

    drawing_state.angle = -ui_element.angle;
  }
}

void Cascade::Graphics::DrawEntities()
{
  SDL_FRect clipping_rect;

  auto view = m_game.GetRegistry().view<DrawingState>();

  for (auto [entity, drawing_state] : view.each())
  {
    clipping_rect = m_animations[drawing_state.animation_name].frames[drawing_state.frame_idx]; 

    if (drawing_state.enable_tint)
    {
      SDL_SetTextureColorMod(m_sprite_sheets[m_animations[drawing_state.animation_name].sprite_sheet], drawing_state.color.GetColor().r, drawing_state.color.GetColor().g, drawing_state.color.GetColor().b);
    }

    SDL_RenderTextureRotated(m_renderer, m_sprite_sheets[m_animations[drawing_state.animation_name].sprite_sheet], &clipping_rect, &drawing_state.destination_rect,
                             drawing_state.angle, NULL, drawing_state.flip);
  }
}

void Cascade::Graphics::DrawColliders()
{
  Cascade::Color color(255, 0, 255, 255);

  auto view = m_game.GetRegistry().view<const NonRotatingCollider, State>();

  for (auto [entity, collider, state] : view.each())
  {
    float top_left[2] {collider.X - collider.width / 2, collider.Y - collider.height / 2};
    float top_right[2]{collider.X + collider.width / 2, collider.Y - collider.height / 2};
    float bot_left[2] {collider.X - collider.width / 2, collider.Y + collider.height / 2};
    float bot_right[2]{collider.X + collider.width / 2, collider.Y + collider.height / 2};

    DrawLineWCS(top_left, top_right, color);
    DrawLineWCS(top_right, bot_right, color);
    DrawLineWCS(bot_right, bot_left, color);
    DrawLineWCS(bot_left, top_left, color);
  }
}

void Cascade::Graphics::UpdateDrawingState(DrawingState &drawing_state)
{
  // Get frame index based on elapsed time
  Uint32 elapsed_ticks = SDL_GetTicks() - drawing_state.prev_update_ticks;
  if (elapsed_ticks >= m_animations[drawing_state.animation_name].update_interval)
  {
    drawing_state.prev_update_ticks = SDL_GetTicks();
    drawing_state.frame_idx++;
  }

  // Don't overrun frame vector
  if (drawing_state.frame_idx >= m_animations[drawing_state.animation_name].frames.size())
  {
    // If we are only running this animation once
    if (drawing_state.current_animation_end_behavior == 1)
    {
      // return to previous animation
      drawing_state.animation_name = drawing_state.default_animation_name;
    }

    drawing_state.frame_idx = 0;
  }
}

void Cascade::Graphics::DrawLineWCS(float a[2], float b[2], Cascade::Color color)
{
  std::vector<float> point_PCS;
  
  std::vector<float> point_WCS{a[0], a[1]};  
  point_PCS = WCS2PCS(point_WCS);
  std::vector<float> start_SDL = PCS2SDL(point_PCS);
  
  point_WCS = {b[0], b[1]};
  point_PCS = WCS2PCS(point_WCS);
  std::vector<float> end_SDL = PCS2SDL(point_PCS);

  line_segment_starts.push_back(start_SDL);
  line_segment_ends.push_back(end_SDL);
  line_segment_colors.push_back({color.GetColor().r, color.GetColor().g, color.GetColor().b, color.GetColor().a});
}

void Cascade::Graphics::DrawLineWCS(std::vector<float> a, std::vector<float> b, Cascade::Color color)
{
  std::vector<float> point_PCS;
  
  point_PCS = WCS2PCS(a);
  std::vector<float> start_SDL = PCS2SDL(point_PCS);
  
  point_PCS = WCS2PCS(b);
  std::vector<float> end_SDL = PCS2SDL(point_PCS);

  line_segment_starts.push_back(start_SDL);
  line_segment_ends.push_back(end_SDL);
  line_segment_colors.push_back({color.GetColor().r, color.GetColor().g, color.GetColor().b, color.GetColor().a});
}

void Cascade::Graphics::DrawCircleWCS(const std::vector<float> center, const float radius, Cascade::Color color)
{
  for (int theta = 0; theta < 360; theta += 10)
  {
    std::vector<float> start{radius * static_cast<float>(cos(theta * (std::numbers::pi / 180))) + center[0], 
                             radius * static_cast<float>(sin(theta * (std::numbers::pi / 180))) + center[1]};

    std::vector<float> end{radius * static_cast<float>(cos((theta - 10) * (std::numbers::pi / 180))) + center[0], 
                           radius * static_cast<float>(sin((theta - 10) * (std::numbers::pi / 180))) + center[1]};

    DrawLineWCS(start, end, color);
  }
}

void Cascade::Graphics::UpdateUIAnimations()
{
  auto view = m_game.GetRegistry().view<UIElement>();

  for (auto [entity, ui_element] : view.each())
  {
    // Check for clicks first so we don't check hover unless we need to
    if ((ui_element.click_type[0] ||
         ui_element.click_type[1] ||
         ui_element.click_type[2]) && !ui_element.click_animation.empty())
    {
      ui_element.hover_animation_triggered = false;
      SetCurrentAnimation(entity, ui_element.click_animation, 1);
      ui_element.click_animation_done = false;
      continue;
    }

    // Hover: Loop the hover animation while the pointer is inside the button
    if (ui_element.click_animation_done && ui_element.hover && !ui_element.hover_animation_triggered && !ui_element.hover_animation.empty())
    {
      SetCurrentAnimation(entity, ui_element.hover_animation, 0);
      ui_element.hover_animation_triggered = true;
    }
    else if (!ui_element.hover)
    {
      // Revert to the default animation when the pointer leaves
      if (ui_element.hover_animation_triggered)
      {
        auto drawing_state = m_game.GetRegistry().try_get<DrawingState>(entity);
        if (drawing_state && !drawing_state->default_animation_name.empty())
        {
          SetCurrentAnimation(entity, drawing_state->default_animation_name, 0);
        }
      }
      ui_element.hover_animation_triggered = false;
    }
  }
}

void Cascade::Graphics::LoadFont(std::string font_name, std::string font_path, float font_size)
{
  std::shared_ptr<TTF_Font> font(TTF_OpenFont(font_path.c_str(), font_size), TTF_CloseFont);

  if (!font)
  {
    std::cerr << "Unable to open font: " << font_path << "\n";
    exit(1);
  }

  m_fonts[font_name] = font;
}

void Cascade::Graphics::WriteText(std::string text, std::string font_name, float position[2], Cascade::Color color, int layer)
{
  SDL_Surface* text_surface = TTF_RenderText_Blended_Wrapped(m_fonts[font_name].get(), text.c_str(), 0, color.GetColor(), 0);

  SDL_Texture* text_texture = SDL_CreateTextureFromSurface(m_renderer, text_surface);

  StoreSpriteSheet(text, text_texture);

  CreateAnimation(text, text, 1);
  AddFrame(text, 0, 0, text_surface->w, text_surface->h);

  Cascade::UIElement text_ui;
  text_ui.position[0] = position[0];
  text_ui.position[1] = position[1];
  text_ui.size[0] = text_surface->w;
  text_ui.size[1] = text_surface->h;

  SDL_DestroySurface(text_surface);

  entt::entity text_entity = m_game.CreateEntity();
  SetCurrentAnimation(text_entity, text, 0);

  m_game.AddComponent(text_entity, text_ui);

  SetLayer(text_entity, layer);
}

std::vector<std::vector<int>> Cascade::Graphics::ReadTileFile(std::string tile_file)
{
  std::vector<std::vector<int>> tiles;

  std::ifstream file;
  file.open(tile_file);

  if (!file.is_open())
  {
    std::cerr << "Unable to open " << tile_file << "!\n";
    exit(1);
  }

  std::string line;
  std::string value_str;
  while (std::getline(file, line))
  {
    std::vector<int> tile_row;

    std::stringstream ss(line);
    while (ss.good())
    {
      // Get tile index
      std::getline(ss, value_str, ',');
      tile_row.push_back(std::stoi(value_str));
    }

    tiles.push_back(tile_row);
  }

  file.close();

  return tiles;
}

std::string Cascade::Graphics::ExtractTileLayerName(const std::string tile_file)
{
  // Extract filename from tile_file path
  // Find the last path separator
  size_t last_slash = tile_file.find_last_of("/\\");
  std::string tile_layer_filename = (last_slash == std::string::npos) ? tile_file : tile_file.substr(last_slash + 1);

  // Remove the file extension
  size_t last_dot = tile_layer_filename.rfind('.');
  if (last_dot != std::string::npos) {
    tile_layer_filename = tile_layer_filename.substr(0, last_dot);
  }

  return tile_layer_filename;
}

void Cascade::Graphics::LoadTileLayer(std::string tile_file, int tile_size, std::string sprite_sheet_name, int drawing_layer)
{
  std::vector<std::vector<int>> tiles = ReadTileFile(tile_file);

  float sheet_width, sheet_height;
  GetSpriteSheetSize(sprite_sheet_name, sheet_width, sheet_height);

  // Set up temporary render target (texture) to draw the tiles to
  // This is done for efficiency purposes. Instead of having each drawable tile as a seperate entity that must be 
  // individually re-drawn every frame, we blit them all to a single texture that is drawn a single time every frame.
  SDL_Renderer *renderer = GetRenderer();
  SDL_Window *window = GetWindow();
  SDL_Texture *tile_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, tiles[0].size() * tile_size, tiles.size() * tile_size);
  SDL_SetRenderTarget(renderer, tile_texture);

  for (int row = 0; row < tiles.size(); row++)
  {
    for (int col = 0; col < tiles[row].size(); col++)
    {
      if (tiles[row][col] != -1)
      {
        // Create Tile Entity
        // We still want this in case we wish to do anything with the tiles besides drawing them (such as colliders)
        entt::entity tile = m_game.CreateEntity();

        // Set State
        Cascade::State state;
        state.X = col * tile_size;
        state.Y = -row * tile_size;
        m_game.AddComponent(tile, state);

        // Generate animation name
        std::string animation_name = sprite_sheet_name + "_" + std::to_string(tiles[row][col]);

        // If animation for this tile does not already exist, create it
        if (!AnimationExists(animation_name))
        {
          CreateAnimation(animation_name, sprite_sheet_name, 0);

          // Determine X and Y coordinates of tile on sprite sheet
          int sheet_width_in_tiles = sheet_width / tile_size;
          int sheet_height_in_tiles = sheet_height / tile_size;

          int tile_row = floor(tiles[row][col] / sheet_width_in_tiles);
          int tile_col = tiles[row][col] - sheet_width_in_tiles * tile_row;

          AddFrame(animation_name, (tile_col)*tile_size, (tile_row)*tile_size, tile_size, tile_size);
        }

        SDL_Texture *source_sprite_sheet = GetSpriteSheet(sprite_sheet_name);
        SDL_FRect frame = GetFrame(animation_name, 0);
        SDL_FRect destination;
        destination.x = col * tile_size;
        destination.y = row * tile_size;
        destination.w = tile_size;
        destination.h = tile_size;

        SDL_RenderTextureRotated(renderer, source_sprite_sheet, &frame, &destination, 0, NULL, SDL_FLIP_NONE);
      }
    }
  }

  // Setup tile layer entity
  entt::entity tile_layer = m_game.CreateEntity();
  m_game.AddComponent(tile_layer, TileLayer{});
  m_game.AddComponent(tile_layer, Tiltable());

  std::string tile_layer_filename = ExtractTileLayerName(tile_file);

  // Store the tile texture as a new sprite sheet
  StoreSpriteSheet(tile_layer_filename, tile_texture);

  // Use it as an animation for the tile_layer entity
  CreateAnimation(tile_layer_filename, tile_layer_filename, 0);
  GetSpriteSheetSize(tile_layer_filename, sheet_width, sheet_height);
  AddFrame(tile_layer_filename, 0, 0, sheet_width, sheet_height);
  SetCurrentAnimation(tile_layer, tile_layer_filename, 0);
  SetLayer(tile_layer, drawing_layer);

  State tile_layer_state;
  tile_layer_state.X = sheet_width / 2 - tile_size / 2;
  tile_layer_state.Y = -sheet_height / 2 + tile_size / 2;
  m_game.AddComponent(tile_layer, tile_layer_state);

  // Return rendering back to the window
  SDL_SetRenderTarget(renderer, NULL);
}

void Cascade::Graphics::LoadHexTileLayer(std::string tile_file, int tile_size, std::string sprite_sheet_name, int drawing_layer)
{
  // Function is for Pointy hexes
  // tile_size is vertical height of hexes in pixels
  // row 0, col 0 is 0, 0 in offset odd-r coordinates

  std::vector<std::vector<int>> tiles = ReadTileFile(tile_file);

  float sheet_width, sheet_height;
  GetSpriteSheetSize(sprite_sheet_name, sheet_width, sheet_height);

  std::vector<float> center{0, 0};
  std::vector<int> hex_coords{0, 0};
  float hex_size = tile_size / 2.0;
  float hex_width = hex_size * SQRT_3;
  float vert_spacing = 1.5 * hex_size;
  int sheet_width_in_tiles = sheet_width / hex_width;
  int sheet_height_in_tiles = sheet_height / tile_size;

  // Set up temporary render target (texture) to draw the tiles to
  // This is done for efficiency purposes. Instead of having each drawable tile as a seperate entity that must be 
  // individually re-drawn every frame, we blit them all to a single texture.
  SDL_Renderer *renderer = GetRenderer();
  SDL_Window *window = GetWindow();

  // Determine size of texture
  int texture_width = tiles[0].size() * tile_size;
  int texture_height = tiles.size() * tile_size;

  SDL_Texture *tile_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, texture_width, texture_height);
  SDL_SetRenderTarget(renderer, tile_texture);

  for (int row = 0; row < tiles.size(); row++)
  {
    for (int col = 0; col < tiles[row].size(); col++)
    {
      if (tiles[row][col] != -1)
      {
        // Create Tile Entity
        // We still want this in case we wish to do anything with the tiles besides drawing them (such as colliders)
        entt::entity tile = m_game.CreateEntity();

        // Get Axial Hex coords
        // row and column are "offset" coords
        hex_coords[0] = -row;
        hex_coords[1] = col;
        HexMath::offset_oddr_to_axial(hex_coords);
        HexMath::Hex temp_hex(hex_coords[0], hex_coords[1]);

        // Set State
        Cascade::State state;
        HexMath::HEX2WCS(center, hex_size, temp_hex);
        state.X = center[0];
        state.Y = center[1];
        m_game.AddComponent(tile, state);

        // Generate animation name
        std::string animation_name = sprite_sheet_name + "_" + std::to_string(tiles[row][col]);

        // If animation for this tile does not already exist, create it
        if (!AnimationExists(animation_name))
        {
          CreateAnimation(animation_name, sprite_sheet_name, 0);

          // Determine X and Y coordinates of tile on sprite sheet
          int tile_row = floor(tiles[row][col] / sheet_width_in_tiles);
          int tile_col = tiles[row][col] - sheet_width_in_tiles * tile_row;

          AddFrame(animation_name, (tile_col) * tile_size, (tile_row) * tile_size, tile_size, tile_size);
        }

        SDL_Texture *source_sprite_sheet = GetSpriteSheet(sprite_sheet_name);
        SDL_FRect frame = GetFrame(animation_name, 0);
        SDL_FRect destination;

        destination.x = state.X;
        destination.y = state.Y;

        destination.w = tile_size;
        destination.h = tile_size;

        SDL_RenderTextureRotated(renderer, source_sprite_sheet, &frame, &destination, 0, NULL, SDL_FLIP_NONE);
      }
    }
  }

  // Setup tile layer entity
  entt::entity tile_layer = m_game.CreateEntity();
  m_game.AddComponent(tile_layer, TileLayer{});
  m_game.AddComponent(tile_layer, Tiltable());

  std::string tile_layer_filename = ExtractTileLayerName(tile_file);

  // Store the tile texture as a new sprite sheet
  StoreSpriteSheet(tile_layer_filename, tile_texture);

  // Use it as an animation for the tile_layer entity
  CreateAnimation(tile_layer_filename, tile_layer_filename, 0);
  GetSpriteSheetSize(tile_layer_filename, sheet_width, sheet_height);
  AddFrame(tile_layer_filename, 0, 0, sheet_width, sheet_height);
  SetCurrentAnimation(tile_layer, tile_layer_filename, 0);
  SetLayer(tile_layer, drawing_layer);

  State tile_layer_state;
  tile_layer_state.X = sheet_width / 2 - hex_size;
  tile_layer_state.Y = -sheet_height / 2 + hex_size;
  m_game.AddComponent(tile_layer, tile_layer_state);

  // Return rendering back to the window
  SDL_SetRenderTarget(renderer, NULL);
}

void Cascade::Graphics::SetColliderTiles(std::string tile_file, int tile_size, std::vector<int> collider_tiles)
{
  std::vector<std::vector<int>> tiles = ReadTileFile(tile_file);

  // For each tile
  for (int row = 0; row < tiles.size(); row++)
  {
    for (int col = 0; col < tiles[row].size(); col++)
    {
      auto it = std::find(collider_tiles.begin(), collider_tiles.end(), tiles[row][col]);

      if (it != collider_tiles.end())
      {

        bool is_collider{false};

        // Check North
        if (row > 0 && !is_collider)
        {
          auto it = std::find(collider_tiles.begin(), collider_tiles.end(), tiles[row - 1][col]);

          if (it == collider_tiles.end())
          {
            is_collider = true;
          }
        }

        // Check South
        if (row < tiles.size() - 1 && !is_collider)
        {
          auto it = std::find(collider_tiles.begin(), collider_tiles.end(), tiles[row + 1][col]);

          if (it == collider_tiles.end())
          {
            is_collider = true;
          }
        }

        // Check East
        if (col < tiles[row].size() - 1 && !is_collider)
        {
          auto it = std::find(collider_tiles.begin(), collider_tiles.end(), tiles[row][col + 1]);

          if (it == collider_tiles.end())
          {
            is_collider = true;
          }
        }

        // Check West
        if (col > 0 && !is_collider)
        {
          auto it = std::find(collider_tiles.begin(), collider_tiles.end(), tiles[row][col - 1]);

          if (it == collider_tiles.end())
          {
            is_collider = true;
          }
        }

        if (is_collider)
        {
          // Find entity for this tile
          // Find and store reference to player
          auto view = m_game.GetRegistry().view<const State>();

          for (auto [entity, state] : view.each())
          {
            if (state.X == col * tile_size && state.Y == -row * tile_size)
            {
              NonRotatingCollider collider;
              collider.static_collider = true;
              collider.X = state.X;
              collider.Y = state.Y;
              collider.width = tile_size;
              collider.height = tile_size;
              m_game.AddComponent<NonRotatingCollider>(entity, collider);
              break;
            }
          }
        }
      }
    }
  }
}

std::vector<HexMath::Hex> Cascade::Graphics::GetObstacleHexes(std::string tile_file, std::vector<int> obstacle_hexes_types)
{
  std::vector<std::vector<int>> tiles = ReadTileFile(tile_file);

  std::vector<HexMath::Hex> obstacle_hexes;

  std::vector<int> hex_coords{0, 0};

  for (int row = 0; row < tiles.size(); row++)
  {
    for (int col = 0; col < tiles[row].size(); col++)
    {
      // Check if this tile value is in the obstacle_hexes vector
      auto it = std::find(obstacle_hexes_types.begin(), obstacle_hexes_types.end(), tiles[row][col]);
      
      // If it is, add this hex to the obstacle hex coords vector
      if (it != obstacle_hexes_types.end())
      {
        // Get Axial Hex coords
        // row and column are "offset" coords
        hex_coords[0] = row;
        hex_coords[1] = col;
        HexMath::offset_oddr_to_axial(hex_coords);
        
        // Append axial coordinates to return vector
        obstacle_hexes.push_back({hex_coords[0], hex_coords[1]});
      }
    }
  }

  return obstacle_hexes;
}
