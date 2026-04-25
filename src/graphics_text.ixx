//
// Created by nathanial on 2/1/26.
//

module;
#include <cstdint>
#include <optional>

#include "glm/glm.hpp";
#include <vector>
#include <string>
#include <unordered_map>;
export module graphics_text;
import graphics_types;
import graphics_core;
import graphics_font;



using namespace Font;

export namespace UIText
{
    bool DEBUG = false;

    struct TextElement {
        uint32_t fontAtlasIndex;
        std::string text;
        glm::vec2 position;
        float scale;
        glm::vec4 color;
        bool visible;
        std::vector<uint32_t> characterSpriteIndices;
    };

    inline std::unordered_map<uint32_t, TextElement> textElements;
    inline uint32_t nextTextId = 1;

    Text_Box RenderToTextTargetMonospace(uint32_t idx, Rectf rect, float scale, SpriteLayer spriteLayer, bool centerW = false, bool centerH = false);
    Text_Box CreateTextElement(const char* text, Text_Box rect, float scale = 1.0f, bool centerW = false, bool centerH = false, uint32_t fontAtlasIndex = 0, glm::vec4 color = glm::vec4(1.0f));
    Text_Box CreateTextElement(const char* text, Rectf rect, float scale = 1.0f, SpriteLayer spriteLayer = SpriteLayer::Button_Text, bool centerW = false, bool centerH = false, uint32_t fontAtlasIndex = 0, glm::vec4 color = glm::vec4(1.0f));
    Text_Box CreateTextElement(const char* text, float x, float y, float scale = 1.0f, SpriteLayer spriteLayer = SpriteLayer::Button_Text, uint32_t fontAtlasIndex = 0, glm::vec4 color = glm::vec4(1.0f));
    Text_Box CreateText(const std::string& text, float x, float y, float scale = 1.0f, SpriteLayer spriteLayer = SpriteLayer::Button_Text, uint32_t fontAtlasIndex = 0, glm::vec4 color = glm::vec4(1.0f));
    Text_Box CreateText(const char* text, float x, float y, float scale = 1.0f, SpriteLayer spriteLayer = SpriteLayer::Button_Text, uint32_t fontAtlasIndex = 0, glm::vec4 color = glm::vec4(1.0f));
    uint32_t CreateText(const char* text, float x, float y, float scale = 1.0f, uint32_t fontAtlasIndex = 0, glm::vec4 color = glm::vec4(1.0f), SpriteLayer spriteLayer = SpriteLayer::Button_Text);
    void SetTextVisible(uint32_t textId, bool visible);
    void SetTextLayer(uint32_t textId, SpriteLayer layer);
    void UpdateText(uint32_t textId, const std::string& newText);
    void DeleteText(uint32_t textId);
    void SetTextPosition(uint32_t textId, float x, float y);
    std::optional<Vec2f> GetTextPosition(uint32_t textId);
    Rectf GetTextRect(uint32_t textId);



    // -------------------------------------------------------------------
    // Create text as managed element
    // -------------------------------------------------------------------
    Text_Box CreateText(const std::string& text, float x, float y, float scale, SpriteLayer spriteLayer, uint32_t fontAtlasIndex, glm::vec4 color)
    {
        std::string s = std::string(text);
        return CreateTextElement(s.c_str(), x, y, scale, spriteLayer, fontAtlasIndex, color);
    }

    Text_Box CreateText(const char* text, float x, float y, float scale, SpriteLayer spriteLayer, uint32_t fontAtlasIndex, glm::vec4 color)
    {
        return CreateTextElement(text, x, y, scale, spriteLayer, fontAtlasIndex, color);
    }


    uint32_t CreateText(const char* text,
                                     float x, float y,
                                     float scale,
                                     uint32_t fontAtlasIndex,
                                     glm::vec4 color,
                                     SpriteLayer spriteLayer)
    {

        uint32_t textId = nextTextId++;
        std::string textStr = std::string(text);

        TextElement element;
        element.text = textStr;
        element.position = glm::vec2(x, y);
        element.fontAtlasIndex = fontAtlasIndex;
        element.scale = scale;
        element.color = color;
        element.visible = true;

        // Create sprites for each character
        FontAtlas& atlas = fontAtlases[fontAtlasIndex];
        float cursorX = x;

        for (char c : textStr) {
            auto it = atlas.glyphs.find(c);
            if (it == atlas.glyphs.end()) continue;

            Glyph& glyph = it->second;

            Rectf charRect;
            charRect.pos.x = cursorX;
            charRect.pos.y = y;
            charRect.w = glyph.size.x * scale;
            charRect.h = glyph.size.y * scale;

            // std::uint32_t spriteIndex = Graphics::CreateSprite(
            //     atlas.spritesheetIndex,
            //     charRect,
            //     spriteLayer,
            //     1,
            //     glyph.uv
            // );

            // element.characterSpriteIndices.push_back(spriteIndex);
            cursorX += glyph.advance * scale;
        }

        textElements[textId] = element;
        return textId;
    }

    Text_Box RenderToTextTargetMonospace(
        uint32_t idx,
        Rectf rect,
        float scale,
        SpriteLayer spriteLayer,
        bool centerW,
        bool centerH)
    {
        auto numChars = textElements[idx].text.size();
        auto text = textElements[idx].text;

        auto& atlas = fontAtlases[textElements[idx].fontAtlasIndex];
        auto fontSize = atlas.fontSize * scale;
        auto fontAtlasSpritesheetIdx = atlas.spritesheetIndex;
        auto& glyphClips = atlas.glyphs;

        float textureHeight = fontSize;
        float kerning = 0.55f;
        float textureWidth  = numChars * fontSize * kerning;

        if (textureWidth < 1.0f)
            textureWidth = 32.0f;

        // --- compute destination rect size first ---
        Graphics::RectPx destRect = {
            rect.pos.x,
            rect.pos.y,
            textureWidth,
            textureHeight
        };

        // --- apply centering relative to input rect ---
        if (centerW)
            destRect.x = rect.pos.x + (rect.w - destRect.w) * 0.5f;

        if (centerH)
            destRect.y = rect.pos.y + (rect.h - destRect.h) * 0.5f;

        // --- create render target ---
        auto rtIndex = Graphics::CreateRenderTarget(destRect.w, destRect.h);

        // --- draw glyphs into RT ---
        for (int i = 0; i < numChars; i++)
        {
            Graphics::AddContentToRenderTarget(
                rtIndex,
                fontAtlasSpritesheetIdx,
                { (fontSize * kerning) * i, 0.0f, fontSize, fontSize },
                glyphClips[text[i]].uv,
                spriteLayer,
                {0, 0, 0, 255}
            );
        }

        Graphics::RenderSpritesToTarget(rtIndex);

        // cleanup intermediate sprites
        for (auto c : Graphics::Get_State().renderTargets[rtIndex].spriteIndices)
            Graphics::DestroySprite(c);

        // queue final sprite
        auto tb_idx = Graphics::CreateRenderTargetSprite(rtIndex, destRect, spriteLayer);

        Text_Box tb;
        tb.rect = { destRect.x, destRect.y, destRect.w, destRect.h };
        tb.texture.idx = tb_idx;
        tb.texture.layer = spriteLayer;
        return tb;
    }




    Text_Box CreateTextElement(const char* text, Text_Box texture, float scale, bool centerW, bool centerH, uint32_t fontAtlasIndex, glm::vec4 color)
    {
        auto idx = CreateText(text, texture.rect.pos.x, texture.rect.pos.y, scale, fontAtlasIndex, color, texture.texture.layer);
        return RenderToTextTargetMonospace(idx, texture.rect, scale, texture.texture.layer, centerW, centerH);
    }


    Text_Box CreateTextElement(const char* text, Rectf rect, float scale, SpriteLayer spriteLayer, bool centerW, bool centerH, uint32_t fontAtlasIndex, glm::vec4 color)
    {
        Text_Box tex;
        tex.rect = rect;
        tex.texture.layer = spriteLayer;
        return CreateTextElement(text, tex, scale, centerW, centerH, fontAtlasIndex, color);
    }



    Text_Box CreateTextElement(const char* text, float x, float y, float scale, SpriteLayer spriteLayer, uint32_t fontAtlasIndex, glm::vec4 color)
    {
        Text_Box tex;
        tex.rect = {x,y,0,0};
        tex.texture.layer = spriteLayer;
        return CreateTextElement(text, tex, scale, false, false, fontAtlasIndex, color);
    }




    // -------------------------------------------------------------------
    // Single call to hide/show
    // -------------------------------------------------------------------
    void SetTextVisible(uint32_t textId, bool visible)
    {
        auto it = textElements.find(textId);
        if (it == textElements.end()) return;

        it->second.visible = visible;

        // Update all character sprites
        for (uint32_t spriteIndex : it->second.characterSpriteIndices) {
            Graphics::SetSpriteVisible(spriteIndex, visible);
        }
    }


    void SetTextLayer(uint32_t textId, SpriteLayer layer)
    {
        auto it = textElements.find(textId);
        if (it == textElements.end()) return;

        // Update all character sprites
        for (uint32_t spriteIndex : it->second.characterSpriteIndices) {
            Graphics::SetSpriteLayer(spriteIndex, layer);
        }
    }




    // -------------------------------------------------------------------
    // Update text content
    // -------------------------------------------------------------------
    void UpdateText(uint32_t textId, const std::string& newText)
    {
        auto it = textElements.find(textId);
        if (it == textElements.end()) return;

        // Hide old text
        SetTextVisible(textId, false);

        // TODO: Reuse sprites or create new ones
        // For now, simple recreation
        float x = it->second.position.x;
        float y = it->second.position.y;

        // Recreate with new text
        textElements.erase(it);
        CreateText(newText.c_str(), x, y,
                         it->second.scale,
                         it->second.fontAtlasIndex,
                         it->second.color);
    }


    // -------------------------------------------------------------------
    // Delete text content
    // -------------------------------------------------------------------

    void DeleteText(uint32_t textId)
    {
        auto it = textElements.find(textId);
        if (it == textElements.end()) return;


        // printf("Destroyed old sprite ");
        // Update all character sprites
        for (uint32_t spriteIndex : it->second.characterSpriteIndices) {
            Graphics::DestroySprite(spriteIndex);
            // printf("%u ", spriteIndex);
        }
        textElements.erase(it);
        // printf("\n");

    }

    // -------------------------------------------------------------------
    // Get/Set position
    // -------------------------------------------------------------------


    std::optional<Vec2f> GetTextPosition(uint32_t textId)
    {
        auto it = textElements.find(textId);
        if (it == textElements.end()) return std::nullopt;

        const TextElement& element = it->second;

        return Vec2f{element.position.x, element.position.y};
    }


    void SetTextPosition(uint32_t textId, float x, float y)
    {
        auto it = textElements.find(textId);
        if (it == textElements.end()) return;

        // Update position offset for all characters
        glm::vec2 oldPos = it->second.position;
        glm::vec2 delta = glm::vec2(x, y) - oldPos;

        for (uint32_t spriteIndex : it->second.characterSpriteIndices) {
            // Get current rect, add delta
            Rectf current = Graphics::GetSpriteRect(spriteIndex);
            current.pos.x += delta.x;
            current.pos.y += delta.y;
            Graphics::SetSpriteRectFromWindowCoords(spriteIndex, current);
        }

        it->second.position = glm::vec2(x, y);
    }

    Rectf GetTextRect(uint32_t textId)
    {
        Rectf textRect;
        textRect.pos = GetTextPosition(textId).value();


        auto t = textElements.at(textId);
        uint32_t textLength = t.text.size();
        uint32_t fontSize = Font::fontAtlases[t.fontAtlasIndex].fontSize;
        textRect.w = textLength * fontSize;
        textRect.h = fontSize;

        return textRect;
    }
}
