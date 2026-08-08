#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/GJShopLayer.hpp>
#include <Geode/modify/GJGarageLayer.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <Geode/modify/CurrencyRewardLayer.hpp>
#include <capeling.garage-stats-menu/include/StatsDisplayAPI.h>

using namespace geode::prelude;

int calculateOrbsToNextKey() {
	return GameStatsManager::sharedState()->getTotalCollectedCurrency() % 500;
}

class $modify(MyEndLevelLayer, EndLevelLayer) {
	static void onModify(auto& self) {
		(void) self.setHookPriorityPost("EndLevelLayer::showLayer", Priority::Last);
	}

	void showLayer(bool p0) {
		EndLevelLayer::showLayer(p0);

		if (!Mod::get()->getSettingValue<bool>("show-on-end-screen")) return;

		if (m_playLayer->m_level->m_stars < 1) return;

		CCNode* labelContainer = m_mainLayer->getChildByID("summary-container");
		if (!labelContainer) return;

		CCLabelBMFont* counter = CCLabelBMFont::create(fmt::format("Key: {}/500", calculateOrbsToNextKey()).c_str(), "goldFont.fnt");
		counter->setScale(0.8f);
		counter->setID("orb-counter"_spr);

		labelContainer->addChild(counter);
		labelContainer->updateLayout();
	}
};

class $modify(MyCurrencyRewardLayer, CurrencyRewardLayer) {
	void createObjectsFull(CurrencySpriteType type, int count, cocos2d::CCSprite* spr, cocos2d::CCPoint position, float time) {
		CurrencyRewardLayer::createObjectsFull(type, count, spr, position, time);
		
		if (type != CurrencySpriteType::Orb || !m_orbsLabel || !m_mainNode) return;
		
		if (!Mod::get()->getSettingValue<bool>("show-on-orbs")) return;

		const int orbsToNextKey = calculateOrbsToNextKey();
		this->setUserObject("orbs-to-next-key"_spr, CCInteger::create(orbsToNextKey));

		CCLabelBMFont* counter = CCLabelBMFont::create(fmt::format("{}/500", orbsToNextKey).c_str(), "bigFont.fnt");
		counter->setColor({45, 255, 255});
		counter->setScale(0.3f);
		counter->setAnchorPoint({1.f, 1.f});
		counter->setPosition({0, -m_orbsLabel->getScaledContentHeight() + 1});
		counter->setID("orb-counter"_spr);

		m_mainNode->addChild(counter);
	}
};

class $modify(MyPauseLayer, PauseLayer) {
	virtual void customSetup() {
		PauseLayer::customSetup();

		if (!Mod::get()->getSettingValue<bool>("show-on-pause")) return;

		auto pl = PlayLayer::get();
		if (!pl || pl->m_level->m_stars < 1) return;

		auto normalModeLabel = getChildByID("normal-mode-label");
		if (!normalModeLabel) return;

		CCLabelBMFont* counter = CCLabelBMFont::create(fmt::format("{}/500", calculateOrbsToNextKey()).c_str(), "bigFont.fnt");
		counter->setScale(0.35f);
		counter->setAnchorPoint({1.f, 0.5f});
		counter->setPosition({normalModeLabel->getPositionX() + 170, normalModeLabel->getPositionY()});
		counter->setColor({45, 255, 255});
		counter->setID("orb-counter"_spr);

		addChild(counter);
	}
};

class $modify(GJGarageLayer) {
	bool init() {
		if (!GJGarageLayer::init()) return false;

		if (!Mod::get()->getSettingValue<bool>("show-on-garage")) return true;

		auto statMenu = this->getChildByID("capeling.garage-stats-menu/stats-menu");
		if (!statMenu) return true;

		auto myStatItem = StatsDisplayAPI::getNewItem("demon-keys"_spr, 
			CCSprite::createWithSpriteFrameName("GJ_bigKey_001.png"), 
			0, 
			0.375f);

		auto label = static_cast<CCLabelBMFont*>(myStatItem->getChildByID(std::string("demon-keys"_spr) + "-label"));
		label->setString(fmt::format("(+{})", calculateOrbsToNextKey()).c_str());
		label->setColor({45, 255, 255});

		CCLabelBMFont* newLabel = CCLabelBMFont::create(fmt::format("{}", GameStatsManager::sharedState()->getStat("21")).c_str(), "bigFont.fnt");

		newLabel->setScale(label->getScale());
		newLabel->setAnchorPoint({1.f, 0.5f});
		label->setScale(0.2f);
		label->setID("demon-keys-orbs-label"_spr);

		newLabel->setPosition({label->getPositionX() - label->getScaledContentWidth() - 3, label->getPositionY() + 0.5f});
		newLabel->setID("demon-keys-label"_spr);
		myStatItem->addChild(newLabel);

		statMenu->addChild(myStatItem);
		statMenu->updateLayout();

		return true;
	}
};

class $modify(GJShopLayer) {
	struct Fields {
		CCLabelBMFont* m_keyLabel = nullptr;
	};
	bool init(ShopType type) {
		if (!GJShopLayer::init(type)) return false;

		if (type == ShopType::Diamond || !m_currencyLabel || !Mod::get()->getSettingValue<bool>("show-on-shops")) return true;

		auto fields = m_fields.self();
		fields->m_keyLabel = CCLabelBMFont::create(fmt::format("{}/500", calculateOrbsToNextKey()).c_str(), "bigFont.fnt");
		fields->m_keyLabel->setColor({45, 255, 255});
		fields->m_keyLabel->setScale(0.3f);
		fields->m_keyLabel->setAnchorPoint({1.f, 1.f});
		fields->m_keyLabel->setPosition({m_currencyLabel->boundingBox().getMaxX() - 1, m_currencyLabel->boundingBox().getMinY() + 1});
		fields->m_keyLabel->setID("orb-counter"_spr);

		this->addChild(fields->m_keyLabel);

		return true;
	}
	virtual void didPurchaseItem(GJStoreItem* item) {
		GJShopLayer::didPurchaseItem(item);
		if (!item || !m_currencyLabel) return;

		if (!Mod::get()->getSettingValue<bool>("show-on-shops")) return;

		auto fields = m_fields.self();
		if (!fields->m_keyLabel) return;

		fields->m_keyLabel->setString(fmt::format("{}/500", calculateOrbsToNextKey()).c_str());
	}
};