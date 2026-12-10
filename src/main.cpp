#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <array>
#include <random>

using namespace geode::prelude;

static constexpr int PANEL_TAG = 0xF4CF;
static std::array<int, 8> g_counts{};

static const char* ROW_NAMES[8] = {
	"0-1:", "1-2:", "2-3:", "3-4:", "4-5:", "5-6:", "6-8:", "8-10:"
};
static const ccColor3B ROW_COLORS[8] = {
	{255, 110, 110}, {255, 140, 100}, {255, 175, 90}, {255, 230, 120},
	{140, 235, 150}, {110, 230, 220}, {110, 170, 255}, {190, 140, 255}
};

static std::mt19937& rng() {
	static std::mt19937 r{std::random_device{}()};
	return r;
}

static int bucketOf(float v) {
	if (v < 1.f) return 0;
	if (v < 2.f) return 1;
	if (v < 3.f) return 2;
	if (v < 4.f) return 3;
	if (v < 5.f) return 4;
	if (v < 6.f) return 5;
	if (v < 8.f) return 6;
	return 7;
}

static void buildPanel(PlayLayer* pl) {
	if (pl->getChildByTag(PANEL_TAG)) return;
	auto winSize = CCDirector::sharedDirector()->getWinSize();

	auto panel = CCNode::create();
	panel->setTag(PANEL_TAG);

	for (int i = 0; i < 8; i++) {
		float y = winSize.height * 0.72f - i * 17.f;

		auto name = CCLabelBMFont::create(ROW_NAMES[i], "bigFont.fnt");
		name->setScale(0.38f);
		name->setAnchorPoint({0.f, 0.5f});
		name->setPosition({10.f, y});
		name->setColor(ROW_COLORS[i]);
		panel->addChild(name);

		auto count = CCLabelBMFont::create("0", "bigFont.fnt");
		count->setScale(0.38f);
		count->setAnchorPoint({0.f, 0.5f});
		count->setPosition({62.f, y});
		count->setColor(ROW_COLORS[i]);
		count->setTag(100 + i);
		panel->addChild(count);
	}
	pl->addChild(panel, 999);
}

static void refreshPanel(PlayLayer* pl) {
	auto panel = pl->getChildByTag(PANEL_TAG);
	if (!panel) return;
	for (int i = 0; i < 8; i++) {
		if (auto label = typeinfo_cast<CCLabelBMFont*>(panel->getChildByTag(100 + i))) {
			label->setString(std::to_string(g_counts[i]).c_str());
		}
	}
}

class $modify(FakePlayLayer, PlayLayer) {
	void setupHasCompleted() {
		PlayLayer::setupHasCompleted();
		g_counts.fill(0);
		if (Mod::get()->getSettingValue<bool>("enabled") &&
			Mod::get()->getSettingValue<bool>("show-table")) {
			buildPanel(this);
			refreshPanel(this);
		}
	}

	void resetLevel() {
		PlayLayer::resetLevel();
		g_counts.fill(0);
		refreshPanel(this);
	}
};

class $modify(FakeFrameLayer, GJBaseGameLayer) {
	void handleButton(bool down, int button, bool isPlayer1) {
		GJBaseGameLayer::handleButton(down, button, isPlayer1);

		if (!down) return;
		if (!Mod::get()->getSettingValue<bool>("enabled")) return;

		auto pl = PlayLayer::get();
		if (!pl || static_cast<GJBaseGameLayer*>(pl) != this) return;

		auto player = isPlayer1 ? m_player1 : m_player2;
		if (!player) player = m_player1;
		if (!player) return;

		float lo = static_cast<float>(Mod::get()->getSettingValue<double>("min-number"));
		float hi = static_cast<float>(Mod::get()->getSettingValue<double>("max-number"));
		float size = static_cast<float>(Mod::get()->getSettingValue<double>("circle-size"));
		if (hi < lo) std::swap(lo, hi);

		float value;
		std::string text;
		if (Mod::get()->getSettingValue<bool>("decimals")) {
			value = std::uniform_real_distribution<float>(lo, hi)(rng());
			value = std::round(value * 100.f) / 100.f;
			text = fmt::format("{:.3f}", value);
		} else {
			int ilo = static_cast<int>(std::ceil(lo));
			int ihi = static_cast<int>(std::floor(hi));
			if (ihi < ilo) ihi = ilo;
			int n = std::uniform_int_distribution<int>(ilo, ihi)(rng());
			value = static_cast<float>(n);
			text = std::to_string(n);
		}

		if (Mod::get()->getSettingValue<bool>("play-sound")) {
			FMODAudioEngine::sharedEngine()->playEffect("counter003.ogg");
		}

		// cộng vào bảng bên trái
		g_counts[bucketOf(value)]++;
		refreshPanel(pl);

		// vị trí nhân vật trên màn hình
		auto world = m_objectLayer->convertToWorldSpace(player->getPosition());
		auto pos = pl->convertToNodeSpace(world);

		// vòng tròn nở ra rồi biến mất
		auto ring = CCDrawNode::create();
		ring->drawCircle({0.f, 0.f}, size, ccc4f(0.f, 0.f, 0.f, 0.f), 2.f, ccc4f(1.f, 1.f, 1.f, 0.9f), 48);
		ring->setPosition(pos);
		ring->setScale(0.5f);
		ring->runAction(CCSequence::create(
			CCEaseOut::create(CCScaleTo::create(0.25f, 1.4f), 2.f),
			CCRemoveSelf::create(),
			nullptr
		));
		pl->addChild(ring, 1000);

		// số ngẫu nhiên phía trên nhân vật
		auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
		label->setScale(0.45f);
		label->setPosition({pos.x, pos.y + size + 14.f});
		label->runAction(CCSequence::create(
			CCDelayTime::create(0.15f),
			CCFadeOut::create(0.25f),
			CCRemoveSelf::create(),
			nullptr
		));
		pl->addChild(label, 1001);
	}
};
