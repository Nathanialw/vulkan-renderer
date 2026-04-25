//
// Created by nathanial on 2/1/26.
//

// font.ixx - Text rendering module using your spritesheet system
module;
#include <iostream>
#include <vector>;
#include <string>;
#include <unordered_map>;
#include <stdexcept>
#include "glm/glm.hpp";
export module graphics_font;
import graphics_types;
import graphics_core;

// font.ixx - Text rendering module using your spritesheet system
namespace Font
{
    export struct Glyph {
        char character;
        glm::vec4 uv;           // UV coordinates in spritesheet
        float advance;          // How far to move for next character
        glm::vec2 bearing;      // Offset from baseline
        glm::vec2 size;         // Size in pixels
    };

    export struct FontAtlas {
        uint32_t spritesheetIndex;  // Spritesheet containing all glyphs
        uint32_t fontSize;          // Font size in pixels
        float lineHeight;           // Line spacing
        float baseLine;             // Baseline offset
        std::unordered_map<char, Glyph> glyphs;
    };

    struct TextSprite {
        uint32_t spriteIndex;       // Graphics::Sprite index
        char character;
        uint32_t fontAtlasIndex;
    };

    struct TextLine {
        std::string text;
        Rectf screenRect;           // Position and max width/height
        uint32_t fontAtlasIndex;
        std::vector<uint32_t> spriteIndices;  // Individual character sprites
    };

    // Module state
    export inline std::vector<FontAtlas> fontAtlases;
    inline std::vector<TextLine> textLines;
    inline std::vector<TextSprite> textSprites;

    // -------------------------------------------------------------------
    // 1. Create a font atlas from a texture with fixed grid of glyphs
    // -------------------------------------------------------------------
    export uint32_t CreateFontAtlas(const char* texturePath,
                                   uint32_t cellWidth, uint32_t cellHeight,
                                   uint32_t fontSize = 64,
                                   const std::string& characters =
                                   " !\"#$%&'()*+,-./0123456789:;<=>?@"
                                   "ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`"
                                   "abcdefghijklmnopqrstuvwxyz{|}~")
    {
        // Create spritesheet with your existing function
        uint32_t sheetIndex = Graphics::CreateSpritesheet(texturePath);

        FontAtlas atlas;
        atlas.spritesheetIndex = sheetIndex;
        atlas.fontSize = fontSize;
        atlas.lineHeight = static_cast<float>(fontSize) * 1.2f;
        atlas.baseLine = static_cast<float>(fontSize) * 0.85f;

        // Get spritesheet dimensions
        Graphics::VulkanState& vk = Graphics::Get_State();
        if (sheetIndex >= vk.spritesheets.size()) {
            throw std::runtime_error("Spritesheet not created");
        }

        const auto& sheet = vk.spritesheets[sheetIndex];
        float sheetWidth = static_cast<float>(sheet.width);
        float sheetHeight = static_cast<float>(sheet.height);

        // Calculate grid dimensions
        uint32_t cols = sheet.width / cellWidth;
        uint32_t rows = sheet.height / cellHeight;

        // Create glyphs for each character
        for (size_t i = 0; i < characters.size() && i < cols * rows; ++i) {
            char c = characters[i];

            // Calculate grid position
            uint32_t col = i % cols;
            uint32_t row = i / cols;

            // Calculate UV coordinates
            float u0 = static_cast<float>(col * cellWidth) / sheetWidth;
            float v0 = static_cast<float>(row * cellHeight) / sheetHeight;
            float u1 = static_cast<float>((col + 1) * cellWidth) / sheetWidth;
            float v1 = static_cast<float>((row + 1) * cellHeight) / sheetHeight;

            Glyph glyph;
            glyph.character = c;
            glyph.uv = glm::vec4(u0, v0, u1, v1);
            glyph.advance = static_cast<float>(cellWidth) * 0.8f;  // 80% of cell width
            glyph.bearing = glm::vec2(0.0f, 0.0f);                // Simple font, no bearing
            glyph.size = glm::vec2(static_cast<float>(cellWidth),
                                  static_cast<float>(cellHeight));

            atlas.glyphs[c] = glyph;
        }

        // Add space character
        Glyph spaceGlyph;
        spaceGlyph.character = ' ';
        spaceGlyph.uv = glm::vec4(0.0f);
        spaceGlyph.advance = static_cast<float>(cellWidth) * 0.5f;
        spaceGlyph.bearing = glm::vec2(0.0f);
        spaceGlyph.size = glm::vec2(0.0f);
        atlas.glyphs[' '] = spaceGlyph;

        fontAtlases.push_back(atlas);
        return static_cast<uint32_t>(fontAtlases.size() - 1);
    }

    // -------------------------------------------------------------------
    // 2. Create text using font atlas
    // -------------------------------------------------------------------
    export uint32_t CreateText(const std::string& text,
                              Rectf screenRect,
                              uint32_t fontAtlasIndex = 0)
    {
        if (fontAtlasIndex >= fontAtlases.size()) {
            throw std::runtime_error("Font atlas index out of range");
        }

        FontAtlas& atlas = fontAtlases[fontAtlasIndex];
        TextLine line;
        line.text = text;
        line.screenRect = screenRect;
        line.fontAtlasIndex = fontAtlasIndex;

        float cursorX = screenRect.pos.x;
        float cursorY = screenRect.pos.y + atlas.baseLine;
        float maxWidth = screenRect.w;
        float lineHeight = atlas.lineHeight;

        // Track word boundaries for word wrap
        std::vector<uint32_t> wordStartIndices;
        float wordWidth = 0.0f;

        for (size_t i = 0; i < text.size(); ++i) {
            char c = text[i];

            // Check if character exists in font
            auto it = atlas.glyphs.find(c);
            if (it == atlas.glyphs.end()) {
                // Use replacement character or space
                c = '?';
                it = atlas.glyphs.find(c);
                if (it == atlas.glyphs.end()) continue;
            }

            const Glyph& glyph = it->second;

            // Check for word wrap
            if (cursorX + glyph.advance > screenRect.pos.x + maxWidth) {
                // Move to next line
                cursorX = screenRect.pos.x;
                cursorY += lineHeight;

                // Reset word tracking
                wordWidth = 0.0f;
                wordStartIndices.clear();
            }

            // Create sprite for this character
            Rectf charRect;
            charRect.pos.x = cursorX + glyph.bearing.x;
            charRect.pos.y = cursorY - glyph.bearing.y - glyph.size.y;
            charRect.w = glyph.size.x;
            charRect.h = glyph.size.y;

            // Use your existing CreateSprite function
            uint32_t spriteIndex = Graphics::CreateSprite(
                atlas.spritesheetIndex,
                charRect,
                SpriteLayer::Button_Text,
                0,
                glyph.uv
            );

            // Store sprite index
            line.spriteIndices.push_back(spriteIndex);

            // Create text sprite record
            TextSprite textSprite;
            textSprite.spriteIndex = spriteIndex;
            textSprite.character = c;
            textSprite.fontAtlasIndex = fontAtlasIndex;
            textSprites.push_back(textSprite);

            // Move cursor
            cursorX += glyph.advance;

            // Track word boundaries
            if (c == ' ') {
                wordStartIndices.clear();
                wordWidth = 0.0f;
            } else {
                wordStartIndices.push_back(static_cast<uint32_t>(i));
                wordWidth += glyph.advance;
            }
        }

        textLines.push_back(line);
        return static_cast<uint32_t>(textLines.size() - 1);
    }

    // -------------------------------------------------------------------
    // 3. Update text (change content)
    // -------------------------------------------------------------------
    export void UpdateText(uint32_t textLineIndex, const std::string& newText)
    {
        if (textLineIndex >= textLines.size()) {
            throw std::runtime_error("Text line index out of range");
        }

        TextLine& line = textLines[textLineIndex];

        // Clear old sprites
        for (uint32_t spriteIndex : line.spriteIndices) {
            // We'll mark sprites for deletion (you'd need cleanup function)
            // For now, we'll just create new ones
        }
        line.spriteIndices.clear();

        // Remove associated text sprites
        // (In a real implementation, you'd track sprite->text mapping)

        // Create new text with same parameters
        Rectf rect = line.screenRect;
        uint32_t fontIndex = line.fontAtlasIndex;

        // Temporarily store old line
        std::string oldText = line.text;

        // Delete the old line from vector
        textLines.erase(textLines.begin() + textLineIndex);

        // Recreate with new text
        CreateText(newText, rect, fontIndex);
    }

    // -------------------------------------------------------------------
    // 4. Set text position
    // -------------------------------------------------------------------
    export void SetTextPosition(uint32_t textLineIndex, Rectf newPosition)
    {
        if (textLineIndex >= textLines.size()) {
            throw std::runtime_error("Text line index out of range");
        }

        TextLine& line = textLines[textLineIndex];
        FontAtlas& atlas = fontAtlases[line.fontAtlasIndex];

        float cursorX = newPosition.pos.x;
        float cursorY = newPosition.pos.y + atlas.baseLine;

        // Update each character sprite position
        for (size_t i = 0; i < line.spriteIndices.size(); ++i) {
            char c = line.text[i];

            auto it = atlas.glyphs.find(c);
            if (it == atlas.glyphs.end()) continue;

            const Glyph& glyph = it->second;

            Rectf charRect;
            charRect.pos.x = cursorX + glyph.bearing.x;
            charRect.pos.y = cursorY - glyph.bearing.y - glyph.size.y;
            charRect.w = glyph.size.x;
            charRect.h = glyph.size.y;

            // Update sprite position using your existing function
            Graphics::SetSpriteRectFromWindowCoords(
                line.spriteIndices[i],
                charRect
            );

            cursorX += glyph.advance;

            // Handle word wrap if needed
            if (cursorX + glyph.advance > newPosition.pos.x + newPosition.w) {
                cursorX = newPosition.pos.x;
                cursorY += atlas.lineHeight;
            }
        }

        line.screenRect = newPosition;
    }

    // -------------------------------------------------------------------
    // 5. Set text color (requires modifying shader or using color uniform)
    // -------------------------------------------------------------------
    export void SetTextColor(uint32_t textLineIndex, glm::vec4 color)
    {
        // This would require adding color support to your shader
        // and pushing it as a uniform or push constant
        // For now, just a placeholder
    }

    // -------------------------------------------------------------------
    // 6. Simple text rendering (no word wrap, fixed spacing)
    // -------------------------------------------------------------------
    export uint32_t CreateSimpleText(const std::string& text,
                                    float x, float y,
                                    float scale = 1.0f,
                                    uint32_t fontAtlasIndex = 0)
    {
        if (fontAtlasIndex >= fontAtlases.size()) {
            throw std::runtime_error("Font atlas index out of range");
        }

        FontAtlas& atlas = fontAtlases[fontAtlasIndex];

        float cursorX = x;
        float cursorY = y + atlas.baseLine * scale;

        // Create a text line
        TextLine line;
        line.text = text;
        line.screenRect = Rectf{x, y, 0.0f, 0.0f};  // Width/height computed
        line.fontAtlasIndex = fontAtlasIndex;

        for (char c : text) {
            auto it = atlas.glyphs.find(c);
            if (it == atlas.glyphs.end()) {
                c = '?';
                it = atlas.glyphs.find(c);
                if (it == atlas.glyphs.end()) continue;
            }

            const Glyph& glyph = it->second;

            Rectf charRect;
            charRect.pos.x = cursorX + glyph.bearing.x * scale;
            charRect.pos.y = cursorY - (glyph.bearing.y + glyph.size.y) * scale;
            charRect.w = glyph.size.x * scale;
            charRect.h = glyph.size.y * scale;

            uint32_t spriteIndex = Graphics::CreateSprite(
                atlas.spritesheetIndex,
                charRect,
                SpriteLayer::Button_Text,
                0,
                glyph.uv
            );

            line.spriteIndices.push_back(spriteIndex);
            cursorX += glyph.advance * scale;
        }

        textLines.push_back(line);
        return static_cast<uint32_t>(textLines.size() - 1);
    }

    // -------------------------------------------------------------------
    // 7. Get text dimensions (without rendering)
    // -------------------------------------------------------------------
    export glm::vec2 MeasureText(const std::string& text,
                                uint32_t fontAtlasIndex = 0,
                                float scale = 1.0f)
    {
        if (fontAtlasIndex >= fontAtlases.size()) {
            return glm::vec2(0.0f);
        }

        FontAtlas& atlas = fontAtlases[fontAtlasIndex];

        float width = 0.0f;
        float maxWidth = 0.0f;
        float height = atlas.lineHeight * scale;
        float lineHeight = atlas.lineHeight * scale;

        for (char c : text) {
            auto it = atlas.glyphs.find(c);
            if (it == atlas.glyphs.end()) {
                c = '?';
                it = atlas.glyphs.find(c);
                if (it == atlas.glyphs.end()) continue;
            }

            const Glyph& glyph = it->second;

            if (c == '\n') {
                // Newline - track max width and reset
                maxWidth = std::max(maxWidth, width);
                width = 0.0f;
                height += lineHeight;
            } else {
                width += glyph.advance * scale;
            }
        }

        maxWidth = std::max(maxWidth, width);
        return glm::vec2(maxWidth, height);
    }

    // -------------------------------------------------------------------
    // 8. Cleanup functions
    // -------------------------------------------------------------------
    export void DestroyText(uint32_t textLineIndex)
    {
        if (textLineIndex >= textLines.size()) return;

        TextLine& line = textLines[textLineIndex];

        // Mark sprites for deletion
        // (You'd need to implement sprite deletion in your graphics module)

        // Remove from vector
        textLines.erase(textLines.begin() + textLineIndex);

        // Update indices for remaining lines
        for (uint32_t i = textLineIndex; i < textLines.size(); ++i) {
            // Update any references if needed
        }
    }

    export void DestroyFontAtlas(uint32_t fontAtlasIndex)
    {
        if (fontAtlasIndex >= fontAtlases.size()) return;

        // Destroy the spritesheet using your graphics module
        // (You'd need a function to destroy spritesheets)

        fontAtlases.erase(fontAtlases.begin() + fontAtlasIndex);

        // Update indices for remaining atlases
        for (auto& line : textLines) {
            if (line.fontAtlasIndex > fontAtlasIndex) {
                line.fontAtlasIndex--;
            }
        }
    }

    // -------------------------------------------------------------------
    // 9. Utility functions
    // -------------------------------------------------------------------
    export bool HasGlyph(uint32_t fontAtlasIndex, char character)
    {
        if (fontAtlasIndex >= fontAtlases.size()) return false;
        return fontAtlases[fontAtlasIndex].glyphs.find(character) !=
               fontAtlases[fontAtlasIndex].glyphs.end();
    }

    export glm::vec2 GetTextPosition(uint32_t textLineIndex)
    {
        if (textLineIndex >= textLines.size()) return glm::vec2(0.0f);
        return {textLines[textLineIndex].screenRect.pos.x, textLines[textLineIndex].screenRect.pos.y};
    }

    export std::string GetTextString(uint32_t textLineIndex)
    {
        if (textLineIndex >= textLines.size()) return "";
        return textLines[textLineIndex].text;
    }

    export bool InitFontLoader()
    {
        uint32_t fontAtlas = CreateFontAtlas(
        "assets/fonts/code-new-roman.bold_1024px.png",  // Texture with all characters
        64, 64,              // Each character is 64x64 pixels
        64,                  // Font size
        " !\"#$%^'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[/]^_`abcdefghijklmnopqrstuvwxyz{|}~");
        return true;
    }


}