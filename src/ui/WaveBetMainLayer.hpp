#pragma once

#include <Geode/Geode.hpp>

namespace wavebet {

class MainLayer : public cocos2d::CCLayer {
public:
    static MainLayer* create();
    static cocos2d::CCScene* scene();

protected:
    bool init() override;
    void onBack(cocos2d::CCObject*);
    void onLogin(cocos2d::CCObject*);

    void refreshAuthUI();
    void setOrbDisplay(int orbs);

    cocos2d::CCMenu* m_topMenu = nullptr;
    CCMenuItemSpriteExtra* m_loginBtn = nullptr;
    cocos2d::CCNode* m_orbDisplay = nullptr;
};

}
