#pragma once

#include <map>
#include <vector>

#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace sp_link
{
    using LevelLinks = std::map<std::string, std::string>;

    LevelLinks get_links();

    void link_level(int server_id, GJGameLevel* local_level);

    void unlink_level(int server_id);

    void clear_links();

    bool has_link(int server_id);

    GJGameLevel* find_local_level(const std::string& local_id);

    GJGameLevel* get_linked_level(int server_id);

    bool is_startpos(const std::string& object);

    std::vector<std::string> get_startpos_strings(GJGameLevel* level);

    void replace_startpos_strings(std::string& level_string, GJGameLevel* local_level);

    std::string get_server_name(int server_id);

    bool is_copy(GJGameLevel* level, int server_id);
}