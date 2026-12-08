#include "sp_link.hpp"
#include "gui.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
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

        if (level->m_levelID.value() <= 0) {return true;}

        auto menu = getChildByID("left-side-menu");

        if (!menu) {return true;}

        auto label = CCLabelBMFont::create("SP", "bigFont.fnt");

        auto sprite = CircleButtonSprite::create(
            label,
            CircleBaseColor::Green,
            CircleBaseSize::Medium
        );

        sprite->setScale(1.0f);

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(SPLevelInfoLayer::open_link_popup)
        );

        button->setID("sp-link-button"_spr);

        menu->addChild(button);

        menu->updateLayout();

        return true;
    }

    void open_link_popup(CCObject* sender)
    {
        int server_id = m_level->m_levelID.value();

        auto popup = sp_link::LocalLevelSelector::create(server_id);

        if (popup) {popup->show();}
    }
};

class $modify(SPPlayLayer, PlayLayer)
{
    void prepareCreateObjectsFromSetup(std::string& level_string)
    {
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
        if (m_startPosObjects)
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