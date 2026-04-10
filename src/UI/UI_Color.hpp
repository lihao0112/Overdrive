#pragma once

struct UI_Color
{
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
    bool automatic;

    constexpr UI_Color() : r(0), g(0), b(0), a(255), automatic(false) {}

    constexpr UI_Color(unsigned char r, unsigned char g, unsigned char b, unsigned char a = 255, bool automatic = false)
        : r(r), g(g), b(b), a(a), automatic(automatic)
    {
    }

    constexpr int ToRGBAInt() const
    {
        return (static_cast<int>(r) << 24) | (static_cast<int>(g) << 16) | (static_cast<int>(b) << 8) | static_cast<int>(a);
    }

    static const UI_Color Auto;
    static const UI_Color Black;
    static const UI_Color White;
    static const UI_Color Red;
    static const UI_Color Green;
    static const UI_Color Blue;
    static const UI_Color Yellow;
    static const UI_Color Cyan;
    static const UI_Color Magenta;

    static const UI_Color Gray;
    static const UI_Color DarkGray;
    static const UI_Color LightGray;
    static const UI_Color Orange;
    static const UI_Color Purple;
    static const UI_Color Brown;
    static const UI_Color Pink;
    static const UI_Color Lime;

    static const UI_Color DarkRed;
    static const UI_Color DarkGreen;
    static const UI_Color DarkBlue;
    static const UI_Color DarkYellow;
    static const UI_Color DarkCyan;
    static const UI_Color DarkMagenta;

    static const UI_Color DarkOrange;
    static const UI_Color DarkPurple;
    static const UI_Color DarkBrown;
    static const UI_Color DarkPink;
    static const UI_Color DarkLime;

    static const UI_Color Black_95;
    static const UI_Color Black_90;
    static const UI_Color Black_85;
    static const UI_Color Black_80;
};

inline const UI_Color UI_Color::Auto{0, 0, 0, 0, true};
inline const UI_Color UI_Color::Black{0, 0, 0};
inline const UI_Color UI_Color::White{255, 255, 255};
inline const UI_Color UI_Color::Red{230, 41, 55};
inline const UI_Color UI_Color::Green{0, 228, 48};
inline const UI_Color UI_Color::Blue{0, 121, 241};
inline const UI_Color UI_Color::Yellow{253, 249, 0};
inline const UI_Color UI_Color::Cyan{0, 255, 255};
inline const UI_Color UI_Color::Magenta{255, 0, 255};

inline const UI_Color UI_Color::Gray{130, 130, 130};
inline const UI_Color UI_Color::DarkGray{80, 80, 80};
inline const UI_Color UI_Color::LightGray{200, 200, 200};
inline const UI_Color UI_Color::Orange{255, 161, 0};
inline const UI_Color UI_Color::Purple{200, 122, 255};
inline const UI_Color UI_Color::Brown{127, 106, 79};
inline const UI_Color UI_Color::Pink{255, 109, 194};
inline const UI_Color UI_Color::Lime{0, 158, 47};

inline const UI_Color UI_Color::DarkRed{140, 20, 30};
inline const UI_Color UI_Color::DarkGreen{0, 140, 30};
inline const UI_Color UI_Color::DarkBlue{0, 70, 140};
inline const UI_Color UI_Color::DarkYellow{150, 145, 0};
inline const UI_Color UI_Color::DarkCyan{0, 150, 150};
inline const UI_Color UI_Color::DarkMagenta{150, 0, 150};

inline const UI_Color UI_Color::DarkOrange{160, 90, 0};
inline const UI_Color UI_Color::DarkPurple{120, 70, 150};
inline const UI_Color UI_Color::DarkBrown{80, 65, 45};
inline const UI_Color UI_Color::DarkPink{160, 60, 120};
inline const UI_Color UI_Color::DarkLime{0, 100, 30};

inline const UI_Color UI_Color::Black_95{13, 13, 13};
inline const UI_Color UI_Color::Black_90{26, 26, 26};
inline const UI_Color UI_Color::Black_85{38, 38, 38};
inline const UI_Color UI_Color::Black_80{51, 51, 51};
