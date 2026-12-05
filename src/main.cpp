#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/GJShopLayer.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <Geode/modify/SecretRewardsLayer.hpp>
#include <Geode/modify/CurrencyRewardLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <capeling.garage-stats-menu/stats_api.hpp>
#include <optional>

using namespace geode::prelude;

// variable for calculating collected orbs by treehousefalcon //
std::optional<int> collectedOrbs = std::nullopt;

// In-level calculations should use cache to prevent lag spikes - by treehousefalcon //
int calculateOrbsToNextKey(bool useCache) {
	if (!Mod::get()->getSettingValue<bool>("cache-orb-counts")) {
		useCache = false;
	}
	if (useCache) {
		if (!collectedOrbs) collectedOrbs = GameStatsManager::sharedState()->getTotalCollectedCurrency();
		return *collectedOrbs % 500;
	} else {
		if (collectedOrbs) collectedOrbs = std::nullopt;
		return GameStatsManager::sharedState()->getTotalCollectedCurrency() % 500;
	}
}

// Loading collected orbs at level start prevents lag spikes mid-attempt - by treehousefalcon //
class $modify(MyPlayLayer, PlayLayer) {
	bool init(GJGameLevel* level, bool dontCreateObjects) {
		if (!PlayLayer::init(level, dontCreateObjects)) return false;
		calculateOrbsToNextKey(true);
		return true;
	}
};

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

		CCLabelBMFont* counter = CCLabelBMFont::create(fmt::format("Key: {}/500", calculateOrbsToNextKey(true)).c_str(), "goldFont.fnt");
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

		if (collectedOrbs) *collectedOrbs += count;
		const int orbsToNextKey = calculateOrbsToNextKey(true);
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

		CCLabelBMFont* counter = CCLabelBMFont::create(fmt::format("{}/500", calculateOrbsToNextKey(true)).c_str(), "bigFont.fnt");
		counter->setScale(0.35f);
		counter->setAnchorPoint({1.f, 0.5f});
		counter->setPosition({normalModeLabel->getPositionX() + 170, normalModeLabel->getPositionY()});
		counter->setColor({45, 255, 255});
		counter->setID("orb-counter"_spr);

		addChild(counter);
	}
};

// thank you slideglide for the garage stats api port code //
$execute {
	if (!Mod::get()->getSettingValue<bool>("show-on-garage")) return;

	stats_api::registerStatItem(
		"demon-keys"_spr,
		[]() {
			auto compoundNode = CCNode::create();

			auto orbLabel = Label::create(
				fmt::format("(+{})", calculateOrbsToNextKey(false)),
				"bigFont.fnt"
			);
			orbLabel->setColor({45, 255, 255});
			orbLabel->setScale(0.58f);
			orbLabel->setID("demon-keys-orbs-label"_spr);

			auto sprite = CCSprite::createWithSpriteFrameName("GJ_bigKey_001.png");
			sprite->setScale(0.7f);

			compoundNode->addChild(orbLabel);
			compoundNode->addChild(sprite);

			compoundNode->setLayout(
				RowLayout::create()
					->setAxisAlignment(AxisAlignment::End)
					->setCrossAxisLineAlignment(AxisAlignment::Center)
					->setAutoScale(false)
					->setGap(3.0f)
			);

			const float totalWidth = orbLabel->getScaledContentWidth() + sprite->getScaledContentSize().width + 3.0f;

			compoundNode->setContentSize({ totalWidth, 60.0f });
			compoundNode->updateLayout();

			return compoundNode;
		},
		GameStatsManager::sharedState()->getStat("21"),
		0.375f
	);
}

class $modify(GJShopLayer) {
	struct Fields {
		CCLabelBMFont* m_keyLabel = nullptr;
	};
	bool init(ShopType type) {
		if (!GJShopLayer::init(type)) return false;

		if (type == ShopType::Diamond || !this->m_currencyLabel || !Mod::get()->getSettingValue<bool>("show-on-shops")) return true;

		auto fields = m_fields.self();
		fields->m_keyLabel = CCLabelBMFont::create(fmt::format("{}/500", calculateOrbsToNextKey(false)).c_str(), "bigFont.fnt");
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

		fields->m_keyLabel->setString(fmt::format("{}/500", calculateOrbsToNextKey(false)).c_str());
	}
};

class $modify(MySecretRewardsLayer, SecretRewardsLayer) {
	struct Fields {
		CCLabelBMFont* m_orbLabel = nullptr;
	};
	void syncWithKeyLabel(float) {
		if (!this->m_keysLabel) return;
		if (!m_fields->m_orbLabel) return;
		m_fields->m_orbLabel->setVisible(this->m_keysLabel->isVisible());
		m_fields->m_orbLabel->setScale(this->m_keysLabel->isVisible() ? .3f : 0.f);
	}
	bool init(bool fromShop) {
		if (!SecretRewardsLayer::init(fromShop)) return false;

		if (!this->m_keysLabel || !Mod::get()->getSettingValue<bool>("show-in-basement")) return true;

		auto fields = m_fields.self();
		fields->m_orbLabel = CCLabelBMFont::create(fmt::format("{}/500", calculateOrbsToNextKey(false)).c_str(), "bigFont.fnt");
		fields->m_orbLabel->setColor({45, 255, 255});
		fields->m_orbLabel->setScale(.3f);
		fields->m_orbLabel->setAnchorPoint({1.f, 1.f});
		fields->m_orbLabel->setPosition({this->m_keysLabel->boundingBox().getMaxX() - 1, this->m_keysLabel->boundingBox().getMinY() + 1});
		fields->m_orbLabel->setID("orb-counter"_spr);

		this->addChild(fields->m_orbLabel);
		this->schedule(schedule_selector(MySecretRewardsLayer::syncWithKeyLabel));

		return true;
	}
};