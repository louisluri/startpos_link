#include "sp_link.hpp"
#include "local_selector.hpp"
#include "link_manager.hpp"

#include <Geode/Geode.hpp>

#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

#include <Geode/loader/SettingV3.hpp>
#include <Geode/ui/Label.hpp>
#include <Geode/ui/Button.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>

using namespace geode::prelude;

namespace sp_link {
    int pendingReturnID = -1;
    bool enteringLinkedEditor = false;
}

$execute {
    ButtonSettingPressedEventV3(Mod::get(), "link-actions").listen(
        [](auto buttonKey) {
            if (buttonKey == "manage-links") {
                auto popup = sp_link::LinkManager::create();
                popup->show();
            }
        }).leak();
}

class $modify(SPLevelInfoLayer, LevelInfoLayer) {

    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) {return false;}

        if (m_level->m_levelType == GJLevelType::Editor || level->isPlatformer()) {
            return true;
        }

        auto menu = getChildByID("left-side-menu");

        auto sprite = CircleButtonSprite::createWithSprite("logo.png"_spr, 1.0f,
            sp_link::hasLink(m_level->m_levelID.value()) ? CircleBaseColor::Green : CircleBaseColor::Gray,
            CircleBaseSize::Medium);

        sprite->setID("sp-link-icon"_spr);
        sprite->setTopRelativeScale(1.1f);

        auto button = CCMenuItemExt::createSpriteExtra(sprite, 
            [this](CCMenuItemSpriteExtra* sender) {
                int serverID = m_level->m_levelID.value();

                auto popup = sp_link::LocalLevelSelector::create(serverID);
                popup->uponClose = [button = Ref<CCMenuItemSpriteExtra>(sender), serverID]() {
                    auto sprite = CircleButtonSprite::createWithSprite("logo.png"_spr, 1.0f,
                        sp_link::hasLink(serverID) ? CircleBaseColor::Green : CircleBaseColor::Gray,
                        CircleBaseSize::Medium);

                    sprite->setID("sp-link-icon"_spr);
                    sprite->setTopRelativeScale(1.1f);

                    button->setSprite(sprite);
                };
                popup->show();
            });

        button->setID("sp-link-button"_spr);
        menu->addChild(button);

        menu->updateLayout();
        return true;
    }

    void onEnterTransitionDidFinish() {
        LevelInfoLayer::onEnterTransitionDidFinish();
        if (!sp_link::enteringLinkedEditor) {return;}
        sp_link::enteringLinkedEditor = false;
        int serverID = m_level->m_levelID.value();
        sp_link::editLinked(serverID);
    }
};

class $modify(SPPauseLayer, PauseLayer) {

    void customSetup() {
        PauseLayer::customSetup();

        if (!Mod::get()->getSettingValue<bool>("editor-shortcut")) {return;}

        auto level = PlayLayer::get()->m_level;
        if (level->m_levelType == GJLevelType::Editor || level->isPlatformer()) {
            return;
        }

        int serverID = level->m_levelID.value();
        if (!sp_link::getLinkedLevel(serverID)) {return;}

        auto menu = getChildByIDRecursive("center-button-menu");

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_editBtn_001.png");
        sprite->setID("edit-linked-copy-sprite"_spr);
        sprite->setScale(0.788f);

        auto logo = CCSprite::create("logo.png"_spr);
        logo->setID("sp-link-logo"_spr);
        logo->setScale(0.788f);
        logo->setPosition(sprite->getContentSize() / 2);
        sprite->addChild(logo, 1);

        auto button = CCMenuItemExt::createSpriteExtra(sprite, 
            [this](CCMenuItemSpriteExtra* sender) {
                sp_link::enteringLinkedEditor = true;
                PauseLayer::onQuit(sender);
            });

        button->setID("edit-linked-copy-button"_spr);
        menu->addChild(button, -1);

        menu->updateLayout();
    }
};

class $modify(SPGameManager, GameManager) {

    static void onModify(auto& self) {
        (void)self.setHookPriorityPre("GameManager::returnToLastScene", Priority::First);
    }

    void returnToLastScene(GJGameLevel* level) {
        if (sp_link::pendingReturnID != -1) {sp_link::returnToServer(level);}
        GameManager::returnToLastScene(level);
    }
};

class $modify(SPPlayLayer, PlayLayer) {

    static void onModify(auto& self) {
        (void)self.setHookPriorityPre("PlayLayer::init", Priority::First);
        (void)self.setHookPriorityPre("PlayLayer::prepareCreateObjectsFromSetup", Priority::First);
    }

    bool init(GJGameLevel* level, bool dont_create_objects) {
        if (sp_link::pendingReturnID != -1) {sp_link::returnToServer(level);}
        return PlayLayer::init(level, dont_create_objects);
    }

    void prepareCreateObjectsFromSetup(std::string& levelString) {
        if (!m_level->isPlatformer()) {
            int serverID = m_level->m_levelID.value();
            auto localLevel = sp_link::getLinkedLevel(serverID);
            if (serverID > 0 && localLevel) {
                sp_link::replaceStartPosStrings(levelString, localLevel);
            }
        }
        PlayLayer::prepareCreateObjectsFromSetup(levelString);
    }

    void setupHasCompleted() {
        if (Mod::get()->getSettingValue<bool>("all-online")) {
            for (auto startPos : CCArrayExt<StartPosObject*>(m_startPosObjects)) {
                startPos->m_startSettings->m_online = true;
            }
        }
        PlayLayer::setupHasCompleted();
    }
};

class $modify(SPBaseGameLayer, GJBaseGameLayer) {

    CCArray* getStartPosObjectsForCurrentMode() {
        if (m_level->m_levelType != GJLevelType::Editor && !m_isPracticeMode &&
            Mod::get()->getSettingValue<bool>("normal-mode-sp")) {
                
            auto startPosObjects = CCArray::create();
            for (auto startPos : CCArrayExt<StartPosObject*>(m_startPosObjects)) {
                if (startPos->m_startSettings->m_online) {
                    startPosObjects->addObject(startPos);
                }
            }
            return startPosObjects;
        }
        return GJBaseGameLayer::getStartPosObjectsForCurrentMode();
    }
};