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
#include <Geode/ui/General.hpp>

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
        if (!menu) {return true;}

        auto sprite = CircleButtonSprite::createWithSprite("sp_link.png"_spr, 1.0f,
            sp_link::hasLink(m_level->m_levelID.value()) ? CircleBaseColor::Green : CircleBaseColor::Gray,
            CircleBaseSize::Medium);

        sprite->setID("sp-link-icon"_spr);
        sprite->setTopRelativeScale(1.2f);

        auto button = Button::createWithNode(sprite, 
            [this](Button* sender) {
                int serverID = m_level->m_levelID.value();
                auto popup = sp_link::LocalLevelSelector::create(serverID);
                
                popup->beforeClose = [button = Ref<Button>(sender), serverID]() {
                    auto sprite = CircleButtonSprite::createWithSprite("sp_link.png"_spr, 1.0f,
                        sp_link::hasLink(serverID) ? CircleBaseColor::Green : CircleBaseColor::Gray,
                        CircleBaseSize::Medium);

                    sprite->setID("sp-link-icon"_spr);
                    sprite->setTopRelativeScale(1.2f);
                    button->setDisplayNode(sprite);
                };
                popup->show();
            });

        button->setID("sp-link-button"_spr);
        menu->addChild(button);

        menu->updateLayout();
        return true;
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
        if (!menu) {return;}

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_editBtn_001.png");
        sprite->setID("edit-linked-copy-sprite"_spr);
        sprite->setScale(0.788f);

        auto logo = CCSprite::create("sp_link.png"_spr);
        logo->setID("sp-link-logo"_spr);
        logo->setScale(0.788f);
        logo->setPosition(sprite->getContentSize() / 2);
        sprite->addChild(logo);

        auto button = Button::createWithNode(sprite, 
            [this](Button* sender) {
                sp_link::enteringLinkedEditor = true;
                PauseLayer::onQuit(sender);
            });

        button->setID("edit-linked-button"_spr);

        if (auto* pButton = menu->getChildByID("practice-button")) {
            menu->insertBefore(button, pButton);
        }
        else {
            menu->addChild(button, -1);
        }
        
        menu->updateLayout();
    }
};

class $modify(SPGameManager, GameManager) {

    struct Fields {
        bool suppressMenuMusic = false;
    };

    // only called by PlayLayer::onQuit and EditorPauseLayer::onExitEditor after cleanup is done
    void returnToLastScene(GJGameLevel* level) {
        if (sp_link::enteringLinkedEditor) {
            sp_link::enteringLinkedEditor = false;
            // if entering linked we can replace the scene transition with our own 
            // and EditLevelLayer::onEdit handles the replacement
            if (sp_link::editLinked(level->m_levelID.value())) {
                m_fields->suppressMenuMusic = true;
                return;
            }
        }
        else if (sp_link::pendingReturnID != -1) {
            // if returning from editor we still want returnToLastScene to handle it 
            // but we want it to execute based on our pending server level instead
            sp_link::returnToServer(level);
        }
        GameManager::returnToLastScene(level);
    }

    // PlayLayer::onQuit calls fadeInMenuMusic as the last step after returnToLastScene
    // but we dont want that if entering the editor
    void fadeInMenuMusic() {
        if (m_fields->suppressMenuMusic) {
            m_fields->suppressMenuMusic = false;
            return;
        }
        GameManager::fadeInMenuMusic();
    }
};

class $modify(SPPlayLayer, PlayLayer) {

    // other hooks should operate based on the new level or levelString that this mod subs in
    static void onModify(auto& self) {
        (void)self.setHookPriorityPre("PlayLayer::init", Priority::First);
        (void)self.setHookPriorityPre("PlayLayer::prepareCreateObjectsFromSetup", Priority::First);
    }

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (sp_link::pendingReturnID != -1) {sp_link::returnToServer(level);}
        return PlayLayer::init(level, dontCreateObjects);
    }

    void prepareCreateObjectsFromSetup(std::string& levelString) {
        if (m_level->m_levelType != GJLevelType::Editor && !m_level->isPlatformer()) {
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
        if (Mod::get()->getSettingValue<bool>("normal-mode-sp") &&
            m_level->m_levelType != GJLevelType::Editor && !m_isPracticeMode) {
    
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