//
// Created by nathanial on 2/5/26.
//
module;
#include <cassert>
#include <cstdint>
#include <string>
#include <functional>
#include "SDL3/SDL_rect.h"
export module graphics_types;


export struct Vec2f
{
    float x, y;

    bool operator==(const Vec2f& other) const {
        return x == other.x && y == other.y;
    }

    Vec2f& operator=(const Vec2f& other) {
        x = other.x;
        y = other.y;
        return *this;
    }

    Vec2f operator+(const Vec2f& other) const
    {
        return {x + other.x, y + other.y};
    }

    Vec2f operator-(const Vec2f& other) const
    {
        return {x - other.x, y - other.y};
    }

    Vec2f operator*(const float scalar) const
    {
        return {x * scalar, y * scalar};
    }

    Vec2f operator/(const float scalar) const
    {
        return {x / scalar, y / scalar};
    }
};


export struct Vec2d
{
    int x, y;

    bool operator==(const Vec2d& other) const {
        return x == other.x && y == other.y;
    }

    Vec2d& operator=(const Vec2d& other) {
        x = other.x;
        y = other.y;
        return *this;
    }

    Vec2d& operator=(const Vec2f& other) {
        x = other.x;
        y = other.y;
        return *this;
    }


    // Required for std::map and many sorting algorithms
    bool operator<(const Vec2d& other) const
    {
        if (x != other.x) {
            return x < other.x;
        }
        return y < other.y;
    }

    std::string to_string() const
    {
        return "(" + std::to_string(x) + ", " + std::to_string(y) + ")";
    }
};



export struct Rectd
{
    Vec2d pos;
    int w, h;

    bool operator==(const SDL_FRect& other) const {
        return pos.x == other.x && pos.y == other.y && w == other.w && h == other.h;
    }

    Rectd& operator=(const SDL_Rect& other)
    {
        pos.x = other.x;
        pos.y = other.y;
        w = other.w;
        h = other.h;
        return *this;
    }

    Rectd& operator=(const Rectd& other) = default;
};




export struct Rectf
{
    Vec2f pos{};
    float w{};
    float h{};

    Rectf() = default;
    Rectf(float nx, float ny, float nw, float nh)
    {
        pos.x = nx;
        pos.y = ny;
        w = nw;
        h = nh;
    }

    Rectf(Vec2f npos, float nw, float nh)
    {
        pos = npos;
        w = nw;
        h = nh;
    }

    Rectf& operator=(const Rectf& other)
    {
        pos.x = other.pos.x;
        pos.y = other.pos.y;
        w = other.w;
        h = other.h;
        return *this;
    }

    bool operator==(const SDL_FRect& other) const {
        return pos.x == other.x && pos.y == other.y && w == other.w && h == other.h;
    }

    std::string to_string() const { return "(" + std::to_string(pos.x) + ", " + std::to_string(pos.y) + ", " + std::to_string(w)  + ", " + std::to_string(h) + ")"; }
    void Print() const { printf("%s\n", to_string().c_str()); }

    [[nodiscard]] bool RectIntersect(const Rectf& other) const
    {
        return !(pos.x + w <= other.pos.x ||    // This is left of other
            other.pos.x + other.w <= pos.x ||   // This is right of other
            pos.y + h <= other.pos.y ||         // This is above other
            other.pos.y + other.h <= pos.y);    // This is below other
    }

    Rectf Pad(const float &padding)
    {
        pos.x += padding;
        pos.y += padding;
        w -= (padding * 2.0f);
        h -= (padding * 2.0f);
        return {pos.x, pos.y, w, h};
    }

    Rectf Pad(const float &vert, const float &hori)
    {
        pos.x += hori;
        pos.y += vert;
        w -= (hori * 2.0f);
        h -= (vert * 2.0f);
        return {pos.x, pos.y, w, h};
    }

    Rectf Pad(const float &top, const float &bottom, const float &left, const float &right)
    {
        pos.x += left;
        pos.y += top;
        w -= (left + right);
        h -= (top + bottom);
        return {pos.x, pos.y, w, h};
    }
};



export struct Color
{
    uint8_t r = 255;
    uint8_t g = 255;
    uint8_t b = 255;
    uint8_t a = 255;

    Color() = default;
    Color(uint8_t r, uint8_t g, uint8_t b, uint8_t a) : r(r), g(g), b(b), a(a) {}

    static float Normalize(uint8_t channel)
    {
        return float(channel) / 255.0f;
    }
};

export template<typename T, typename E>
struct EnumArray : std::array<T, static_cast<std::size_t>(E::Size) + 1> {
    constexpr T& operator[](E e) {
        return std::array<T, static_cast<std::size_t>(E::Size) + 1>::operator[](
            static_cast<std::size_t>(e)
        );
    }

    constexpr const T& operator[](E e) const {
        return std::array<T, static_cast<std::size_t>(E::Size) + 1>::operator[](
            static_cast<std::size_t>(e)
        );
    }
};




export enum class Colors : size_t
{
    White = 0,
    Pink,
    Red,
    Blue,
    Cyan,
    Green,
    DarkGreen,
    Black,
    Yellow,
    Orange,
    Purple,
    Brown,
    Gray,
    LightBlue,
    LightGreen,
    Magenta,
    Teal,
    Navy,
    Size
};



export enum class SpriteLayer : uint8_t
{
    None = 0,
    Background,

    Terrain,
    TileType,

    Settlement,
    Army,

    Settlement_Background,
    Settlement_Text,
    Army_Text,

    UI_background,
    UI_Foreground,
    UI_Text,

    Panels_background,
    Panels_Foreground,
    Panels_Text,

    Button_background,
    Button_Foreground,
    Button_Text,

    Overlay_Background,
    Overlay_Foreground,
    Overlay_Text,

    Highlight_Text,
    Tooltip_Background,
    Tooltip_Foreground,
    Tooltip_Text,

    Menu_Background,
    Menu_Foreground,
    Menu_Text,

    Debug_Background,
    Debug_Foreground,
    Debug_Text,
    Debug_Max,
    Size,
};

export struct Texture {
    SpriteLayer layer = SpriteLayer::Debug_Max;
    uint32_t idx = 0;
};


export struct Text_Box
{
    Rectf rect = {0.0f,0.0f,0.0f,0.0f};
    Texture texture;

    Text_Box() = default;
};



export template <typename T, typename E>
struct EnumGrowVector {
    static_assert(std::is_enum_v<E>);
    static constexpr size_t BaseSize = static_cast<size_t>(E::Size) + 1;

    std::vector<T> v;

    EnumGrowVector() : v(BaseSize) {}

    T& operator[](E e) {
        auto i = static_cast<size_t>(e);
        // In debug, catch mistakes early
        assert(i < BaseSize);
        return v[i];
    }
    const T& operator[](E e) const {
        auto i = static_cast<size_t>(e);
        assert(i < BaseSize);
        return v[i];
    }

    // runtime growth
    size_t push_runtime(T value) {
        v.push_back(std::move(value));
        return v.size() - 1; // returns absolute index
    }

    [[nodiscard]] size_t base_size() const { return BaseSize; }
    [[nodiscard]] size_t size() const { return v.size(); }
};


