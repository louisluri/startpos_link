#pragma once

#include <vector>
#include <functional>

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

        int selected_folder = 0;

        std::vector<int> folders;

        CCLabelBMFont* folder_label = nullptr;

        ScrollLayer* scroll = nullptr;

        CCMenuItemSpriteExtra* unlink_button = nullptr;
        ButtonSprite* unlink_sprite = nullptr;

        CCMenuItemSpriteExtra* edit_button = nullptr;
        CCSprite* edit_sprite = nullptr;

        float row_height = 35.f;
        float header_height = 25.f;

        // GUI
        bool init(int server_id);

        void add_level_group(const std::string& title, const std::vector<GJGameLevel*>& levels,
            float& y, bool linked, bool link_saved, const std::string& group_id);

        void add_level_row(GJGameLevel* level, float y, bool linked);

        // FUNC
        void refresh_list();

        void queue_refresh();

        void on_link(CCObject* sender);

        void on_unlink(CCObject* sender);

        void load_folders();

        void update_folder_label();

        void change_folder(int direction);

        void on_next_folder(CCObject* sender);

        void on_previous_folder(CCObject* sender);

        void onClose(CCObject* sender) override;

        void on_copy();

        void on_confirm_copy(CCObject* sender);

        void on_edit_linked(CCObject* sender);

    public:

        static LocalLevelSelector* create(int server_id);

        std::function<void()> on_close;
    };
}