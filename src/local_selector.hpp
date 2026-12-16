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

        Label* folderLabel = nullptr;

        ScrollLayer* scroll = nullptr;

        Button* unlinkButton = nullptr;
        ButtonSprite* unlinkSprite = nullptr;

        Button* editButton = nullptr;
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

        void onCopy();

    public:
        static LocalLevelSelector* create(int serverID);

        void onClose(CCObject* sender) override;

        std::function<void()> beforeClose;
    };
}