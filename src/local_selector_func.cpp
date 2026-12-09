#include "local_selector.hpp"
#include "sp_link.hpp"

#include <algorithm>
#include <vector>

#include <Geode/Geode.hpp>
#include <Geode/ui/General.hpp>
#include <Geode/binding/EditLevelLayer.hpp>

using namespace geode::prelude;

namespace sp_link
{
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

        if (edit_button)
        {
            bool linked = sp_link::get_linked_level(server_id) != nullptr;
            edit_button->setEnabled(linked);
            edit_sprite->setColor(linked ? ccc3(255, 255, 255) : ccc3(100, 100, 100));
        }

        unlink_button->setEnabled(link_saved);

        auto unlink_color = link_saved ? ccc3(255, 255, 255) : ccc3(100, 100, 100);
        unlink_sprite->m_BGSprite->setColor(unlink_color);
        unlink_sprite->m_label->setColor(unlink_color);

        scroll->scrollToTop();
    }

    void LocalLevelSelector::queue_refresh()
    {
        Loader::get()->queueInMainThread([self = Ref<LocalLevelSelector>(this)]()
            {
                if (!self->getParent()) {return;}

                self->refresh_list();
            }
        );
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

    void LocalLevelSelector::on_copy(CCObject* sender)
    {
        auto server_level = GameLevelManager::get()->getSavedLevel(server_id);

        if (!server_level || server_level->m_levelString.empty()) {return;}

        auto local_level = GameLevelManager::get()->createNewLevel();

        if (!local_level) {return;}

        local_level->copyLevelInfo(server_level);

        local_level->m_originalLevel = server_level->m_levelID;

        load_folders();

        link_level(server_id, local_level);

        queue_refresh();
    }

    void LocalLevelSelector::on_confirm_copy(CCObject* sender)
    {
        auto popup = createQuickPopup("Copy Level",
            "Create a local copy of this level and link it?", "Cancel", "Copy",
            [self = Ref<LocalLevelSelector>(this)](FLAlertLayer* popup, bool confirmed)
            {
                if (!confirmed) {return;}

                self->on_copy(nullptr);
            }
        );

        popup->setID("copy-confirmation-popup"_spr);
    }

    void LocalLevelSelector::on_edit_linked(CCObject* sender)
    {
        if (!get_linked_level(server_id)) {return;}

        int id = server_id;

        onClose(sender);

        Loader::get()->queueInMainThread([id]()
            {
                auto local_level = get_linked_level(id);

                if (!local_level) {return;}

                auto layer = EditLevelLayer::create(local_level);

                if (!layer) {return;}

                sp_link::pending_edit_id = id;

                layer->onEdit(nullptr);
            }
        );
    }
}