#include "WaveBetUI.hpp"
#include <Geode/utils/cocos.hpp>
#include <string>

using namespace geode::prelude;

namespace wavebet::ui {

CCScale9Sprite* box(const char* sprite, CCSize size) {
    auto s = CCScale9Sprite::create(sprite);
    if (!s) s = CCScale9Sprite::create("GJ_square02.png");
    s->setContentSize(size);
    return s;
}

CCLabelBMFont* pusab(std::string const& text, float scale, ccColor3B color) {
    auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
    label->setScale(scale);
    label->setColor(color);
    return label;
}

CCLabelBMFont* pusabGold(std::string const& text, float scale) {
    auto label = CCLabelBMFont::create(text.c_str(), "goldFont.fnt");
    label->setScale(scale);
    return label;
}

CCMenuItemSpriteExtra* button(
    std::string const& text, const char* spriteAsset,
    std::function<void()> onClick, float width
) {
    ButtonSprite* spr = ButtonSprite::create(text.c_str(), "bigFont.fnt", spriteAsset, 1.f);
    if (!spr) spr = ButtonSprite::create(text.c_str());
    if (width > 0.f && spr->getContentWidth() > 0.f) {
        spr->setScale(width / spr->getContentWidth());
    }

    return CCMenuItemExt::createSpriteExtra(spr, [onClick = std::move(onClick)](CCObject*) {
        if (onClick) onClick();
    });
}

CCNode* orbAmount(int amount, float scale) {
    auto node = CCNode::create();
    float h = 22.f * scale;

    auto label = pusab(std::to_string(amount), 0.6f * scale);
    label->setAnchorPoint({ 0.f, 0.5f });

    float x = 0.f;
    if (auto orb = CCSprite::createWithSpriteFrameName(theme::sprite::Orb)) {
        orb->setScale(h / orb->getContentHeight());
        orb->setAnchorPoint({ 0.f, 0.5f });
        orb->setPosition({ 0.f, h / 2 });
        node->addChild(orb);
        x = h + 6.f;
    }

    label->setPosition({ x, h / 2 });
    node->addChild(label);
    node->setContentSize({ x + label->getContentWidth() * label->getScale(), h });
    return node;
}

CCNode* probabilityBar(int yesPercent, CCSize size) {
    yesPercent = std::clamp(yesPercent, 0, 100);
    auto node = CCNode::create();
    node->setContentSize(size);

    float yesW = size.width * yesPercent / 100.f;
    float noW  = size.width - yesW;

    auto yes = CCLayerColor::create({ theme::Yes.r, theme::Yes.g, theme::Yes.b, 255 }, yesW, size.height);
    yes->setPosition({ 0.f, 0.f });
    node->addChild(yes);

    auto no = CCLayerColor::create({ theme::No.r, theme::No.g, theme::No.b, 255 }, noW, size.height);
    no->setPosition({ yesW, 0.f });
    node->addChild(no);

    if (yesPercent >= 18) {
        auto yl = pusab(fmt::format("YES {}%", yesPercent), 0.35f);
        yl->setPosition({ yesW / 2, size.height / 2 });
        node->addChild(yl);
    }
    if (100 - yesPercent >= 18) {
        auto nl = pusab(fmt::format("NO {}%", 100 - yesPercent), 0.35f);
        nl->setPosition({ yesW + noW / 2, size.height / 2 });
        node->addChild(nl);
    }
    return node;
}

CCNode* statusTag(Market const& market) {
    std::string text;
    ccColor3B color;
    if (market.resolved && market.resolution == "yes") { text = "RESOLVED YES"; color = theme::Yes; }
    else if (market.resolved && market.resolution == "no") { text = "RESOLVED NO"; color = theme::No; }
    else if (!market.isOpen()) { text = "CLOSED"; color = theme::Gold; }
    else { text = "OPEN"; color = theme::Yes; }

    auto tag = pusab(text, 0.32f, color);
    return tag;
}

CCNode* marketCard(Market const& market, CCSize size, std::function<void(Market const&)> onClick) {
    auto card = CCNode::create();
    card->setContentSize(size);

    auto bg = box(theme::sprite::BlueBox, size);
    bg->setPosition(size / 2);
    card->addChild(bg);

    float pad = 16.f;

    auto question = CCLabelBMFont::create(market.title.c_str(), "bigFont.fnt");
    question->setScale(0.5f);
    question->setAnchorPoint({ 0.f, 1.f });
    question->limitLabelWidth(size.width - pad * 2, 0.5f, 0.2f);
    question->setPosition({ pad, size.height - pad });
    card->addChild(question);

    CCSize barSize = { size.width - pad * 2, 22.f };
    auto bar = probabilityBar(market.yesPrice, barSize);
    bar->setAnchorPoint({ 0.f, 0.5f });
    bar->setPosition({ pad, size.height * 0.42f });
    card->addChild(bar);

    auto footer = pusab(fmt::format("Vol {}  -  {} bets", market.totalVolume, market.betCount), 0.32f);
    footer->setAnchorPoint({ 0.f, 0.5f });
    footer->setPosition({ pad, pad });
    card->addChild(footer);

    auto tag = statusTag(market);
    tag->setPosition({ size.width - pad - 4.f, pad });
    card->addChild(tag);

    if (onClick) {
        auto menu = CCMenu::create();
        menu->setContentSize(size);
        menu->setPosition(0, 0);
        auto hit = CCLayerColor::create({ 0, 0, 0, 0 }, size.width, size.height);
        auto item = CCMenuItemExt::createSpriteExtra(hit, [market, onClick](CCObject*) { onClick(market); });
        item->setAnchorPoint({ 0.f, 0.f });
        item->setPosition(0, 0);
        menu->addChild(item);
        card->addChild(menu);
    }

    return card;
}

void toast(std::string const& message, const char* iconAsset, float duration) {
    auto scene = CCDirector::sharedDirector()->getRunningScene();
    if (!scene) return;
    auto winSize = CCDirector::sharedDirector()->getWinSize();

    CCSize size = { 260.f, 46.f };
    auto bg = box(theme::sprite::BlueBox, size);

    auto label = pusab(message, 0.45f);
    label->limitLabelWidth(size.width - 60.f, 0.45f, 0.2f);
    label->setPosition({ size.width / 2 + (iconAsset ? 14.f : 0.f), size.height / 2 });
    bg->addChild(label);

    if (iconAsset) {
        if (auto icon = CCSprite::createWithSpriteFrameName(iconAsset)) {
            icon->setScale(28.f / std::max(1.f, icon->getContentHeight()));
            icon->setPosition({ 26.f, size.height / 2 });
            bg->addChild(icon);
        }
    }

    bg->setAnchorPoint({ 1.f, 1.f });
    float margin = 10.f;
    float restX = winSize.width - margin;
    float y = winSize.height - margin;
    bg->setPosition({ winSize.width + size.width, y });
    bg->setZOrder(1000);
    scene->addChild(bg);

    bg->runAction(CCSequence::create(
        CCEaseBackOut::create(CCMoveTo::create(0.35f, { restX, y })),
        CCDelayTime::create(duration),
        CCEaseBackIn::create(CCMoveTo::create(0.3f, { winSize.width + size.width, y })),
        CCRemoveSelf::create(),
        nullptr
    ));
}

}
