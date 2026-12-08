#include "sp_link.hpp"

#include <map>
#include <sstream>

#include <Geode/Geode.hpp>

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

    void unlink_level(int server_id) 
    {
        auto links = get_links();

        links.erase(std::to_string(server_id));

        Mod::get()->setSavedValue("links", links);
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

        while (std::getline(properties, key, ',') &&
            std::getline(properties, value, ','))
        {
            if (key == "1") {return value == "31";}
        }

        return false;
    }

    std::vector<std::string> get_startpos_strings(GJGameLevel* level)
    {
        std::vector<std::string> startpos_strings;

        if (!level) {return startpos_strings;}

        std::string level_string = ZipUtils::decompressString(
            level->m_levelString, false, 11
        );

        std::stringstream stream(level_string);

        std::string object;

        // Skip level settings
        std::getline(stream, object, ';');

        while (std::getline(stream, object, ';'))
        {
            if (is_startpos(object))
            {
                startpos_strings.push_back(object);
            }
        }

        return startpos_strings;
    }

    void replace_startpos_strings(std::string& level_string, GJGameLevel* local_level)
    {
        auto startpos_strings = get_startpos_strings(local_level);

        if (startpos_strings.empty() || level_string.empty()) {return;}

        std::stringstream stream(level_string);

        std::string object;
        std::string new_string;

        // Preserve original level settings
        std::getline(stream, new_string, ';');

        new_string += ';';

        // Preserve everything except the original StartPos objects
        while (std::getline(stream, object, ';'))
        {
            if (!object.empty() && !is_startpos(object))
            {
                new_string += object + ';';
            }
        }

        // Append the imported StartPos objects
        for (const auto& startpos : startpos_strings)
        {
            new_string += startpos + ';';
        }

        level_string = std::move(new_string);

        log::info("Imported {} StartPos strings", startpos_strings.size());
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
}