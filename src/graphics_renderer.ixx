//
// Created by nathanial on 1/30/26.
//
module;
#include <stdexcept>
#include <string>
#include <vector>

#include "SDL3/SDL_timer.h"
export module graphics_renderer;
import graphics_types;
import graphics_core;
import graphics_init;
import graphics_font;
import graphics_text;

namespace Renderer
{
    float defFontSize = 0.40f;
    bool DEBUG = false;

    //UNUSED
    void Render_Square(const float &x, const float &y, const float &size, int r = 255, int g = 255, int b = 255, int a = 255);
    int Num_Textures(SpriteLayer layer);
    void Clear_Screen();
    void SetRenderTarget(Texture texture);
    void RenderTexture(Texture texture, Rectf tile, bool scaled = false);
    void RenderTexture(Texture texture);
    void RenderTexture(Text_Box texture, bool scaled = false);
    void Render_Icon(Text_Box texture);
    Texture Create_Blank_Texture(Texture texture, int w, int h);
    void Render_Terrain(SpriteLayer layer, int numTiles, int startingIndex);
}




export namespace Renderer
{
    Vec2f GetScreenSize();
    std::vector<std::string> GetGPUs();
    bool InitGraphics(int w, int h, const char* winName = "Program", bool fullscreen = false);
    bool PresentScreenEventDriven();
    void PresentScreen();


    // TEXTURES
    Text_Box CreateTextureFromFile(SpriteLayer layer, const char* path);
    Text_Box CreateTextureFromFile(SpriteLayer layer, const char* path, Rectf screenRect);
    Text_Box CreateTextureFromFile(const char* path = "", SpriteLayer layer = SpriteLayer::Background, Rectd screenRect = {0,0,64,64});
    Text_Box CreateTextureFromFile(SpriteLayer layer, const char* path, Rectf screenRect, bool visible);
    Text_Box CreateTextureFromFile(Text_Box sprite = {}, const char* path = "");

    void FreeTexture(Text_Box &sprite);
    void FreeTexture(uint32_t &idx);
    void UpdateRenderPosition(const uint32_t &spriteIndex, const Rectf &screenRect);
    Text_Box UpdateRenderPosition(Text_Box sprite);
    void TextureVisibility(Text_Box sprite, bool visible);


    // TEXT
    Text_Box CreateText(float x, float y,  const char* text = "-",             bool visible = true, float fontSize = defFontSize, SpriteLayer layer = SpriteLayer::Button_Text);
    Text_Box CreateText(float x, float y,  float text = 0.0f,                  bool visible = true, float fontSize = defFontSize, SpriteLayer layer = SpriteLayer::Button_Text);
    Text_Box CreateText(Rectf rect,        const char* text  = "-",            bool visible = true, float fontSize = defFontSize, SpriteLayer layer = SpriteLayer::Button_Text, bool centerW = false, bool centerH = false);
    Text_Box CreateText(Rectf rect,        const char *text,                   SpriteLayer layer,   bool visible = true,   float fontSize = defFontSize, bool centerW = false, bool centerH = false);
    Text_Box CreateText(Text_Box texture,  int text = 0,                       bool visible = true, float fontSize = defFontSize, bool centerW = false, bool centerH = false);
    Text_Box CreateText(Text_Box texture,  const char* text  = "-",            bool visible = true, float fontSize = defFontSize, bool centerW = false, bool centerH = false);

    Text_Box UpdateText(Text_Box texture, const char* text, bool visible = true, float fontSize = defFontSize, bool centerW = false, bool centerH = false);

    // RECTS
    Text_Box CreateRect(const Text_Box &texture,               bool filled = false, bool visible = true, Colors color = Colors::White, SpriteLayer layer = SpriteLayer::Panels_background);
    Text_Box CreateRect(const Rectf &rect,                     bool filled = false, bool visible = true, Colors color = Colors::White, SpriteLayer layer = SpriteLayer::Panels_background);
    Text_Box CreateRect(float x, float y, float w, float h,    bool filled = false, bool visible = true, Colors color = Colors::White, SpriteLayer layer = SpriteLayer::Panels_background);

    //COLOR
    size_t LoadColor(Color color);
    size_t LoadColor(uint8_t r, uint8_t g, uint8_t b);

    //MINIMAP
    Text_Box CreateTextureGrid(const std::vector<std::string> &images, Rectf destRect);
}




namespace Renderer
{
    std::vector<std::string> GetGPUs()
    {
        return Graphics::GetGPUList();
    }

    Text_Box CreateTextureGrid(const std::vector<std::string> &images, Rectf destRect)
    {
        std::vector<uint32_t> ids  = {};
        for (auto i : images)
        {
            auto f = Graphics::CreateSpritesheet(i.c_str());
            ids.emplace_back(f);
        }
        float size = destRect.w / 3;

        auto gMinimapRT = Graphics::CreateRenderTarget(destRect.w - (size * 0.5f), destRect.h - (size * 0.5f));

        // rect
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
            {
                // Add some content (example: draw full first spritesheet as debug)
                Graphics::AddContentToRenderTarget(
                    gMinimapRT,                             //
                    ids[j + (i * 3)],                                      // spritesheet to clip from
                    {size * j, size * i, size, size},                        // render rect
                    {0,0,1,1},                              // clip rect normalized
                    SpriteLayer::Background                // render layer
                );

                //queue for rendering
            }

        Graphics::RenderSpritesToTarget(gMinimapRT);

        auto idx = Graphics::CreateRenderTargetSprite(gMinimapRT, destRect, SpriteLayer::Button_Text);

        for (auto id : ids)
        {
            Graphics::DestroySpriteSheet(id);
        }

        Text_Box tb;
        tb.rect = destRect;
        tb.texture.idx = idx;
        tb.texture.layer = SpriteLayer::Button_Text;

        return tb;
    }

    Text_Box CreateScreenGrid(const std::vector<std::string> &images, Rectf destRect)
    {
        std::vector<uint32_t> ids  = {};
        for (auto i : images)
        {
            auto f = Graphics::CreateSpritesheet(i.c_str());
            ids.emplace_back(f);
        }
        float size = destRect.w / 3;

        auto gMinimapRT = Graphics::CreateRenderTarget(destRect.w - (size * 0.5f), destRect.h - (size * 0.5f));

        // rect
        for (int i = 0; i < 3; ++i)
        {
            for (int j = 0; j < 3; ++j)
            {
                // Add some content (example: draw full first spritesheet as debug)
                Graphics::AddContentToRenderTarget(
                    gMinimapRT,                             //
                    ids[j + (i * 3)],                                      // spritesheet to clip from
                    {size * j, size * i, size, size},                        // render rect
                    {0,0,1,1},                              // clip rect normalized
                    SpriteLayer::Background                // render layer
                );

                //queue for rendering
            }
        }

        Graphics::RenderSpritesToTarget(gMinimapRT);

        auto idx = Graphics::CreateRenderTargetSprite(gMinimapRT, destRect, SpriteLayer::Button_Text);

        for (auto id : ids)
        {
            Graphics::DestroySpriteSheet(id);
        }

        Text_Box tb;
        tb.rect = destRect;
        tb.texture.idx = idx;
        tb.texture.layer = SpriteLayer::Button_Text;

        return tb;
    }


    Vec2f GetScreenSize()
    {
        return GraphicsInit::GetWindowSize();
    }

    void FreeTexture(uint32_t &idx)
    {
        Graphics::DestroySprite(idx);
        idx = 0;
    }

    void FreeTexture(Text_Box &sprite)
    {
        if (sprite.texture.idx != 0)
            FreeTexture(sprite.texture.idx);
    }

    void TextureVisibility(Text_Box sprite, bool visible)
    {
        Graphics::SetSpriteVisible(sprite.texture.idx, visible);
    }


    Text_Box CreateTextureFromFile(SpriteLayer layer, const char* path, Rectf screenRect, bool visible)
    {
        uint16_t order = 0;
        Graphics::Vec4f uv = {0,0,1,1};

        auto spriteID = Graphics::CreateSprite(screenRect, path, layer, order, uv);

        Text_Box sprite;
        sprite.rect = screenRect;
        sprite.texture.layer = layer;
        sprite.texture.idx = spriteID;
        TextureVisibility(sprite, visible);

        if (DEBUG)
            printf("Craeting a texture from file id: %d\n", spriteID);
        return sprite;
    }


    Text_Box CreateTextureFromFile(const char* path, SpriteLayer layer, Rectd screenRect)
    {
        Rectf f = {(float)screenRect.pos.x, (float)screenRect.pos.x, (float)screenRect.w, (float)screenRect.h};
        return CreateTextureFromFile(layer, path, f);
    }

    Text_Box CreateTextureFromFile(SpriteLayer layer, const char* path)
    {
        const auto &g = GetScreenSize();
        Rectf r = {0,0, g.x, g.y};

        return CreateTextureFromFile(layer, path, r);
    }


    Text_Box CreateTextureFromFile(SpriteLayer layer, const char* path, Rectf screenRect)
    {
        uint16_t order = 0;
        Graphics::Vec4f uv = {0,0,1,1};


        auto spriteID = Graphics::CreateSprite(screenRect, path, layer, order, uv);

        Text_Box sprite;
        sprite.rect = screenRect;
        sprite.texture.layer = layer;
        sprite.texture.idx = spriteID;

        if (sprite.texture.idx > GraphicsInit::GetMaxTextures())
            throw std::runtime_error("SPRITE ID GREATER than max num textures!!");

        if (DEBUG)
            printf("Creating a texture from file id: %d\n", spriteID);

        return sprite;
    }

    Text_Box CreateTextureFromFile(Text_Box sprite, const char* path)
    {
        uint16_t order = 0;
        Graphics::Vec4f uv = {0,0,1,1};

        auto spriteID = Graphics::CreateSprite(sprite.rect, path, sprite.texture.layer, order, uv);
        sprite.texture.idx = spriteID;

        if (DEBUG)
            printf("Creating a texture from file id: %d\n", spriteID);
        return sprite;
    }


    void UpdateRenderPosition(const uint32_t &spriteIndex, const Rectf &screenRect)
    {
        Graphics::SetSpriteRectFromWindowCoords(spriteIndex, screenRect);
    }

    Text_Box UpdateRenderPosition(Text_Box sprite)
    {
        Graphics::SetSpriteRectFromWindowCoords(sprite.texture.idx, sprite.rect);
        return sprite;
    }


    bool InitGraphics(int w, int h, const char * winName, bool fullscreen)
    {
        GraphicsInit::Init_Window(w, h, winName, fullscreen);
        return true;
    }


    bool PresentScreenEventDriven()
    {
        if (Graphics::ConsumeRedrawRequest())
        {
            Graphics::DrawFrame();
            SDL_Delay(1);
            return true;
        }
        return false;
    }


    void PresentScreen()
    {
        Graphics::DrawFrame();
    }

    size_t LoadColor(uint8_t r, uint8_t g, uint8_t b)
    {
        return Graphics::LoadColor(r, g, b);
    }

    size_t LoadColor(Color color)
    {
        return Graphics::LoadColor(color);
    }

    ///////////////////////////////////////////

    /// RECTS

    ///////////////////////////////////////////


    Text_Box CreateRect(const Rectf &rect, bool filled, bool visible, Colors color, SpriteLayer layer) {
        Text_Box tb;
        tb.texture.layer = SpriteLayer::Overlay_Text;
        tb.texture.layer = layer;
        tb.rect = rect;

        if (filled) {
            tb.texture.idx = Graphics::RenderRectToTexture(rect, filled, color, layer);
        } else {
            float thickness = 4.0f;  // Border thickness (pixels)
            tb.texture.idx = Graphics::RenderRectToTexture(rect, filled, color, layer, thickness);
        }

        if (DEBUG)
            printf("Creating a Rect id: %d\n", tb.texture.idx);

        TextureVisibility(tb, visible);
        return tb;
    }


    Text_Box CreateRect(const Text_Box &texture, bool filled, bool visible, Colors color, SpriteLayer layer)
    {
        return CreateRect(texture.rect, filled, visible, color, layer);
    }


    Text_Box CreateRect(float x, float y, float w, float h, bool filled, bool visible, Colors color, SpriteLayer layer)
    {
        return CreateRect(Rectf(x,y,w,h), filled, visible, color, layer);
    }


    ///////////////////////////////////////////

    /// TEXT

    ///////////////////////////////////////////

    Text_Box CreateText(Text_Box texture, const char* text, bool visible, float fontSize, bool centerW, bool centerH)
    {
        Text_Box tex = UIText::CreateTextElement(text, texture.rect, fontSize, texture.texture.layer, centerW, centerH);
        TextureVisibility(tex, visible);
        if (DEBUG)
            printf("Crting a text texture id: %d font: %f\n", tex.texture.idx, fontSize);
        return tex;
    }


    Text_Box CreateText(float x, float y, const char* text, bool visible, float fontSize, SpriteLayer layer)
    {
        Text_Box tex;
        tex.rect = {x, y, 0, 0};
        tex.texture.layer = layer;
        return CreateText(tex, text, visible, fontSize);
    }


    Text_Box CreateText(float x, float y, float text, bool visible, float fontSize, SpriteLayer layer)
    {
        char buffer[20];
        sprintf(buffer, "%f", text);
        const char* cstr = buffer;
        return CreateText(x, y, cstr, visible, fontSize, layer);
    };


    Text_Box CreateText(Text_Box texture, int text, bool visible, float fontSize, bool centerW, bool centerH)
    {
        char buffer[20];
        sprintf(buffer, "%d", text);
        const char* cstr = buffer;
        return CreateText(texture, cstr, visible, fontSize, centerW, centerH);
    }


    Text_Box CreateText(Rectf rect, const char *text, bool visible, float fontSize, SpriteLayer layer, bool centerW, bool centerH)
    {
        Text_Box tex;
        tex.rect = rect;
        tex.texture.layer = layer;
        return CreateText(tex, text, visible, fontSize, centerW, centerH);
    }

    Text_Box CreateText(Rectf rect, const char *text, SpriteLayer layer, bool visible, float fontSize, bool centerW, bool centerH)
    {
        Text_Box tex;
        tex.rect = rect;
        tex.texture.layer = layer;
        return CreateText(tex, text, visible, fontSize, centerW, centerH);
    }




    Text_Box UpdateText(Text_Box texture, const char* text, bool visible, float fontSize, bool centerW, bool centerH)
    {
        if (texture.texture.idx)
            FreeTexture(texture);
        return CreateText(texture, text, visible, fontSize, centerW, centerH);
    }

}























