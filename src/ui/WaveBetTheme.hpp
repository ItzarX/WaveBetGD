#pragma once

#include <Geode/Geode.hpp>

namespace wavebet::theme {

using cocos2d::ccColor3B;

inline constexpr ccColor3B Gold        = { 0xff, 0xc8, 0x00 };
inline constexpr ccColor3B BlueTop     = { 0x00, 0x65, 0xfd };
inline constexpr ccColor3B BlueBottom  = { 0x00, 0x2e, 0x73 };
inline constexpr ccColor3B DarkBlue     = { 0x33, 0x44, 0x99 };
inline constexpr ccColor3B Brown        = { 0x99, 0x55, 0x33 };
inline constexpr ccColor3B Yes          = { 0x2d, 0xa8, 0x4e };
inline constexpr ccColor3B No           = { 0xc0, 0x30, 0x30 };
inline constexpr ccColor3B White        = { 0xff, 0xff, 0xff };

namespace sprite {
    inline constexpr const char* BlueBox      = "GJ_square02.png";
    inline constexpr const char* BrownBox     = "GJ_square05.png";
    inline constexpr const char* GreenBox     = "GJ_square01.png";
    inline constexpr const char* GreyBox      = "GJ_square03.png";
    inline constexpr const char* LightGreyBox = "GJ_square04.png";

    inline constexpr const char* BtnGreen     = "GJ_button_01.png";
    inline constexpr const char* BtnPink      = "GJ_button_02.png";
    inline constexpr const char* BtnBlue      = "GJ_button_03.png";
    inline constexpr const char* BtnGrey      = "GJ_button_04.png";
    inline constexpr const char* BtnLightGrey = "GJ_button_05.png";

    inline constexpr const char* Orb          = "currencyOrbIcon_001.png";
    inline constexpr const char* Coin         = "GJ_coinsIcon_001.png";
    inline constexpr const char* Info         = "GJ_infoIcon_001.png";
    inline constexpr const char* Leaderboard  = "GJ_leaderboardsBtn_001.png";
}

}
