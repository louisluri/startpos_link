#pragma once

#include <vector>
#include <functional>

#include <Geode/Geode.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

namespace sp_link {

    class LocalLevelSelector : public Popup {

    protected:
        int serverID;
        int selectedFolder = 0;

        std::vector<int> folders;

        CCLabelBMFont* folderLabel = nullptr;

        ScrollLayer* scroll = nullptr;

        CCMenuItemSpriteExtra* unlinkButton = nullptr;
        ButtonSprite* unlinkSprite = nullptr;

        CCMenuItemSpriteExtra* editButton = nullptr;
        CCSprite* editSprite = nullptr;

        float rowHeight = 35.f;
        float headerHeight = 25.f;

        // GUI
        bool init(int serverID);

        void addLevelGroup(const std::string& title, const std::vector<GJGameLevel*>& levels,
            float& y, bool linked, bool linkSaved, const std::string& groupID);

        void addLevelRow(GJGameLevel* level, float y, bool linked);

        // FUNC
        void refreshList();

        void loadFolders();

        void updateFolderLabel();

        void changeFolder(int direction);

        void onClose(CCObject* sender) override;

        void onCopy();

    public:
        static LocalLevelSelector* create(int serverID);

        std::function<void()> uponClose;
    };
}