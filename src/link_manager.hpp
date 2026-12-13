#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

namespace sp_link {

    class LinkManager : public Popup {
        
    protected:
        ScrollLayer* scroll = nullptr;

        CCMenuItemSpriteExtra* clearButton = nullptr;

        float rowHeight = 40.f;

        bool init();

        void refreshList();

        void addLinkRow(const std::string& serverID, const std::string& localID, float y);

    public:
        static LinkManager* create();
    };
}