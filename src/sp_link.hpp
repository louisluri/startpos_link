#pragma once

#include <map>
#include <vector>
#include <optional>

#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace sp_link {

    extern int pendingReturnID;
    
    using LevelLinks = std::map<std::string, std::string>;

    LevelLinks getLinks();

    void linkLevel(int serverID, GJGameLevel* localLevel);

    void unlinkLevel(int serverID);
    void unlinkLevel(const std::string& serverID);

    void clearLinks();

    bool hasLink(int serverID);

    GJGameLevel* findLocalLevel(const std::string& localID);

    GJGameLevel* getLinkedLevel(int serverID);

    bool isStartPos(const std::string& object);

    std::optional<float> getObjectX(const std::string& object);

    float getMaxX(const std::string& levelString);

    std::vector<std::string> getStartPosStrings(GJGameLevel* level, float maxX);

    void replaceStartPosStrings(std::string& levelString, GJGameLevel* localLevel);

    std::string getServerName(int serverID);
    std::string getServerName(std::string serverID);

    bool isCopy(GJGameLevel* level, int serverID);

    bool editLinked(int serverID);

    void returnToServer(GJGameLevel*& level);
}