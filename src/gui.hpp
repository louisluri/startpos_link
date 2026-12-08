#pragma once

#include <vector>

#include <Geode/Geode.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

namespace sp_link
{
    class LocalLevelSelector : public Popup
    {
    protected:

        int server_id;

        ScrollLayer* scroll = nullptr;

        CCMenuItemSpriteExtra* unlink_button = nullptr;

        bool init(int server_id);

        void refresh_list();

        void queue_refresh();

        void add_level_group(const std::string& title, 
                            const std::vector<GJGameLevel*>& levels,
                            float& y, bool linked);

        void add_level_row(GJGameLevel* level, float y, bool linked);

        void on_link(CCObject* sender);

        void on_unlink(CCObject* sender);

    public:

        static LocalLevelSelector* create(int server_id);
    };

    class LinkManager : public Popup
    {
    protected:

        ScrollLayer* scroll = nullptr;

        CCMenuItemSpriteExtra* clear_button = nullptr;

        bool init();

        void refresh_list();

        void queue_refresh();

        void add_link_row(
            const std::string& server_id,
            const std::string& local_id,
            float y
        );

        void on_unlink(CCObject* sender);

        void on_clear(CCObject* sender);

    public:

        static LinkManager* create();
    };
}