#include "local_selector.hpp"
#include "sp_link.hpp"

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

        scroll = ScrollLayer::create(CCSize(310, 130)); 
        
        scroll->setID("local-selector-scroll"_spr); 
        scroll->m_contentLayer->setID("local-selector-content"_spr);
        scroll->setPosition(175, 105);
        scroll->setStealingTouches(true);

        auto background = CCLayerColor::create(ccc4(0, 0, 0, 65), scroll->getContentSize().width,
            scroll->getContentSize().height); 
        
        background->setID("local-selector-list-background"_spr);
        background->ignoreAnchorPointForPosition(false);
        background->setPosition(scroll->getPosition());

        m_mainLayer->addChild(background);
        m_mainLayer->addChild(scroll);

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
        auto right_sprite = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");

        left_sprite->setID("previous-folder-icon"_spr);
        right_sprite->setID("next-folder-icon"_spr);

        left_sprite->setScale(0.5f);
        right_sprite->setScale(0.5f);

        right_sprite->setFlipX(true);

        auto left_button = CCMenuItemExt::createSpriteExtra(left_sprite,
            [this](CCMenuItemSpriteExtra*) 
            {
                this->change_folder(-1);
            }
        );

        auto right_button = CCMenuItemExt::createSpriteExtra(right_sprite,
            [this](CCMenuItemSpriteExtra*) 
            {
                this->change_folder(1);
            }
        ); 
        
        left_button->setID("previous-folder-button"_spr);
        right_button->setID("next-folder-button"_spr);

        left_button->setPosition(-85, 0);
        right_button->setPosition(85, 0);

        folder_menu->addChild(left_button);
        folder_menu->addChild(right_button);

        update_folder_label();

        auto bottom_menu = CCMenu::create(); 
        
        bottom_menu->setID("local-selector-bottom-menu"_spr);
        bottom_menu->setPosition(0, 0);

        m_mainLayer->addChild(bottom_menu);

        unlink_sprite = ButtonSprite::create("Unlink Level"); 
        
        unlink_sprite->setID("unlink-current-sprite"_spr);
        unlink_sprite->setScale(0.65f);

        unlink_button = CCMenuItemExt::createSpriteExtra(unlink_sprite,
            [this](CCMenuItemSpriteExtra*) 
            {
                unlink_level(this->server_id);
                this->refresh_list();
            }
        );
        
        unlink_button->setID("unlink-current-button"_spr);
        unlink_button->setPosition(175, 25);

        bottom_menu->addChild(unlink_button);

        auto copy_sprite = CCSprite::createWithSpriteFrameName("GJ_duplicateBtn_001.png");

        copy_sprite->setID("create-copy-sprite"_spr);
        copy_sprite->setScale(0.7f);

        auto copy_button = CCMenuItemExt::createSpriteExtra(copy_sprite,
            [this](CCMenuItemSpriteExtra*) 
            {
                auto popup = createQuickPopup("Copy Level",
                    "Create a local copy of this level and link it?", "Cancel", "Copy",
                    [self = Ref<LocalLevelSelector>(this)](FLAlertLayer* popup, bool confirmed)
                    {
                        if (!confirmed) {return;}

                        self->on_copy();
                    }
                );

                popup->setID("copy-confirmation-popup"_spr);
            }
        );

        copy_button->setID("create-copy-button"_spr);
        copy_button->setPosition(320, 25);

        bottom_menu->addChild(copy_button);

        if (Mod::get()->getSettingValue<bool>("editor-shortcut"))
        {
            edit_sprite = CCSprite::createWithSpriteFrameName("GJ_editBtn_001.png");

            edit_sprite->setID("edit-linked-copy-sprite"_spr);
            edit_sprite->setScale(0.4f);

            edit_button = CCMenuItemExt::createSpriteExtra(edit_sprite,
                [this](CCMenuItemSpriteExtra* sender) 
                {
                    if (!get_linked_level(this->server_id)) {return;}

                    onClose(sender);

                    edit_linked(this->server_id);
                }
            );

            edit_button->setID("edit-linked-copy-button"_spr);
            edit_button->setPosition(30, 25);

            bottom_menu->addChild(edit_button);
        }

        refresh_list();

        return true;
    }

    void LocalLevelSelector::add_level_group(const std::string& title,
        const std::vector<GJGameLevel*>& levels, float& y, bool linked, bool link_saved,
        const std::string& group_id)
    {
        if (levels.empty()) 
        {
            if (!linked || !link_saved) {return;}
        }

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
        row->setPosition(155, y);

        auto color = ccc4(0, 0, 0, 40);
        if (linked)
        {
            color = ccc4(40, 180, 40, 65);
        }
        else if (is_copy(level, server_id))
        {
            color = ccc4(200, 160, 0, 30);
        }
        
        auto background = CCLayerColor::create(color, 306.f, row_height - 2.f);

        background->setID(row_id + "-background");
        background->ignoreAnchorPointForPosition(false);
        background->setPosition(row->getPosition());

        scroll->m_contentLayer->addChild(background, -1);

        auto separator = CCLayerColor::create(ccc4(255, 255, 255, 35), 300.f, 1.f);

        separator->setID(row_id + "-separator");
        separator->ignoreAnchorPointForPosition(false);
        separator->setPosition(155, y - row_height / 2);

        scroll->m_contentLayer->addChild(separator);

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

        auto sprite = ButtonSprite::create(linked ? "Unlink" : "Link");

        sprite->setID("row-action-sprite"_spr);
        sprite->setScale(0.6f);

        CCMenuItemSpriteExtra* button = nullptr;
        if (linked)
        {
            button = CCMenuItemExt::createSpriteExtra(sprite,
                [this](CCMenuItemSpriteExtra*) 
                {
                    unlink_level(this->server_id);
                    this->refresh_list();
                }
            );
        }
        else
        {
            button = CCMenuItemExt::createSpriteExtra(sprite,
                [this, level](CCMenuItemSpriteExtra*) 
                {
                    link_level(this->server_id, level);
                    this->refresh_list();
                }
            );
        }

        button->setID("row-action-button"_spr);
        button->setPosition(270, row_height / 2);

        row->addChild(button);

        scroll->m_contentLayer->addChild(row);
    }
}