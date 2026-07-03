#include "WaveBetMainLayer.hpp"
#include "WaveBetUI.hpp"
#include "WaveBetTheme.hpp"
#include "../WaveBetAPI.hpp"
#include "../WaveBetAuth.hpp"
#include <Geode/utils/cocos.hpp>

using namespace geode::prelude;

namespace wavebet {

static constexpr float kCornerMargin = 12.f;

MainLayer* MainLayer::create() {
    auto ret = new MainLayer();
    if (ret->init()) { ret->autorelease(); return ret; }
    delete ret;
    return nullptr;
}

CCScene* MainLayer::scene() {
    auto scene = CCScene::create();
    scene->addChild(MainLayer::create());
    return scene;
}

static CCNode* goldOrbDisplay(int orbs) {
    auto node = CCNode::create();
    float h = 28.f;
    float x = 0.f;

    if (auto orb = CCSprite::createWithSpriteFrameName(theme::sprite::Orb)) {
        orb->setScale(h / orb->getContentHeight());
        orb->setAnchorPoint({ 0.f, 0.5f });
        orb->setPosition({ 0.f, h / 2 });
        node->addChild(orb);
        x = orb->getContentWidth() * orb->getScale() + 6.f;
    }

    auto label = ui::pusabGold(std::to_string(orbs), 0.7f);
    label->setAnchorPoint({ 0.f, 0.5f });
    label->setPosition({ x, h / 2 });
    node->addChild(label);

    node->setContentSize({ x + label->getContentWidth() * label->getScale(), h });
    return node;
}

bool MainLayer::init() {
    if (!CCLayer::init()) return false;
    auto win = CCDirector::sharedDirector()->getWinSize();

    if (auto bg = CCSprite::create("GJ_gradientBG.png")) {
        bg->setAnchorPoint({ 0.f, 0.f });
        bg->setScaleX(win.width / bg->getContentSize().width);
        bg->setScaleY(win.height / bg->getContentSize().height);
        bg->setColor({ 25, 35, 95 });
        addChild(bg);
    }

    auto menu = CCMenu::create();
    menu->setPosition(0, 0);
    addChild(menu);

    auto backSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
    auto back = CCMenuItemExt::createSpriteExtra(backSpr, [this](CCObject*) { this->onBack(nullptr); });
    back->setPosition({ 25.f, win.height - 25.f });
    menu->addChild(back);

    m_topMenu = CCMenu::create();
    m_topMenu->setPosition(0, 0);
    addChild(m_topMenu);
    refreshAuthUI();

    return true;
}

void MainLayer::refreshAuthUI() {
    auto win = CCDirector::sharedDirector()->getWinSize();

    if (m_loginBtn) { m_loginBtn->removeFromParent(); m_loginBtn = nullptr; }
    if (m_orbDisplay) { m_orbDisplay->removeFromParent(); m_orbDisplay = nullptr; }

    if (API::get().isSignedIn()) {
        setOrbDisplay(0);
        auto self = Ref(this);
        API::get().getMe([self](Response<User> r) {
            if (!self->getParent()) return;
            if (r.ok) self->setOrbDisplay(r.data.orbs);
        });
    } else {
        m_loginBtn = ui::button("Log In", theme::sprite::BtnGreen,
            [this] { this->onLogin(nullptr); });
        auto sz = m_loginBtn->getContentSize();
        float s = sz.height > 0.f ? 32.f / sz.height : 1.f;
        m_loginBtn->setScale(s);
        m_loginBtn->setPosition({ win.width - kCornerMargin - sz.width * s / 2,
                                  win.height - kCornerMargin - sz.height * s / 2 });
        m_topMenu->addChild(m_loginBtn);
    }
}

void MainLayer::setOrbDisplay(int orbs) {
    auto win = CCDirector::sharedDirector()->getWinSize();
    if (m_orbDisplay) { m_orbDisplay->removeFromParent(); m_orbDisplay = nullptr; }

    m_orbDisplay = goldOrbDisplay(orbs);
    auto size = m_orbDisplay->getContentSize();
    m_orbDisplay->setPosition({ win.width - kCornerMargin - size.width,
                                win.height - kCornerMargin - size.height });
    addChild(m_orbDisplay);
}

void MainLayer::onLogin(CCObject*) {
    if (auth::isLoginInProgress()) return;

    ui::toast("Opening Discord in your browser...", theme::sprite::Info, 3.f);

    auto self = Ref(this);
    auth::startLogin([self](bool success, std::string message) {
        ui::toast(message, success ? theme::sprite::Orb : theme::sprite::Info, 3.f);
        if (success && self->getParent()) {
            self->refreshAuthUI();
        }
    });
}

void MainLayer::onBack(CCObject*) {
    CCDirector::sharedDirector()->popSceneWithTransition(0.5f, PopTransition::kPopTransitionFade);
}

}
