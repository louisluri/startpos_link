#include "link_manager.hpp"
#include "sp_link.hpp"

#include <algorithm>

#include <Geode/Geode.hpp>
#include <Geode/ui/General.hpp>
#include <Geode/utils/general.hpp>

using namespace geode::prelude;

namespace sp_link {

    LinkManager* LinkManager::create() {
        auto popup = new LinkManager();
        if (popup->init()) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }

    bool LinkManager::init() {
        if (!Popup::init(350, 240)) {return false;}

        setID("link-manager-popup"_spr);
        setTitle("Manage StartPos Links");

        scroll = ScrollLayer::create(CCSize(310, 160));
        scroll->setID("link-manager-scroll"_spr);
        scroll->m_contentLayer->setID("link-manager-content"_spr);
        scroll->setPosition(175, 125);
        scroll->setStealingTouches(true);

        auto background = CCLayerColor::create(ccc4(0, 0, 0, 65), scroll->getContentSize().width,
            scroll->getContentSize().height);
        background->setID("link-manager-list-background"_spr);
        background->ignoreAnchorPointForPosition(false);
        background->setPosition(scroll->getPosition());
        m_mainLayer->addChild(background);

        m_mainLayer->addChild(scroll);

        auto borders = ListBorders::create();
        borders->setID("link-manager-list-borders"_spr);
        borders->setContentSize(scroll->getContentSize());
        borders->setPosition(scroll->getPosition());
        m_mainLayer->addChild(borders);

        auto bottomMenu = CCMenu::create();
        bottomMenu->setID("link-manager-bottom-menu"_spr);
        bottomMenu->setPosition(0, 0);
        m_mainLayer->addChild(bottomMenu);

        auto sprite = ButtonSprite::create("Clear All Links");
        sprite->setID("clear-all-sprite"_spr);
        sprite->setScale(0.65f);

        clearButton = CCMenuItemExt::createSpriteExtra(sprite, 
            [this](CCMenuItemSpriteExtra*) {
                auto popup = createQuickPopup("Clear All Links",
                    "Are you sure you want to remove all saved links?","Cancel","Clear",
                    [self = Ref<LinkManager>(this)](FLAlertLayer* popup, bool confirmed) {
                        if (!confirmed) {return;}
                        clearLinks();
                        self->refreshList();
                    });

                popup->setID("clear-links-confirmation"_spr);
            });

        clearButton->setID("clear-all-button"_spr);
        clearButton->setPosition(175, 25);
        bottomMenu->addChild(clearButton);

        refreshList();
        return true;
    }

    void LinkManager::refreshList() {
        scroll->m_contentLayer->removeAllChildren();

        auto links = getLinks();
        float contentHeight = std::max(160.f, links.size() * rowHeight);
        scroll->m_contentLayer->setContentSize(CCSize(310, contentHeight));

        float y = contentHeight - rowHeight / 2;
        for (const auto& [serverID, localID] : links) {
            addLinkRow(serverID, localID, y);
            y -= rowHeight;
        }

        if (links.empty()) {
            auto label = CCLabelBMFont::create("No Active Links", "bigFont.fnt");
            label->setID("link-manager-empty-label"_spr);
            label->setScale(0.5f);
            label->setPosition(155, 80);
            scroll->m_contentLayer->addChild(label);
        }

        clearButton->setEnabled(!links.empty());

        scroll->scrollToTop();
    }

    void LinkManager::addLinkRow(const std::string& serverID, const std::string& localID, float y) {
        std::string rowID = std::string("saved-link-row"_spr) + "-" + serverID;

        auto row = CCMenu::create();
        row->setID(rowID);
        row->setContentSize(CCSize(310, rowHeight));
        row->ignoreAnchorPointForPosition(false);
        row->setPosition(155, y);
        scroll->m_contentLayer->addChild(row);

        auto background = CCLayerColor::create(ccc4(0, 0, 0, 40), 306.f, rowHeight - 2.f);
        background->setID(rowID + "-background");
        background->ignoreAnchorPointForPosition(false);
        background->setPosition(row->getPosition());
        scroll->m_contentLayer->addChild(background, -1);

        auto separator = CCLayerColor::create(ccc4(255, 255, 255, 35), 300.f, 1.f);
        separator->setID(rowID + "-separator");
        separator->ignoreAnchorPointForPosition(false);
        separator->setPosition(155, y - rowHeight / 2);
        scroll->m_contentLayer->addChild(separator);

        auto localLevel = findLocalLevel(localID);
        std::string localName = localLevel ? localLevel->m_levelName.c_str() : "Missing Local Level";
        std::string serverName = getServerName(serverID);
        std::string serverText = serverName + " (" + serverID + ")";

        auto serverLabel = CCLabelBMFont::create(serverText.c_str(), "bigFont.fnt");
        serverLabel->setID("server-level-label"_spr);
        serverLabel->limitLabelWidth(210, 0.45f, 0.1f);
        serverLabel->setAnchorPoint(CCPoint(0, 0.5f));
        serverLabel->setPosition(10, 28);
        row->addChild(serverLabel);

        auto localLabel = CCLabelBMFont::create(localName.c_str(), "bigFont.fnt");
        localLabel->setID("local-level-label"_spr);
        localLabel->limitLabelWidth(210, 0.4f, 0.1f);
        localLabel->setAnchorPoint(CCPoint(0, 0.5f));
        localLabel->setPosition(10, 12);
        if (!localLevel) {localLabel->setColor(ccc3(255, 100, 100));}
        row->addChild(localLabel);

        auto sprite = ButtonSprite::create("Unlink");
        sprite->setID("row-action-sprite"_spr);
        sprite->setScale(0.6f);

        auto button = CCMenuItemExt::createSpriteExtra(sprite,
            [this, serverID](CCMenuItemSpriteExtra*) {
                unlinkLevel(serverID);
                this->refreshList();
            });

        button->setID("row-action-button"_spr);
        button->setPosition(270, rowHeight / 2);
        row->addChild(button);
    }
}