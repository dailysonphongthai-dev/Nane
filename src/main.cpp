#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <array>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

using namespace geode::prelude;

static constexpr int PANEL_TAG = 0xF4CF;
static constexpr int MARKER_TAG = 0xF4D0;
static constexpr float MARKER_SECONDS = 2.0f; // số + vòng tròn tồn tại bao lâu
static constexpr float RING_THICKNESS = 3.5f; // độ dày vòng tròn

static std::array<int, 8> g_counts{};

static const char* ROW_NAMES[8] = {
	"0-1:", "1-2:", "2-3:", "3-4:", "4-5:", "5-6:", "6-8:", "8-10:"
};
static const ccColor3B ROW_COLORS[8] = {
	{255, 110, 110}, {255, 140, 100}, {255, 175, 90}, {255, 230, 120},
	{140, 235, 150}, {110, 230, 220}, {110, 170, 255}, {190, 140, 255}
};
// cao độ tiếng ding: dòng cao nhất = tiếng gốc, càng xuống càng trầm
static const float ROW_PITCH[8] = {
	0.58f, 0.65f, 0.72f, 0.79f, 0.85f, 0.91f, 0.96f, 1.00f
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

		// xoá số + vòng tròn cũ
		if (m_objectLayer && m_objectLayer->getChildren()) {
			std::vector<CCNode*> old;
			for (auto child : CCArrayExt<CCNode*>(m_objectLayer->getChildren())) {
				if (child->getTag() == MARKER_TAG) old.push_back(child);
			}
			for (auto n : old) n->removeFromParent();
		}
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
		if (!player || !m_objectLayer) return;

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

		int idx = bucketOf(value);
		ccColor3B col = ROW_COLORS[idx];

		// tiếng ding của bạn, hạ tông theo từng dòng
		if (Mod::get()->getSettingValue<bool>("play-sound")) {
			std::string dingStr = (Mod::get()->getResourcesDir() / "ding.ogg").string();
			std::error_code ec;
			if (std::filesystem::exists(std::filesystem::path(dingStr), ec)) {
				FMODAudioEngine::sharedEngine()->playEffect(dingStr, ROW_PITCH[idx], 0.f, 1.f);
			} else {
				// không thấy file thì dùng tạm tiếng có sẵn của game
				FMODAudioEngine::sharedEngine()->playEffect("counter003.ogg", ROW_PITCH[idx], 0.f, 1.f);
			}
		}

		// cộng vào bảng bên trái
		g_counts[idx]++;
		refreshPanel(pl);

		// đặt tại chỗ bấm, gắn vào màn chơi nên đứng yên khi level chạy
		auto holder = CCNode::create();
		holder->setTag(MARKER_TAG);
		holder->setPosition(player->getPosition());

		auto ring = CCDrawNode::create();
		ring->drawCircle(
			{0.f, 0.f}, size,
			ccc4f(0.f, 0.f, 0.f, 0.f), RING_THICKNESS,
			ccc4f(col.r / 255.f, col.g / 255.f, col.b / 255.f, 1.f), 48
		);
		ring->setScale(0.6f);
		ring->runAction(CCSequence::create(
			CCScaleTo::create(0.1f, 1.f),
			CCDelayTime::create(MARKER_SECONDS - 0.3f),
			CCScaleTo::create(0.2f, 0.f),
			nullptr
		));
		holder->addChild(ring);

		// số nằm bên trái vòng tròn, nhỏ và cùng màu
		auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
		label->setColor(col);
		label->setScale(0.3f);
		label->setAnchorPoint({1.f, 0.5f});
		label->setPosition({-(size + RING_THICKNESS + 4.f), 0.f});
		label->runAction(CCSequence::create(
			CCDelayTime::create(MARKER_SECONDS - 0.3f),
			CCFadeOut::create(0.3f),
			nullptr
		));
		holder->addChild(label);

		holder->runAction(CCSequence::create(
			CCDelayTime::create(MARKER_SECONDS),
			CCRemoveSelf::create(),
			nullptr
		));

		m_objectLayer->addChild(holder, 10000);
	}
};
