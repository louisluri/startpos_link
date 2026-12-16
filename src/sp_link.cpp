#include "sp_link.hpp"

#include <sstream>
#include <cmath>

#include <Geode/Geode.hpp>
#include <Geode/utils/general.hpp>

using namespace geode::prelude;

namespace sp_link {

    LevelLinks getLinks() {
        return Mod::get()->getSavedValue<LevelLinks>("links");
    }

    void linkLevel(int serverID, GJGameLevel* localLevel) {
        if (!localLevel) {return;}
        auto links = getLinks();
        links[std::to_string(serverID)] = localLevel->m_autoBackupID;
        Mod::get()->setSavedValue("links", links);
    }

    void unlinkLevel(const std::string& serverID) {
        auto links = getLinks();
        links.erase(serverID);
        Mod::get()->setSavedValue("links", links);
    }

    void unlinkLevel(int serverID) {
        unlinkLevel(std::to_string(serverID));
    }

    void clearLinks() {
        Mod::get()->setSavedValue("links", LevelLinks{});
    }

    bool hasLink(int serverID) {
        auto links = getLinks();
        return links.contains(std::to_string(serverID));
    }

    GJGameLevel* findLocalLevel(const std::string& localID) {
        auto levels = LocalLevelManager::get()->m_localLevels;
        for (auto level : CCArrayExt<GJGameLevel*>(levels)) {
            if (level->m_autoBackupID == localID) {return level;}
        }
        return nullptr;
    }

    GJGameLevel* getLinkedLevel(int serverID) {
        auto links = getLinks();
        auto entry = links.find(std::to_string(serverID));
        if (entry == links.end()) {return nullptr;}
        return findLocalLevel(entry->second);
    }

    std::string getServerName(int serverID) {
        auto level = GameLevelManager::get()->getSavedLevel(serverID);
        if (!level) {return "Unknown Level";}
        return level->m_levelName.c_str();
    }

    std::string getServerName(std::string serverID) {
        auto result = numFromString<int>(serverID);
        return result.isOk() ? getServerName(result.unwrap()) : "Unknown Level";
    }

    bool isCopy(GJGameLevel* level, int serverID) {
        if (!level) {return false;}
        return level->m_originalLevel.value() == serverID;
    }

    bool isStartPos(const std::string& object) {
        std::stringstream properties(object);
        std::string key;
        std::string value;

        while (std::getline(properties, key, ',') && std::getline(properties, value, ',')) {
            if (key == "1") {return value == "31";}
        }
        return false;
    }

    // using std::optional to handle failed numFromString calls
    std::optional<float> getObjectX(const std::string& object) {
        std::stringstream properties(object);
        std::string key;
        std::string value;

        while (std::getline(properties, key, ',') && std::getline(properties, value, ',')) {
            if (key == "2") {
                auto result = numFromString<float>(value);
                if (!result.isOk()) {return std::nullopt;}
                float x = result.unwrap();
                return x;
            }
        }
        return std::nullopt;
    }

    float getMaxX(const std::string& levelString) {
        std::stringstream stream(levelString);
        std::string object;

        float maxX = 0.f;

        // skip settings
        std::getline(stream, object, ';');
        while (std::getline(stream, object, ';')) {
            auto x = getObjectX(object);
            if (x && x.value() > maxX) {
                maxX = x.value();
            }
        }
        return maxX;
    }

    std::vector<std::string> getStartPosStrings(GJGameLevel* level, float maxX) {
        std::vector<std::string> startPosStrings;

        if (!level) {return startPosStrings;}

        // decompress saved local level string as shown in PlayLayer::init
        std::string levelString = ZipUtils::decompressString(level->m_levelString, false, 11);

        std::stringstream stream(levelString);
        std::string object;

        // skip settings
        std::getline(stream, object, ';');
        while (std::getline(stream, object, ';')) {
            if (isStartPos(object)) {
                auto x = getObjectX(object);
                if (!x || x.value() > maxX) {continue;}
                startPosStrings.push_back(object);
            }
        }
        return startPosStrings;
    }

    void replaceStartPosStrings(std::string& levelString, GJGameLevel* localLevel) {
        auto startPosStrings = getStartPosStrings(localLevel, getMaxX(levelString));
        if (startPosStrings.empty()) {return;}

        std::stringstream stream(levelString);
        std::string object;
        std::string newString;

        // keep level settings
        std::getline(stream, newString, ';');
        newString += ';';

        while (std::getline(stream, object, ';')) {
            if (!isStartPos(object)) {
                newString += object + ';';
            }
        }
        for (const auto& startPos : startPosStrings) {
            newString += startPos + ';';
        }
        levelString = std::move(newString);
    }

    bool editLinked(int serverID) {
        auto localLevel = getLinkedLevel(serverID);
        if (!localLevel) {return false;}
        auto layer = EditLevelLayer::create(localLevel);
        pendingReturnID = serverID;
        layer->onEdit(nullptr);
        return true;
    }

    void returnToServer(GJGameLevel*& level) {
        int serverID = pendingReturnID;
        pendingReturnID = -1;
        if (level->m_levelType != GJLevelType::Editor) {return;}
        auto onlineLevel = GameLevelManager::get()->getSavedLevel(serverID);
        if (onlineLevel) {level = onlineLevel;}
    }
}