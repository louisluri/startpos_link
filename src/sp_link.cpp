#include "sp_link.hpp"

#include <sstream>
#include <cmath>

#include <Geode/Geode.hpp>
#include <Geode/utils/general.hpp>

using namespace geode::prelude;

namespace sp_link 
{
    LevelLinks get_links() 
    {
        return Mod::get()->getSavedValue<LevelLinks>("links");
    }

    void link_level(int server_id, GJGameLevel* local_level) 
    {
        if (server_id <= 0 || !local_level || local_level->m_autoBackupID.empty()) {return;}

        auto links = get_links();

        links[std::to_string(server_id)] = local_level->m_autoBackupID;

        Mod::get()->setSavedValue("links", links);
    }

    void unlink_level(const std::string& server_id)
    {
        auto links = get_links();

        links.erase(server_id);

        Mod::get()->setSavedValue("links", links);
    }

    void unlink_level(int server_id)
    {
        unlink_level(std::to_string(server_id));
    }

    void clear_links()
    {
        Mod::get()->setSavedValue("links", LevelLinks{});
    }

    bool has_link(int server_id)
    {
        auto links = get_links();

        return links.contains(std::to_string(server_id));
    }

    GJGameLevel* find_local_level(const std::string& local_id)
    {
        auto levels = LocalLevelManager::get()->m_localLevels;

        for (auto level : CCArrayExt<GJGameLevel*>(levels))
        {
            if (level->m_autoBackupID == local_id) {return level;}
        }

        return nullptr;
    }

    GJGameLevel* get_linked_level(int server_id) 
    {
        auto links = get_links();

        auto entry = links.find(std::to_string(server_id));

        if (entry == links.end()) {return nullptr;}

        return find_local_level(entry->second);
    }

    bool is_startpos(const std::string& object)
    {
        std::stringstream properties(object);

        std::string key;
        std::string value;

        while (std::getline(properties, key, ',') && std::getline(properties, value, ','))
        {
            if (key == "1") {return value == "31";}
        }

        return false;
    }

    std::optional<float> get_object_x(const std::string& object)
    {
        std::stringstream properties(object);

        std::string key;
        std::string value;

        while (std::getline(properties, key, ',') && std::getline(properties, value, ','))
        {
            if (key == "2")
            {
                auto result = numFromString<float>(value);

                if (!result.isOk()) {return std::nullopt;}

                float x = result.unwrap();

                if (std::isfinite(x)) {return x;}
            }
        }

        return std::nullopt;
    }

    float get_max_x(const std::string& level_string)
    {
        std::stringstream stream(level_string);

        std::string object;

        float max_x = 0.f;

        // skip level settings
        std::getline(stream, object, ';');

        while (std::getline(stream, object, ';'))
        {
            auto x = get_object_x(object);

            if (x && *x > max_x)
            {
                max_x = *x;
            }
        }

        return max_x;
    }

    std::vector<std::string> get_startpos_strings(GJGameLevel* level, float max_x)
    {
        std::vector<std::string> startpos_strings;

        if (!level) {return startpos_strings;}

        std::string level_string = ZipUtils::decompressString(level->m_levelString, false, 11);

        std::stringstream stream(level_string);

        std::string object;

        // skip settings
        std::getline(stream, object, ';');

        while (std::getline(stream, object, ';'))
        {
            if (is_startpos(object))
            {
                auto x = get_object_x(object);

                if (!x || *x > max_x) {continue;}

                startpos_strings.push_back(object);
            }
        }

        return startpos_strings;
    }

    void replace_startpos_strings(std::string& level_string, GJGameLevel* local_level)
    {
        auto startpos_strings = get_startpos_strings(local_level, get_max_x(level_string));

        if (startpos_strings.empty() || level_string.empty()) {return;}

        std::stringstream stream(level_string);

        std::string object;
        std::string new_string;

        // preserve original level settings
        std::getline(stream, new_string, ';');

        new_string += ';';

        // preserve everything except the original startpos objects
        while (std::getline(stream, object, ';'))
        {
            if (!object.empty() && !is_startpos(object))
            {
                new_string += object + ';';
            }
        }

        // append the imported startpos objects
        for (const auto& startpos : startpos_strings)
        {
            new_string += startpos + ';';
        }

        level_string = std::move(new_string);
    }

    std::string get_server_name(int server_id)
    {
        auto level = GameLevelManager::get()->getSavedLevel(server_id);

        if (!level) {return "Unknown Level";}

        return level->m_levelName.c_str();
    }

    bool is_copy(GJGameLevel* level, int server_id)
    {
        if (!level || server_id <= 0) {return false;}

        return level->m_originalLevel.value() == server_id || level->m_buildStats.m_originalLevelID == server_id;
    }

    void edit_linked(int server_id)
    {
        Loader::get()->queueInMainThread([server_id]()
            {
                auto local_level = get_linked_level(server_id);

                if (!local_level) {return;}

                auto layer = EditLevelLayer::create(local_level);

                if (!layer) {return;}

                pending_edit_id = server_id;

                layer->onEdit(nullptr);
            }
        );
    }

    void return_to_server(GJGameLevel*& level)
    {
        int server_id = pending_edit_id;
        pending_edit_id = -1;

        if (!level || level->m_levelType != GJLevelType::Editor) {return;}

        auto linked_level = get_linked_level(server_id);

        if (!linked_level) {return;}

        if (level->m_autoBackupID != linked_level->m_autoBackupID) {return;}

        auto online_level = GameLevelManager::get()->getSavedLevel(server_id);

        if (online_level) {level = online_level;}
    }
}