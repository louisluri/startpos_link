#include <Geode/Geode.hpp>
#include <map>

using namespace geode::prelude;

namespace sp_link {

    using LevelLinks = std::map<std::string, std::string>;

    LevelLinks get_links() 
    {
        return Mod::get()->getSavedValue<LevelLinks>("links");
    }

    void link_level(int server_id, GJGameLevel* local_level) 
    {
        if (!local_level || local_level->m_autoBackupID.empty()) {return;}

        auto links = get_links();

        links[std::to_string(server_id)] = local_level->m_autoBackupID;

        Mod::get()->setSavedValue("links", links);
    }

    void unlinkLevel(int server_id) 
    {
        auto links = get_links();

        links.erase(std::to_string(server_id));

        Mod::get()->setSavedValue("links", links);
    }

    GJGameLevel* get_linked_level(int server_id) {
        auto links = get_links();

        auto entry = links.find(std::to_string(server_id));

        if (entry == links.end()) {return nullptr;}

        auto levels = LocalLevelManager::get()->m_localLevels;

        for (auto level : CCArrayExt<GJGameLevel*>(levels)) 
        {
            if (level->m_autoBackupID == entry->second) {return level;}
        }

        return nullptr;
    }

}