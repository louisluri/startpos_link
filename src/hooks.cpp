#include "sp_link.hpp"
#include "local_selector.hpp"
#include "link_manager.hpp"

#include <Geode/Geode.hpp>

#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

#include <Geode/loader/SettingV3.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>

using namespace geode::prelude;

$execute
{
    ButtonSettingPressedEventV3(Mod::get(), "link-actions").listen(
        [](std::string_view button_id)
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

        auto sprite = CircleButtonSprite::createWithSprite(
            "logo.png"_spr, 1.0f,
            sp_link::has_link(m_level->m_levelID.value()) ? CircleBaseColor::Green : CircleBaseColor::Gray,
            CircleBaseSize::Medium
        );

        sprite->setID("sp-link-icon"_spr);

        sprite->setScale(1.0f);
        sprite->setTopRelativeScale(1.1f);

        auto button = CCMenuItemSpriteExtra::create(
            sprite, this,
            menu_selector(SPLevelInfoLayer::open_link_popup)
        );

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
            auto sprite = CircleButtonSprite::createWithSprite(
                "logo.png"_spr, 1.0f,
                sp_link::has_link(server_id) ? CircleBaseColor::Green : CircleBaseColor::Gray,
                CircleBaseSize::Medium
            );

            if (!sprite) {return;}

            sprite->setID("sp-link-icon"_spr);
            sprite->setTopRelativeScale(1.1f);

            button->setSprite(sprite);
        };

        popup->show();
    }
};

class $modify(SPPlayLayer, PlayLayer)
{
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
        // Only want to affect normal mode in non editor levels
        if (!m_level || m_level->m_levelType == GJLevelType::Editor || m_isPracticeMode)
        {
            return GJBaseGameLayer::getStartPosObjectsForCurrentMode();
        }

        if (Mod::get()->getSettingValue<bool>("normal-mode-sp"))
        {
            auto startpos_objects = CCArray::create();

            if (m_startPosObjects)
            {
                // if online is on the quick add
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