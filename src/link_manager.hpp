#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

namespace sp_link
{
    class LinkManager : public Popup
    {
    protected:

        ScrollLayer* scroll = nullptr;

        CCMenuItemSpriteExtra* clear_button = nullptr;

        float row_height = 40.f;

        bool init();

        void refresh_list();

        void queue_refresh();

        void add_link_row(const std::string& server_id, const std::string& local_id, float y);

        void on_unlink(CCObject* sender);

        void on_clear(CCObject* sender);

    public:

        static LinkManager* create();
    };
}