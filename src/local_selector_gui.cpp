#include "local_selector.hpp"
#include "sp_link.hpp"

#include <vector>

#include <Geode/Geode.hpp>
#include <Geode/ui/General.hpp>

using namespace geode::prelude;

namespace sp_link {

    bool LocalLevelSelector::init(int serverID) {
        if (!Popup::init(350, 240)) {return false;} 

        this->serverID = serverID;
        selectedFolder = Mod::get()->getSavedValue<int>("selected-folder", 0);

        loadFolders();

        setID("local-selector-popup"_spr);
        setTitle(getServerName(serverID) + " StartPos Links");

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

        auto folderMenu = CCMenu::create(); 
        folderMenu->setID("folder-menu"_spr);
        folderMenu->setPosition(175, 190);
        m_mainLayer->addChild(folderMenu);

        folderLabel = CCLabelBMFont::create("All Folders", "bigFont.fnt"); 
        folderLabel->setID("folder-label"_spr);
        folderLabel->setScale(0.5f);
        folderLabel->setPosition(0, 0);
        folderMenu->addChild(folderLabel);

        auto leftSprite = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"); 
        leftSprite->setID("previous-folder-icon"_spr);
        leftSprite->setScale(0.5f);

        auto rightSprite = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        rightSprite->setID("next-folder-icon"_spr);
        rightSprite->setScale(0.5f);
        rightSprite->setFlipX(true);

        auto leftButton = CCMenuItemExt::createSpriteExtra(leftSprite,
            [this](CCMenuItemSpriteExtra*) {
                this->changeFolder(-1);
            });

        leftButton->setID("previous-folder-button"_spr);
        leftButton->setPosition(-85, 0);
        folderMenu->addChild(leftButton);

        auto rightButton = CCMenuItemExt::createSpriteExtra(rightSprite,
            [this](CCMenuItemSpriteExtra*) {
                this->changeFolder(1);
            }); 

        rightButton->setID("next-folder-button"_spr);
        rightButton->setPosition(85, 0);
        folderMenu->addChild(rightButton);

        updateFolderLabel();

        auto bottomMenu = CCMenu::create(); 
        bottomMenu->setID("local-selector-bottom-menu"_spr);
        bottomMenu->setPosition(0, 0);
        m_mainLayer->addChild(bottomMenu);

        unlinkSprite = ButtonSprite::create("Unlink Level"); 
        unlinkSprite->setID("unlink-current-sprite"_spr);
        unlinkSprite->setScale(0.65f);

        unlinkButton = CCMenuItemExt::createSpriteExtra(unlinkSprite,
            [this](CCMenuItemSpriteExtra*) {
                unlinkLevel(this->serverID);
                this->refreshList();
            });
        
        unlinkButton->setID("unlink-current-button"_spr);
        unlinkButton->setPosition(175, 25);
        bottomMenu->addChild(unlinkButton);

        auto copySprite = CCSprite::createWithSpriteFrameName("GJ_duplicateBtn_001.png");
        copySprite->setID("create-copy-sprite"_spr);
        copySprite->setScale(0.7f);

        auto copyButton = CCMenuItemExt::createSpriteExtra(copySprite,
            [this](CCMenuItemSpriteExtra*) {
                auto popup = createQuickPopup("Copy Level",
                    "Create a local copy of this level and link it?", "Cancel", "Copy",
                    [self = Ref<LocalLevelSelector>(this)](FLAlertLayer* popup, bool confirmed) {
                        if (!confirmed) {return;}
                        self->onCopy();
                    });

                popup->setID("copy-confirmation-popup"_spr);
            });

        copyButton->setID("create-copy-button"_spr);
        copyButton->setPosition(320, 25);
        bottomMenu->addChild(copyButton);

        if (Mod::get()->getSettingValue<bool>("editor-shortcut")) {
            editSprite = CCSprite::createWithSpriteFrameName("GJ_editBtn_001.png");
            editSprite->setID("edit-linked-copy-sprite"_spr);
            editSprite->setScale(0.4f);

            editButton = CCMenuItemExt::createSpriteExtra(editSprite,
                [this](CCMenuItemSpriteExtra* sender) {
                    if (!getLinkedLevel(this->serverID)) {return;}
                    onClose(sender);
                    editLinked(this->serverID);
                });

            editButton->setID("edit-linked-copy-button"_spr);
            editButton->setPosition(30, 25);
            bottomMenu->addChild(editButton);
        }

        refreshList();
        return true;
    }

    void LocalLevelSelector::addLevelGroup(const std::string& title, const std::vector<GJGameLevel*>& levels, 
            float& y, bool linked, bool linkSaved, const std::string& groupID) {

        if (levels.empty() && (!linked || !linkSaved)) {
            return;
        }

        auto label = CCLabelBMFont::create(title.c_str(), "goldFont.fnt");
        label->setID(groupID);
        label->setScale(0.6f);
        label->setPosition(155, y - headerHeight / 2);
        scroll->m_contentLayer->addChild(label);

        y -= headerHeight;
        if (levels.empty()) {
            addLevelRow(nullptr, y - rowHeight / 2, linked);
            y -= rowHeight;
        }
        else {
            for (auto level : levels) {
                addLevelRow(level, y - rowHeight / 2, linked);
                y -= rowHeight;
            }
        }
    }

    void LocalLevelSelector::addLevelRow(GJGameLevel* level, float y, bool linked) {
        std::string rowID = "local-level-row"_spr;

        if (level && !level->m_autoBackupID.empty()) {
            rowID += "-" + std::string(level->m_autoBackupID.c_str());
        }
        else {
            rowID += "-" + std::to_string(static_cast<int>(y));
        }

        auto row = CCMenu::create();
        row->setID(rowID);
        row->setContentSize(CCSize(310, rowHeight));
        row->ignoreAnchorPointForPosition(false);
        row->setPosition(155, y);
        scroll->m_contentLayer->addChild(row);

        auto color = ccc4(0, 0, 0, 40);
        if (linked) {
            color = ccc4(40, 180, 40, 65);
        }
        else if (isCopy(level, serverID)) {
            color = ccc4(200, 160, 0, 30);
        }
        
        auto background = CCLayerColor::create(color, 306.f, rowHeight - 2.f);
        background->setID(rowID + "-background");
        background->ignoreAnchorPointForPosition(false);
        background->setPosition(row->getPosition());
        scroll->m_contentLayer->addChild(background, -1);

        auto separator = CCLayerColor::create(ccc4(255, 255, 255, 35), 300.f, 1.f);
        separator->setID(rowID + "-separator");
        separator->ignoreAnchorPointForPosition(false);
        separator->setPosition(155, y - rowHeight / 2);
        scroll->m_contentLayer->addChild(separator);

        CCLabelBMFont* label = nullptr;
        if (!level) {
            label = CCLabelBMFont::create("Missing Local Level", "bigFont.fnt");
            label->setColor(ccc3(255, 100, 100));
        }
        else {
            label = CCLabelBMFont::create(level->m_levelName.c_str(), "bigFont.fnt");

            if (linked) {
                label->setColor(ccc3(100, 255, 100));
            }
            else if (isCopy(level, serverID)) {
                label->setColor(ccc3(255, 220, 80));
            }
        }

        label->setID("level-name-label"_spr);
        label->limitLabelWidth(210, 0.5f, 0.1f);
        label->setAnchorPoint(CCPoint(0, 0.5f));
        label->setPosition(10, rowHeight / 2);
        row->addChild(label);

        auto sprite = ButtonSprite::create(linked ? "Unlink" : "Link");
        sprite->setID("row-action-sprite"_spr);
        sprite->setScale(0.6f);

        CCMenuItemSpriteExtra* button = nullptr;
        if (linked) {
            button = CCMenuItemExt::createSpriteExtra(sprite,
                [this](CCMenuItemSpriteExtra*) {
                    unlinkLevel(this->serverID);
                    this->refreshList();
                });
        }
        else {
            button = CCMenuItemExt::createSpriteExtra(sprite,
                [this, level](CCMenuItemSpriteExtra*) 
                {
                    linkLevel(this->serverID, level);
                    this->refreshList();
                });
        }

        button->setID("row-action-button"_spr);
        button->setPosition(270, rowHeight / 2);
        row->addChild(button);
    }
}