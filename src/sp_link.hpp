#pragma once

#include <map>
#include <vector>
#include <optional>

#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace sp_link
{
    extern int pending_return_id;
    
    using LevelLinks = std::map<std::string, std::string>;

    LevelLinks get_links();

    void link_level(int server_id, GJGameLevel* local_level);

    void unlink_level(int server_id);
    void unlink_level(const std::string& server_id);

    void clear_links();

    bool has_link(int server_id);

    GJGameLevel* find_local_level(const std::string& local_id);

    GJGameLevel* get_linked_level(int server_id);

    bool is_startpos(const std::string& object);

    std::optional<float> get_object_x(const std::string& object);

    float get_max_x(const std::string& level_string);

    std::vector<std::string> get_startpos_strings(GJGameLevel* level, float max_x);

    void replace_startpos_strings(std::string& level_string, GJGameLevel* local_level);

    std::string get_server_name(int server_id);
    std::string get_server_name(std::string server_id);

    bool is_copy(GJGameLevel* level, int server_id);

    void edit_linked(int server_id);

    void return_to_server(GJGameLevel*& level);
}