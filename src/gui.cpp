#include "gui.hpp"
#include "sp_link.hpp"

#include <algorithm>
#include <vector>

#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace sp_link
{
    bool LocalLevelSelector::init(int server_id)
    {
        if (!Popup::init(350, 240)) {return false;}

        this->server_id = server_id;

        setTitle(get_server_name(server_id) + " StartPos Link");

        // Create the scrollable list
        scroll = ScrollLayer::create(CCSize(310, 160));

        scroll->setPosition(175, 125);
        scroll->setStealingTouches(true);

        m_mainLayer->addChild(scroll);

        auto menu = CCMenu::create();

        menu->setPosition(0, 0);

        m_mainLayer->addChild(menu);

        auto sprite = ButtonSprite::create("Unlink Current");

        sprite->setScale(0.65f);

        unlink_button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(LocalLevelSelector::on_unlink)
        );

        unlink_button->setPosition(175, 25);

        menu->addChild(unlink_button);

        refresh_list();

        return true;
    }

    LocalLevelSelector* LocalLevelSelector::create(int server_id)
    {
        auto popup = new LocalLevelSelector();

        if (popup->init(server_id))
        {
            popup->autorelease();

            return popup;
        }

        delete popup;

        return nullptr;
    }

    void LocalLevelSelector::refresh_list()
    {
        scroll->m_contentLayer->removeAllChildren();

        auto links = get_links();

        auto entry = links.find(std::to_string(server_id));

        std::string linked_id;

        if (entry != links.end())
        {
            linked_id = entry->second;
        }

        auto levels = LocalLevelManager::get()->m_localLevels;

        std::vector<GJGameLevel*> linked_levels;
        std::vector<GJGameLevel*> copied_levels;
        std::vector<GJGameLevel*> other_levels;

        for (auto level : CCArrayExt<GJGameLevel*>(levels))
        {
            if (!linked_id.empty() && level->m_autoBackupID == linked_id)
            {
                linked_levels.push_back(level);
            }
            else if (is_copy(level, server_id))
            {
                copied_levels.push_back(level);
            }
            else
            {
                other_levels.push_back(level);
            }
        }

        float row_height = 35.f;
        float header_height = 25.f;

        float content_height = levels->count() * row_height;

        if (!linked_levels.empty()) {content_height += header_height;}
        if (!copied_levels.empty()) {content_height += header_height;}
        if (!other_levels.empty()) {content_height += header_height;}

        content_height = std::max(160.f, content_height);

        scroll->m_contentLayer->setContentSize(
            CCSize(310, content_height)
        );

        float y = content_height;

        add_level_group("Currently Linked", linked_levels, y, true);

        add_level_group("Copies of This Level", copied_levels, y, false);

        add_level_group("Other Local Levels", other_levels, y, false);

        scroll->scrollToTop();
    }

    void LocalLevelSelector::queue_refresh()
    {
        Loader::get()->queueInMainThread(
            [self = Ref<LocalLevelSelector>(this)]()
            {
                if (!self->getParent()) {return;}

                self->refresh_list();
            }
        );
    }

    void LocalLevelSelector::add_level_group(
        const std::string& title,
        const std::vector<GJGameLevel*>& levels,
        float& y,
        bool linked)
    {
        if (levels.empty()) {return;}

        float header_height = 25.f;
        float row_height = 35.f;

        auto label = CCLabelBMFont::create(
            title.c_str(),
            "goldFont.fnt"
        );

        label->setScale(0.6f);

        label->setPosition(155, y - header_height / 2);

        scroll->m_contentLayer->addChild(label);

        y -= header_height;

        for (auto level : levels)
        {
            add_level_row(level, y - row_height / 2, linked);

            y -= row_height;
        }
    }

    void LocalLevelSelector::add_level_row(GJGameLevel* level, float y, bool linked)
    {
        float row_height = 35.f;

        auto row = CCMenu::create();

        row->setContentSize(CCSize(310, row_height));
        row->ignoreAnchorPointForPosition(false);
        row->setAnchorPoint(CCPoint(0.5f, 0.5f));
        row->setPosition(155, y);

        // Level name
        auto label = CCLabelBMFont::create(
            level->m_levelName.c_str(),
            "bigFont.fnt"
        );

        label->limitLabelWidth(210, 0.5f, 0.1f);
        label->setAnchorPoint(CCPoint(0, 0.5f));
        label->setPosition(10, row_height / 2);

        if (linked)
        {
            label->setColor(ccc3(100, 255, 100));
        }
        else if (is_copy(level, server_id))
        {
            label->setColor(ccc3(255, 220, 80));
        }

        row->addChild(label);

        // Link or unlink button
        auto sprite = ButtonSprite::create(linked ? "Unlink" : "Link");

        sprite->setScale(0.6f);

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(LocalLevelSelector::on_link)
        );

        button->setUserObject(CCString::create(level->m_autoBackupID.c_str()));

        button->setEnabled(!level->m_autoBackupID.empty());

        button->setPosition(270, row_height / 2);

        row->addChild(button);

        scroll->m_contentLayer->addChild(row);
    }

    void LocalLevelSelector::on_link(CCObject* sender)
    {
        auto button = static_cast<CCMenuItemSpriteExtra*>(sender);

        auto local_id = static_cast<CCString*>(button->getUserObject());

        if (!local_id) {return;}

        auto links = get_links();

        auto entry = links.find(std::to_string(server_id));

        // Clicking the currently linked level unlinks it
        if (entry != links.end() && entry->second == local_id->getCString())
        {
            unlink_level(server_id);

            queue_refresh();

            return;
        }

        // Otherwise, link the selected level
        auto levels = LocalLevelManager::get()->m_localLevels;

        for (auto level : CCArrayExt<GJGameLevel*>(levels))
        {
            if (level->m_autoBackupID == local_id->getCString())
            {
                link_level(server_id, level);

                queue_refresh();

                return;
            }
        }
    }

    void LocalLevelSelector::on_unlink(CCObject* sender)
    {
        unlink_level(server_id);

        queue_refresh();
    }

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

        setTitle("Manage StartPos Links");

        // Create the scrollable list
        scroll = ScrollLayer::create(CCSize(310, 160));

        scroll->setPosition(175, 125);
        scroll->setStealingTouches(true);

        m_mainLayer->addChild(scroll);

        // Create the bottom menu
        auto menu = CCMenu::create();

        menu->setPosition(0, 0);

        m_mainLayer->addChild(menu);

        // Create the clear all button
        auto sprite = ButtonSprite::create("Clear All Links");

        sprite->setScale(0.65f);

        clear_button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(LinkManager::on_clear)
        );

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

        float content_height = std::max(
            160.f,
            links.size() * row_height
        );

        scroll->m_contentLayer->setContentSize(
            CCSize(310, content_height)
        );

        float y = content_height - row_height / 2;

        for (const auto& [server_id, local_id] : links)
        {
            add_link_row(server_id, local_id, y);

            y -= row_height;
        }

        if (links.empty())
        {
            auto label = CCLabelBMFont::create(
                "No Active Links",
                "bigFont.fnt"
            );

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

        auto row = CCMenu::create();

        row->setContentSize(CCSize(310, row_height));
        row->ignoreAnchorPointForPosition(false);
        row->setAnchorPoint(CCPoint(0.5f, 0.5f));
        row->setPosition(155, y);

        // Find the linked local level
        auto local_level = find_local_level(local_id);

        std::string local_name = local_level ? local_level->m_levelName.c_str() : "Missing Local Level";

        // Server level ID
        std::string server_name = get_server_name(std::stoi(server_id));

        std::string server_text = server_name + " (" + server_id + ")";

        auto server_label = CCLabelBMFont::create(
            server_text.c_str(),
            "bigFont.fnt"
        );

        server_label->limitLabelWidth(210, 0.45f, 0.1f);
        server_label->setAnchorPoint(CCPoint(0, 0.5f));
        server_label->setPosition(10, 28);

        row->addChild(server_label);

        // Local level name
        auto local_label = CCLabelBMFont::create(
            local_name.c_str(),
            "bigFont.fnt"
        );

        local_label->limitLabelWidth(210, 0.4f, 0.1f);
        local_label->setAnchorPoint(CCPoint(0, 0.5f));
        local_label->setPosition(10, 12);

        if (!local_level)
        {
            local_label->setColor(ccc3(255, 100, 100));
        }

        row->addChild(local_label);

        // Unlink button
        auto sprite = ButtonSprite::create("Unlink");

        sprite->setScale(0.6f);

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(LinkManager::on_unlink)
        );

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

        unlink_level(std::stoi(server_id->getCString()));

        queue_refresh();
    }

    void LinkManager::on_clear(CCObject* sender)
    {
        createQuickPopup(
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
    }
}