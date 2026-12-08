#include "link_manager.hpp"
#include "sp_link.hpp"

#include <algorithm>
#include <vector>

#include <Geode/Geode.hpp>
#include <Geode/ui/General.hpp>
#include <Geode/utils/general.hpp>

using namespace geode::prelude;

namespace sp_link
{
    LinkManager* LinkManager::create()
    {
        auto popup = new LinkManager();

        if (popup->init())
        {
            popup->autorelease();

            return popup;
        }

        delete popup;

        return nullptr;
    }

    bool LinkManager::init()
    {
        if (!Popup::init(350, 240)) {return false;}

        setID("link-manager-popup"_spr);

        setTitle("Manage StartPos Links");

        // Create the scrollable list
        scroll = ScrollLayer::create(CCSize(310, 160));

        scroll->setID("link-manager-scroll"_spr);
        scroll->m_contentLayer->setID("link-manager-content"_spr);

        scroll->setPosition(175, 125);
        scroll->setStealingTouches(true);

        auto background = CCLayerColor::create(
            ccc4(0, 0, 0, 65),
            scroll->getContentSize().width,
            scroll->getContentSize().height
        );

        background->setID("link-manager-list-background"_spr);

        background->ignoreAnchorPointForPosition(false);
        background->setAnchorPoint(CCPoint(0.5f, 0.5f));
        background->setPosition(scroll->getPosition());

        m_mainLayer->addChild(background);

        m_mainLayer->addChild(scroll);

        // add borders
        auto borders = ListBorders::create();

        borders->setID("link-manager-list-borders"_spr);

        borders->setContentSize(scroll->getContentSize());
        borders->setPosition(scroll->getPosition());

        m_mainLayer->addChild(borders);

        // Create the bottom menu
        auto menu = CCMenu::create();

        menu->setID("link-manager-bottom-menu"_spr);

        menu->setPosition(0, 0);

        m_mainLayer->addChild(menu);

        // Create the clear all button
        auto sprite = ButtonSprite::create("Clear All Links");

        sprite->setID("clear-all-sprite"_spr);

        sprite->setScale(0.65f);

        clear_button = CCMenuItemSpriteExtra::create(
            sprite, this,
            menu_selector(LinkManager::on_clear)
        );

        clear_button->setID("clear-all-button"_spr);

        clear_button->setPosition(175, 25);

        menu->addChild(clear_button);

        refresh_list();

        return true;
    }

    void LinkManager::refresh_list()
    {
        scroll->m_contentLayer->removeAllChildren();

        auto links = get_links();

        float row_height = 40.f;

        float content_height = std::max(160.f,links.size() * row_height);

        scroll->m_contentLayer->setContentSize(CCSize(310, content_height));

        float y = content_height - row_height / 2;

        for (const auto& [server_id, local_id] : links)
        {
            add_link_row(server_id, local_id, y);

            y -= row_height;
        }

        if (links.empty())
        {
            auto label = CCLabelBMFont::create("No Active Links", "bigFont.fnt");

            label->setID("link-manager-empty-label"_spr);

            label->setScale(0.5f);

            label->setPosition(155, 80);

            scroll->m_contentLayer->addChild(label);
        }

        clear_button->setEnabled(!links.empty());

        scroll->scrollToTop();
    }

    void LinkManager::queue_refresh()
    {
        Loader::get()->queueInMainThread(
            [self = Ref<LinkManager>(this)]()
            {
                if (!self->getParent()) {return;}

                self->refresh_list();
            }
        );
    }

    void LinkManager::add_link_row(const std::string& server_id, const std::string& local_id, float y)
    {
        float row_height = 40.f;

        std::string row_id = std::string("saved-link-row"_spr) + "-" + server_id;

        auto row = CCMenu::create();

        row->setID(row_id);

        row->setContentSize(CCSize(310, row_height));
        row->ignoreAnchorPointForPosition(false);
        row->setAnchorPoint(CCPoint(0.5f, 0.5f));
        row->setPosition(155, y);

        // add bg
        auto background = CCLayerColor::create(ccc4(0, 0, 0, 40), 306.f, row_height - 2.f);

        background->setID(row_id + "-background");

        background->ignoreAnchorPointForPosition(false);
        background->setAnchorPoint(CCPoint(0.5f, 0.5f));
        background->setPosition(row->getPosition());

        scroll->m_contentLayer->addChild(background, -1);

        // add separator
        auto separator = CCLayerColor::create(ccc4(255, 255, 255, 35), 300.f, 1.f);

        separator->setID(row_id + "-separator");

        separator->ignoreAnchorPointForPosition(false);
        separator->setAnchorPoint(CCPoint(0.5f, 0.5f));
        separator->setPosition(155, y - row_height / 2);

        scroll->m_contentLayer->addChild(separator);

        // Find the linked local level
        auto local_level = find_local_level(local_id);

        std::string local_name = local_level ? local_level->m_levelName.c_str() : "Missing Local Level";

        // Server level ID
        auto result = numFromString<int>(server_id);
        std::string server_name = result.isOk() ? get_server_name(result.unwrap()) : "Unknown Level";

        std::string server_text = server_name + " (" + server_id + ")";

        auto server_label = CCLabelBMFont::create(server_text.c_str(), "bigFont.fnt");

        server_label->setID("server-level-label"_spr);

        server_label->limitLabelWidth(210, 0.45f, 0.1f);
        server_label->setAnchorPoint(CCPoint(0, 0.5f));
        server_label->setPosition(10, 28);

        row->addChild(server_label);

        // Local level name
        auto local_label = CCLabelBMFont::create(local_name.c_str(), "bigFont.fnt");

        local_label->setID("local-level-label"_spr);

        local_label->limitLabelWidth(210, 0.4f, 0.1f);
        local_label->setAnchorPoint(CCPoint(0, 0.5f));
        local_label->setPosition(10, 12);

        if (!local_level) {local_label->setColor(ccc3(255, 100, 100));}

        row->addChild(local_label);

        // Unlink button
        auto sprite = ButtonSprite::create("Unlink");

        sprite->setID("row-action-sprite"_spr);

        sprite->setScale(0.6f);

        auto button = CCMenuItemSpriteExtra::create(
            sprite, this,
            menu_selector(LinkManager::on_unlink)
        );

        button->setID("row-action-button"_spr);

        button->setUserObject(CCString::create(server_id.c_str()));

        button->setPosition(270, row_height / 2);

        row->addChild(button);

        scroll->m_contentLayer->addChild(row);
    }

    void LinkManager::on_unlink(CCObject* sender)
    {
        auto button = static_cast<CCMenuItemSpriteExtra*>(sender);

        auto server_id = static_cast<CCString*>(button->getUserObject());

        if (!server_id) {return;}

        unlink_level(std::string(server_id->getCString()));

        queue_refresh();
    }

    void LinkManager::on_clear(CCObject* sender)
    {
        auto popup = createQuickPopup(
            "Clear All Links",
            "Are you sure you want to remove all saved links?",
            "Cancel",
            "Clear",
            [self = Ref<LinkManager>(this)](
                FLAlertLayer* popup, bool confirmed)
            {
                if (!confirmed) {return;}

                clear_links();

                self->queue_refresh();
            }
        );

        if (popup) {popup->setID("clear-links-confirmation"_spr);}
    }
}