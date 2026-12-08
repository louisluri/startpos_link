#include "local_selector.hpp"
#include "sp_link.hpp"

#include <algorithm>
#include <vector>

#include <Geode/Geode.hpp>
#include <Geode/ui/General.hpp>

using namespace geode::prelude;

namespace sp_link
{
    bool LocalLevelSelector::init(int server_id)
    {
        if (!Popup::init(350, 240)) {return false;} 
        
        setID("local-selector-popup"_spr);

        this->server_id = server_id;

        this->selected_folder = Mod::get()->getSavedValue<int>("selected-folder", 0);

        load_folders();

        setTitle(get_server_name(server_id) + " StartPos Links");

        // Create the scrollable list
        scroll = ScrollLayer::create(CCSize(310, 130)); 
        
        scroll->setID("local-selector-scroll"_spr); 
        scroll->m_contentLayer->setID("local-selector-content"_spr);

        scroll->setPosition(175, 105);
        scroll->setStealingTouches(true);

        auto background = CCLayerColor::create(
            ccc4(0, 0, 0, 65),
            scroll->getContentSize().width,
            scroll->getContentSize().height
        ); 
        
        background->setID("local-selector-list-background"_spr);

        background->ignoreAnchorPointForPosition(false);
        background->setAnchorPoint(CCPoint(0.5f, 0.5f));
        background->setPosition(scroll->getPosition());

        m_mainLayer->addChild(background);

        m_mainLayer->addChild(scroll);

        // add borders
        auto borders = ListBorders::create(); 
        
        borders->setID("local-selector-list-borders"_spr);

        borders->setContentSize(scroll->getContentSize());
        borders->setPosition(scroll->getPosition());

        m_mainLayer->addChild(borders);

        auto folder_menu = CCMenu::create(); 
        
        folder_menu->setID("folder-menu"_spr);

        folder_menu->setPosition(175, 190);

        m_mainLayer->addChild(folder_menu);

        folder_label = CCLabelBMFont::create("All Folders", "bigFont.fnt"); 
        
        folder_label->setID("folder-label"_spr);

        folder_label->setScale(0.5f);

        folder_label->setPosition(0, 0);

        folder_menu->addChild(folder_label);

        auto left_sprite = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"); 
        left_sprite->setID("previous-folder-icon"_spr);

        auto right_sprite = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"); 
        right_sprite->setID("next-folder-icon"_spr);

        left_sprite->setScale(0.5f);
        right_sprite->setScale(0.5f);

        right_sprite->setFlipX(true);

        auto left_button = CCMenuItemSpriteExtra::create(
            left_sprite, this,
            menu_selector(LocalLevelSelector::on_previous_folder)
        ); 
        
        left_button->setID("previous-folder-button"_spr);

        auto right_button = CCMenuItemSpriteExtra::create(
            right_sprite, this,
            menu_selector(LocalLevelSelector::on_next_folder)
        ); 
        
        right_button->setID("next-folder-button"_spr);

        left_button->setPosition(-85, 0);
        right_button->setPosition(85, 0);

        folder_menu->addChild(left_button);
        folder_menu->addChild(right_button);

        update_folder_label();

        auto menu = CCMenu::create(); 
        
        menu->setID("local-selector-bottom-menu"_spr);

        menu->setPosition(0, 0);

        m_mainLayer->addChild(menu);

        auto sprite = ButtonSprite::create("Unlink Current"); 
        
        sprite->setID("unlink-current-sprite"_spr);

        sprite->setScale(0.65f);

        unlink_button = CCMenuItemSpriteExtra::create(
            sprite, this,
            menu_selector(LocalLevelSelector::on_unlink)
        ); 
        
        unlink_button->setID("unlink-current-button"_spr);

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

        bool link_saved = entry != links.end();

        std::string linked_id;

        if (link_saved) {linked_id = entry->second;}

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
            else if (selected_folder != 0 && level->m_levelFolder != selected_folder) 
            {
                continue;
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

        float content_height = (linked_levels.size() + copied_levels.size() + other_levels.size()) * row_height;

        if (link_saved && linked_levels.empty()) {content_height += row_height;}
        if (link_saved || !linked_levels.empty()) {content_height += header_height;}
        if (!copied_levels.empty()) {content_height += header_height;}
        if (!other_levels.empty()) {content_height += header_height;}

        content_height = std::max(130.f, content_height);

        scroll->m_contentLayer->setContentSize(CCSize(310, content_height));

        float y = content_height;

        add_level_group("Currently Linked", linked_levels, y, true, link_saved, "linked-group-header"_spr);
        add_level_group("Copies of This Level", copied_levels, y, false, link_saved, "copies-group-header"_spr);
        add_level_group("Other Local Levels", other_levels, y, false, link_saved, "other-levels-group-header"_spr);

        if (!link_saved && linked_levels.empty() && copied_levels.empty() && other_levels.empty())
        {
            auto label = CCLabelBMFont::create("No Levels Found", "bigFont.fnt");

            label->setID("local-selector-empty-label"_spr);

            label->setScale(0.5f);

            label->setPosition(155, 65);

            scroll->m_contentLayer->addChild(label);
        }

        unlink_button->setEnabled(link_saved);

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
        float& y, bool linked, bool link_saved,
        const std::string& group_id)
    {
        if (levels.empty()) 
        {
            if (!linked || !link_saved) {return;}
        }

        float header_height = 25.f;
        float row_height = 35.f;

        auto label = CCLabelBMFont::create(title.c_str(), "goldFont.fnt");

        label->setID(group_id);

        label->setScale(0.6f);

        label->setPosition(155, y - header_height / 2);

        scroll->m_contentLayer->addChild(label);

        y -= header_height;

        if (levels.empty())
        {
            add_level_row(nullptr, y - row_height / 2, linked);

            y -= row_height;
        }
        else
        {
            for (auto level : levels)
            {
                add_level_row(level, y - row_height / 2, linked);

                y -= row_height;
            }
        }
    }

    void LocalLevelSelector::add_level_row(GJGameLevel* level, float y, bool linked)
    {
        float row_height = 35.f;

        std::string row_id = "local-level-row"_spr;

        if (level && !level->m_autoBackupID.empty())
        {
            row_id += "-" + std::string(level->m_autoBackupID.c_str());
        }
        else
        {
            row_id += "-" + std::to_string(static_cast<int>(y));
        }

        auto row = CCMenu::create();

        row->setID(row_id);

        row->setContentSize(CCSize(310, row_height));
        row->ignoreAnchorPointForPosition(false);
        row->setAnchorPoint(CCPoint(0.5f, 0.5f));
        row->setPosition(155, y);

        // add bg
        auto color = ccc4(0, 0, 0, 40);

        if (linked)
        {
            color = ccc4(40, 180, 40, 65);
        }
        else if (is_copy(level, server_id))
        {
            color = ccc4(200, 160, 0, 30);
        }
        
        auto background = CCLayerColor::create(
            color,
            306.f,
            row_height - 2.f
        );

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

        // Level name
        CCLabelBMFont* label = nullptr;

        if (!level)
        {
            label = CCLabelBMFont::create("Missing Local Level", "bigFont.fnt");

            label->setColor(ccc3(255, 100, 100));
        }
        else
        {
            label = CCLabelBMFont::create(level->m_levelName.c_str(), "bigFont.fnt");

            if (linked)
            {
                label->setColor(ccc3(100, 255, 100));
            }
            else if (is_copy(level, server_id))
            {
                label->setColor(ccc3(255, 220, 80));
            }
        }

        label->setID("level-name-label"_spr);

        label->limitLabelWidth(210, 0.5f, 0.1f);
        label->setAnchorPoint(CCPoint(0, 0.5f));
        label->setPosition(10, row_height / 2);

        row->addChild(label);

        // Link or unlink button
        auto sprite = ButtonSprite::create(linked ? "Unlink" : "Link");

        sprite->setID("row-action-sprite"_spr);

        sprite->setScale(0.6f);

        CCMenuItemSpriteExtra* button = nullptr;
        
        if (linked)
        {
            button = CCMenuItemSpriteExtra::create(
                sprite, this,
                menu_selector(LocalLevelSelector::on_unlink)
            );
        }
        else
        {
            button = CCMenuItemSpriteExtra::create(
                sprite, this,
                menu_selector(LocalLevelSelector::on_link)
            );
        }

        button->setID("row-action-button"_spr);

        if (level)
        {
            button->setUserObject(CCString::create(level->m_autoBackupID.c_str()));
            button->setEnabled(!level->m_autoBackupID.empty());
        }

        button->setPosition(270, row_height / 2);

        row->addChild(button);

        scroll->m_contentLayer->addChild(row);
    }

    void LocalLevelSelector::on_link(CCObject* sender)
    {
        auto button = static_cast<CCMenuItemSpriteExtra*>(sender);
        auto local_id = static_cast<CCString*>(button->getUserObject());

        if (!local_id) {return;}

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

    void LocalLevelSelector::load_folders()
    {
        folders.clear();

        folders.push_back(0);

        auto levels = LocalLevelManager::get()->m_localLevels;

        for (auto level : CCArrayExt<GJGameLevel*>(levels))
        {
            int folder = level->m_levelFolder;

            if (std::find(folders.begin(), folders.end(), folder) == folders.end())
            {
                folders.push_back(folder);
            }
        }

        std::sort(folders.begin(), folders.end());

        if (std::find(folders.begin(), folders.end(), selected_folder) == folders.end())
        {
            selected_folder = 0;
        }
    }

    void LocalLevelSelector::update_folder_label()
    {
        std::string text;

        if (selected_folder == 0)
        {
            text = "All Folders";
        }
        else
        {
            std::string name = GameLevelManager::get()->getFolderName(selected_folder, true);

            if (name.empty())
            {
                text = "Folder " + std::to_string(selected_folder);
            }
            else
            {
                text = std::to_string(selected_folder) + ": " + name;
            }
        }

        folder_label->setString(text.c_str());

        folder_label->limitLabelWidth(140, 0.5f, 0.1f);
    }

    void LocalLevelSelector::change_folder(int direction)
    {
        if (folders.empty()) {return;}

        auto entry = std::find(folders.begin(), folders.end(), selected_folder);

        if (entry == folders.end()) {return;}

        int index = entry - folders.begin();

        int count = static_cast<int>(folders.size());

        index = (index + direction + count) % count;

        selected_folder = folders[index];

        Mod::get()->setSavedValue("selected-folder", selected_folder);

        update_folder_label();

        queue_refresh();
    }

    void LocalLevelSelector::on_next_folder(CCObject* sender)
    {
        change_folder(1);
    }

    void LocalLevelSelector::on_previous_folder(CCObject* sender)
    {
        change_folder(-1);
    }

    void LocalLevelSelector::onClose(CCObject* sender)
    {
        if (on_close) {on_close();}

        Popup::onClose(sender);
    }
}