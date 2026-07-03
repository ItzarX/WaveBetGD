#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/utils/cocos.hpp>
#include "ui/WaveBetMainLayer.hpp"

using namespace geode::prelude;

class $modify(WaveBetMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        CCNode* spr = CCSprite::create("wavebet_button.png"_spr);
        if (!spr) spr = ButtonSprite::create("WaveBet");

        auto bottomMenu = this->getChildByID("bottom-menu");

        float targetH = 0.f;
        if (bottomMenu) {
            if (auto children = bottomMenu->getChildren()) {
                if (children->count() > 0) {
                    auto sibling = static_cast<CCNode*>(children->objectAtIndex(0));
                    targetH = sibling->getContentHeight() * sibling->getScaleY();
                }
            }
        }
        if (targetH > 0.f && spr->getContentHeight() > 0.f) {
            spr->setScale(targetH / spr->getContentHeight());
        } else {
            spr->setScale(0.9f);
        }

        auto btn = CCMenuItemExt::createSpriteExtra(spr, [](CCObject*) {
            auto scene = wavebet::MainLayer::scene();
            CCDirector::sharedDirector()->pushScene(
                CCTransitionFade::create(0.5f, scene)
            );
        });
        btn->setID("wavebet-button"_spr);

        if (bottomMenu) {
            bottomMenu->addChild(btn);
            bottomMenu->updateLayout();
        } else {
            auto fallbackMenu = CCMenu::create();
            fallbackMenu->setPosition(CCDirector::sharedDirector()->getWinSize().width - 40.f, 40.f);
            fallbackMenu->addChild(btn);
            this->addChild(fallbackMenu);
        }
        return true;
    }
};
