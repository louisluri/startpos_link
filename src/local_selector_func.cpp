#include "local_selector.hpp"
#include "sp_link.hpp"

#include <algorithm>
#include <vector>

#include <Geode/Geode.hpp>
#include <Geode/ui/General.hpp>

using namespace geode::prelude;

namespace sp_link {

    LocalLevelSelector* LocalLevelSelector::create(int serverID) {
        auto popup = new LocalLevelSelector();
        if (popup->init(serverID)) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }

    void LocalLevelSelector::refreshList() {
        scroll->m_contentLayer->removeAllChildren();

        auto links = getLinks();
        auto entry = links.find(std::to_string(serverID));
        bool linkSaved = entry != links.end();
        std::string linkedID;
        if (linkSaved) {linkedID = entry->second;}

        auto levels = LocalLevelManager::get()->m_localLevels;

        std::vector<GJGameLevel*> linkedLevels;
        std::vector<GJGameLevel*> copiedLevels;
        std::vector<GJGameLevel*> otherLevels;

        for (auto level : CCArrayExt<GJGameLevel*>(levels)) {
            if (level->m_autoBackupID == linkedID) {
                linkedLevels.push_back(level);
            }
            else if (selectedFolder != 0 && level->m_levelFolder != selectedFolder) {
                continue;
            }
            else if (isCopy(level, serverID)) {
                copiedLevels.push_back(level);
            }
            else {
                otherLevels.push_back(level);
            }
        }

        float contentHeight = (linkedLevels.size() + copiedLevels.size() + otherLevels.size()) * rowHeight;

        if (linkSaved && linkedLevels.empty()) {contentHeight += rowHeight;}
        if (linkSaved || !linkedLevels.empty()) {contentHeight += headerHeight;}
        if (!copiedLevels.empty()) {contentHeight += headerHeight;}
        if (!otherLevels.empty()) {contentHeight += headerHeight;}

        contentHeight = std::max(130.f, contentHeight);

        scroll->m_contentLayer->setContentSize(CCSize(310, contentHeight));

        float y = contentHeight;

        addLevelGroup("Currently Linked", linkedLevels, y, true, linkSaved, "linked-group-header"_spr);
        addLevelGroup("Copies of This Level", copiedLevels, y, false, linkSaved, "copies-group-header"_spr);
        addLevelGroup("Other Local Levels", otherLevels, y, false, linkSaved, "other-levels-group-header"_spr);

        if (!linkSaved && linkedLevels.empty() && copiedLevels.empty() && otherLevels.empty()) {
            auto label = Label::create("No Levels Found", "bigFont.fnt");
            label->setID("local-selector-empty-label"_spr);
            label->setScale(0.5f);
            label->setPosition(155, 65);
            scroll->m_contentLayer->addChild(label);
        }

        if (editButton) {
            bool linked = sp_link::getLinkedLevel(serverID) != nullptr;
            editButton->setEnabled(linked);
            editSprite->setColor(linked ? ccc3(255, 255, 255) : ccc3(100, 100, 100));
        }

        unlinkButton->setEnabled(linkSaved);
        auto unlinkColor = linkSaved ? ccc3(255, 255, 255) : ccc3(100, 100, 100);
        unlinkSprite->m_BGSprite->setColor(unlinkColor);
        unlinkSprite->m_label->setColor(unlinkColor);

        scroll->scrollToTop();
    }

    void LocalLevelSelector::loadFolders() {
        folders.clear();
        folders.push_back(0);

        auto levels = LocalLevelManager::get()->m_localLevels;
        for (auto level : CCArrayExt<GJGameLevel*>(levels)) {
            int folder = level->m_levelFolder;
            if (std::find(folders.begin(), folders.end(), folder) == folders.end()) {
                folders.push_back(folder);
            }
        }

        std::sort(folders.begin(), folders.end());

        if (std::find(folders.begin(), folders.end(), selectedFolder) == folders.end()) {
            selectedFolder = 0;
            Mod::get()->setSavedValue("selected-folder", 0);
        }
    }

    void LocalLevelSelector::updateFolderLabel() {
        std::string text;

        if (selectedFolder == 0) {
            text = "All Folders";
        }
        else {
            std::string name = GameLevelManager::get()->getFolderName(selectedFolder, true);
            if (name.empty()) {
                text = "Folder " + std::to_string(selectedFolder);
            }
            else {
                text = std::to_string(selectedFolder) + ": " + name;
            }
        }

        folderLabel->setString(text.c_str());
        folderLabel->setLimitLabelWidth(140, 0.5f, 0.1f);
    }

    void LocalLevelSelector::changeFolder(int direction) {
        auto entry = std::find(folders.begin(), folders.end(), selectedFolder);
        if (entry == folders.end()) {return;}
        int index = entry - folders.begin();
        int count = static_cast<int>(folders.size());
        index = (index + direction + count) % count;

        selectedFolder = folders[index];
        Mod::get()->setSavedValue("selected-folder", selectedFolder);
        updateFolderLabel();
        refreshList();
    }

    void LocalLevelSelector::onClose(CCObject* sender) {
        if (beforeClose) {beforeClose();}
        Popup::onClose(sender);
    }

    void LocalLevelSelector::onCopy() {
        auto serverLevel = GameLevelManager::get()->getSavedLevel(serverID);
        auto localLevel = GameLevelManager::get()->createNewLevel();
        localLevel->copyLevelInfo(serverLevel);
        // m_originalLevel is not set within copyLevelInfo, 
        // but should be set for identifying copys
        localLevel->m_originalLevel = serverLevel->m_levelID;
        
        loadFolders();
        linkLevel(serverID, localLevel);
        refreshList();
    }
}