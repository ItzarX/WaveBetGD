#pragma once

#include "WaveBetTheme.hpp"
#include "../WaveBetModels.hpp"
#include <Geode/Geode.hpp>
#include <functional>

namespace wavebet::ui {

using namespace geode::prelude;

CCScale9Sprite* box(const char* sprite, CCSize size);

inline CCScale9Sprite* blueBox(CCSize size)  { return box(theme::sprite::BlueBox, size); }
inline CCScale9Sprite* brownBox(CCSize size) { return box(theme::sprite::BrownBox, size); }
inline CCScale9Sprite* greenBox(CCSize size) { return box(theme::sprite::GreenBox, size); }

CCLabelBMFont* pusab(std::string const& text, float scale = 1.f, ccColor3B color = theme::White);
CCLabelBMFont* pusabGold(std::string const& text, float scale = 1.f);

CCMenuItemSpriteExtra* button(
    std::string const& text,
    const char* spriteAsset,
    std::function<void()> onClick,
    float width = 0.f
);

CCNode* orbAmount(int amount, float scale = 1.f);

CCNode* probabilityBar(int yesPercent, CCSize size);

CCNode* marketCard(Market const& market, CCSize size, std::function<void(Market const&)> onClick = nullptr);

CCNode* statusTag(Market const& market);

void toast(std::string const& message, const char* iconAsset = nullptr, float duration = 2.5f);

}
