#include "sp_link.hpp"
#include "local_selector.hpp"
#include "link_manager.hpp"

#include <Geode/Geode.hpp>

#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

#include <Geode/loader/SettingV3.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/binding/GJGameLoadingLayer.hpp>

using namespace geode::prelude;

namespace sp_link
{
    int pending_edit_id = -1;
    bool exiting_editor = false;
    bool entering_linked_editor = false;
}

$execute
{
    ButtonSettingPressedEventV3(Mod::get(), "link-actions").listen([](std::string_view button_id)
        {
            if (button_id == "manage-links")
            {
                auto popup = sp_link::LinkManager::create();

                if (popup) {popup->show();}
            }
        }
    ).leak();
}

class $modify(SPLevelInfoLayer, LevelInfoLayer)
{
    bool init(GJGameLevel* level, bool challenge)
    {
        if (!LevelInfoLayer::init(level, challenge)) {return false;}

        if (level->m_levelID.value() <= 0 || level->isPlatformer()) 
        {
            return true;
        }

        auto menu = getChildByID("left-side-menu");

        if (!menu) {return true;}

        auto sprite = CircleButtonSprite::createWithSprite("logo.png"_spr, 1.0f,
            sp_link::has_link(m_level->m_levelID.value()) ? CircleBaseColor::Green : CircleBaseColor::Gray,
            CircleBaseSize::Medium);

        sprite->setID("sp-link-icon"_spr);

        sprite->setScale(1.0f);
        sprite->setTopRelativeScale(1.1f);

        auto button = CCMenuItemSpriteExtra::create(sprite, this,
            menu_selector(SPLevelInfoLayer::open_link_popup));

        button->setID("sp-link-button"_spr);

        menu->addChild(button);

        menu->updateLayout();

        return true;
    }

    void open_link_popup(CCObject* sender)
    {
        auto button = static_cast<CCMenuItemSpriteExtra*>(sender);

        int server_id = m_level->m_levelID.value();

        auto popup = sp_link::LocalLevelSelector::create(server_id);

        if (!popup) {return;}

        popup->on_close = [button = Ref(button), server_id]()
        {
            auto sprite = CircleButtonSprite::createWithSprite("logo.png"_spr, 1.0f,
                sp_link::has_link(server_id) ? CircleBaseColor::Green : CircleBaseColor::Gray,
                CircleBaseSize::Medium);

            if (!sprite) {return;}

            sprite->setID("sp-link-icon"_spr);

            sprite->setScale(1.0f);
            sprite->setTopRelativeScale(1.1f);

            button->setSprite(sprite);
        };

        popup->show();
    }

    void onEnterTransitionDidFinish()
    {
        LevelInfoLayer::onEnterTransitionDidFinish();

        if (!sp_link::entering_linked_editor) {return;}

        sp_link::entering_linked_editor = false;

        if (!m_level && !m_level->m_levelID.value()) {return;}

        int server_id = m_level->m_levelID.value();

        sp_link::edit_linked(server_id);
    }
};

class $modify(SPPauseLayer, PauseLayer)
{
    void customSetup()
    {
        PauseLayer::customSetup();

        if (!Mod::get()->getSettingValue<bool>("editor-shortcut")) {return;}

        auto play_layer = PlayLayer::get();

        if (!play_layer || !play_layer->m_level) {return;}

        auto level = play_layer->m_level;

        if (level->m_levelType == GJLevelType::Editor || level->isPlatformer() || 
            level->m_levelID.value() <= 0) 
        {
            return;
        }

        int server_id = level->m_levelID.value();

        if (!sp_link::get_linked_level(server_id)) {return;}

        auto menu = getChildByIDRecursive("center-button-menu");

        if (!menu) {return;}

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_editBtn_001.png");

        if (!sprite) {return;}

        sprite->setID("edit-linked-copy-sprite"_spr);
        sprite->setScale(0.788f);

        auto logo = CCSprite::create("logo.png"_spr);

        if (!logo) {return;}

        logo->setID("sp-link-logo"_spr);
        logo->setScale(0.788f);

        logo->setPosition(sprite->getContentSize() / 2);

        sprite->addChild(logo, 1);

        auto button = CCMenuItemSpriteExtra::create(sprite, this,
            menu_selector(SPPauseLayer::on_edit_linked));

        button->setID("edit-linked-copy-button"_spr);

        menu->addChild(button, -1);

        menu->updateLayout();
    }

    void on_edit_linked(CCObject* sender)
    {
        auto play_layer = PlayLayer::get();

        if (!play_layer || !play_layer->m_level) {return;}

        int server_id = play_layer->m_level->m_levelID.value();

        if (!sp_link::get_linked_level(server_id)) {return;}

        sp_link::entering_linked_editor = true;

        PauseLayer::onQuit(sender);
    }
};

class $modify(SPEditorPauseLayer, EditorPauseLayer)
{
    void onExitEditor(CCObject* sender)
    {
        sp_link::exiting_editor = true;

        EditorPauseLayer::onExitEditor(sender);

        sp_link::exiting_editor = false;
    }
};

class $modify(SPGameManager, GameManager)
{
    static void onModify(auto& self)
    {
        (void)self.setHookPriorityPre("GameManager::returnToLastScene", Priority::Stub);
    }

    void returnToLastScene(GJGameLevel* level)
    {
        if (sp_link::pending_edit_id != -1 && sp_link::exiting_editor)
        {
            int server_id = sp_link::pending_edit_id;
            sp_link::pending_edit_id = -1;

            if (level && level == sp_link::get_linked_level(server_id))
            {
                auto online_level = GameLevelManager::get()->getSavedLevel(server_id);

                if (online_level) {level = online_level;}
            }
        }

        GameManager::returnToLastScene(level);
    }
};

class $modify(SPPlayLayer, PlayLayer)
{
    static void onModify(auto& self)
    {
        (void)self.setHookPriorityPre("PlayLayer::init", Priority::Stub);
        (void)self.setHookPriorityPre("PlayLayer::prepareCreateObjectsFromSetup", Priority::First);
    }

    bool init(GJGameLevel* level, bool dont_create_objects)
    {
        if (sp_link::pending_edit_id != -1)
        {
            int server_id = sp_link::pending_edit_id;
            sp_link::pending_edit_id = -1;

            if (level && level == sp_link::get_linked_level(server_id))
            {
                auto online_level = GameLevelManager::get()->getSavedLevel(server_id);

                if (online_level) {level = online_level;}
            }
        }

        return PlayLayer::init(level, dont_create_objects);
    }

    void prepareCreateObjectsFromSetup(std::string& level_string)
    {
        // dont mess with Platformer mode
        if (!m_level || m_level->isPlatformer()) 
        {
            PlayLayer::prepareCreateObjectsFromSetup(level_string);
            return;
        }

        int server_id = m_level->m_levelID.value();

        auto local_level = sp_link::get_linked_level(server_id);

        if (server_id > 0 && local_level)
        {
            sp_link::replace_startpos_strings(level_string, local_level);
        }

        PlayLayer::prepareCreateObjectsFromSetup(level_string);
    }

    void setupHasCompleted()
    {
        if (m_startPosObjects && Mod::get()->getSettingValue<bool>("all-online"))
        {
            for (auto startpos : CCArrayExt<StartPosObject*>(m_startPosObjects))
            {
                if (!startpos->m_startSettings) {continue;}

                startpos->m_startSettings->m_online = true;
            }
        }

        PlayLayer::setupHasCompleted();
    }
};

class $modify(SPBaseGameLayer, GJBaseGameLayer)
{
    CCArray* getStartPosObjectsForCurrentMode()
    {
        // only affect normal mode in non editor levels
        if (!m_level || m_level->m_levelType == GJLevelType::Editor || m_isPracticeMode)
        {
            return GJBaseGameLayer::getStartPosObjectsForCurrentMode();
        }

        if (Mod::get()->getSettingValue<bool>("normal-mode-sp"))
        {
            auto startpos_objects = CCArray::create();

            if (m_startPosObjects)
            {
                // if online is on then quick add
                if (Mod::get()->getSettingValue<bool>("all-online"))
                {
                    startpos_objects->addObjectsFromArray(m_startPosObjects);
                    return startpos_objects;
                }

                // if not check each
                for (auto startpos : CCArrayExt<StartPosObject*>(m_startPosObjects))
                {
                    if (startpos->m_startSettings && startpos->m_startSettings->m_online)
                    {
                        startpos_objects->addObject(startpos);
                    }
                }
            }

            return startpos_objects;
        }
        
        return GJBaseGameLayer::getStartPosObjectsForCurrentMode();
    }
};