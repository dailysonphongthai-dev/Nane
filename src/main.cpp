#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <random>
#include <string>

using namespace geode::prelude;

namespace {
	constexpr int HUD_TAG = 0xF4CE;
	constexpr int COUNT_TAG = 100;   // 100..108
	constexpr int INFO_TAG = 200;    // 200..203
	constexpr int N = 9;

	struct Bucket {
		const char* name;
		int lo;
		int hi;
		ccColor3B color;
	};

	const std::array<Bucket, N>& buckets() {
		static const std::array<Bucket, N> b = {{
			{"0-1:",   0,  1,  {255, 70, 70}},
			{"2:",     2,  2,  {255, 160, 60}},
			{"3:",     3,  3,  {255, 230, 70}},
			{"4:",     4,  4,  {255, 255, 255}},
			{"5-6:",   5,  6,  {130, 255, 130}},
			{"7-8:",   7,  8,  {110, 170, 255}},
			{"9-12:",  9,  12, {170, 120, 255}},
			{"13-16:", 13, 16, {205, 140, 255}},
			{"17-24:", 17, 24, {255, 130, 230}},
		}};
		return b;
	}

	std::array<int, N> g_counts{};

	std::mt19937& rng() {
		static std::mt19937 r{std::random_device{}()};
		return r;
	}

	int randInt(int lo, int hi) {
		if (hi < lo) std::swap(lo, hi);
		return std::uniform_int_distribution<int>(lo, hi)(rng());
	}

	double randReal(double lo, double hi) {
		return std::uniform_real_distribution<double>(lo, hi)(rng());
	}

	// thiên về số nhỏ cho giống thật
	int pickFrame(int lo, int hi) {
		if (hi < lo) std::swap(lo, hi);
		double r = randReal(0.0, 1.0);
		return lo + static_cast<int>(std::floor((hi - lo + 1) * r * r));
	}

	int bucketOf(int f) {
		for (int i = 0; i < N; i++) {
			if (f >= buckets()[i].lo && f <= buckets()[i].hi) return i;
		}
		return N - 1;
	}

	std::string fmt1(const char* f, double v) {
		char buf[64];
		std::snprintf(buf, sizeof(buf), f, v);
		return buf;
	}

	CCLabelBMFont* labelAt(CCNode* hud, int tag) {
		if (!hud) return nullptr;
		return typeinfo_cast<CCLabelBMFont*>(hud->getChildByTag(tag));
	}

	void refreshCounts(CCNode* hud, int highlight = -1) {
		for (int i = 0; i < N; i++) {
			auto lbl = labelAt(hud, COUNT_TAG + i);
			if (!lbl) continue;
			lbl->setString(std::to_string(g_counts[i]).c_str());
			lbl->stopAllActions();
			if (i == highlight) {
				lbl->setColor(buckets()[i].color);
				lbl->setScale(0.5f);
				lbl->runAction(CCSequence::create(
					CCScaleTo::create(0.06f, 0.8f),
					CCScaleTo::create(0.25f, 0.5f),
					nullptr
				));
			} else {
				lbl->setColor({255, 255, 255});
				lbl->setScale(0.5f);
			}
		}
	}

	void buildHud(PlayLayer* pl) {
		if (auto old = pl->getChildByTag(HUD_TAG)) old->removeFromParent();

		auto mod = Mod::get();
		auto winSize = CCDirector::sharedDirector()->getWinSize();

		auto hud = CCNode::create();
		hud->setTag(HUD_TAG);

		if (mod->getSettingValue<bool>("show-list")) {
			for (int i = 0; i < N; i++) {
				float y = winSize.height - 40.f - i * 17.f;

				auto name = CCLabelBMFont::create(buckets()[i].name, "bigFont.fnt");
				name->setAnchorPoint({0.f, 0.5f});
				name->setScale(0.45f);
				name->setColor(buckets()[i].color);
				name->setPosition({10.f, y});
				hud->addChild(name);

				auto cnt = CCLabelBMFont::create("0", "bigFont.fnt");
				cnt->setScale(0.5f);
				cnt->setTag(COUNT_TAG + i);
				cnt->setPosition({100.f, y});
				hud->addChild(cnt);
			}
		}

		if (mod->getSettingValue<bool>("show-info")) {
			const char* init[4] = {"(0.000) w/ CBF", "CAN BE FROM 0 TO 0", "16.667 MS", "60 Hz"};
			for (int i = 0; i < 4; i++) {
				auto lbl = CCLabelBMFont::create(init[i], "bigFont.fnt");
				lbl->setAnchorPoint({1.f, 0.5f});
				lbl->setScale(i == 3 ? 0.35f : 0.42f);
				lbl->setTag(INFO_TAG + i);
				lbl->setPosition({winSize.width - 8.f, winSize.height - 34.f - i * 17.f});
				hud->addChild(lbl);
			}
		}

		pl->addChild(hud, 1000);
	}

	void updateInfo(CCNode* hud, int f) {
		double value = f + randReal(0.0, 0.999);
		double ms = randReal(16.5, 17.2);
		int hz = static_cast<int>(std::lround(1000.0 / ms));
		int lo = std::max(0, f - randInt(1, 2));
		int hi = f + randInt(1, 2);

		if (auto l = labelAt(hud, INFO_TAG + 0)) l->setString(fmt1("(%.3f) w/ CBF", value).c_str());
		if (auto l = labelAt(hud, INFO_TAG + 1)) {
			char buf[64];
			std::snprintf(buf, sizeof(buf), "CAN BE FROM %d TO %d", lo, hi);
			l->setString(buf);
		}
		if (auto l = labelAt(hud, INFO_TAG + 2)) l->setString(fmt1("%.3f MS", ms).c_str());
		if (auto l = labelAt(hud, INFO_TAG + 3)) {
			char buf[32];
			std::snprintf(buf, sizeof(buf), "%d Hz", hz);
			l->setString(buf);
		}
	}
}

class $modify(FakeFramePlayLayer, PlayLayer) {
	bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
		if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
		g_counts.fill(0);
		if (Mod::get()->getSettingValue<bool>("enabled")) buildHud(this);
		return true;
	}

	void resetLevel() {
		PlayLayer::resetLevel();
		g_counts.fill(0);
		refreshCounts(this->getChildByTag(HUD_TAG));
	}
};

class $modify(FakeFrameLayer, GJBaseGameLayer) {
	void handleButton(bool down, int button, bool isPlayer1) {
		GJBaseGameLayer::handleButton(down, button, isPlayer1);

		if (!down) return;
		auto mod = Mod::get();
		if (!mod->getSettingValue<bool>("enabled")) return;

		auto pl = PlayLayer::get();
		if (!pl || static_cast<GJBaseGameLayer*>(pl) != this) return;

		int lo = static_cast<int>(mod->getSettingValue<int64_t>("min-frame"));
		int hi = static_cast<int>(mod->getSettingValue<int64_t>("max-frame"));
		int f = pickFrame(lo, hi);
		int b = bucketOf(f);
		auto color = buckets()[b].color;

		if (mod->getSettingValue<bool>("play-sound")) {
			FMODAudioEngine::sharedEngine()->playEffect("counter003.ogg");
		}

		g_counts[b]++;
		auto hud = pl->getChildByTag(HUD_TAG);
		refreshCounts(hud, b);
		updateInfo(hud, f);

		// vòng tròn + số tại vị trí nhân vật, đứng yên trong màn chơi
		if (mod->getSettingValue<bool>("show-ring")) {
			auto player = isPlayer1 ? m_player1 : m_player2;
			if (player && m_objectLayer) {
				auto holder = CCNode::create();
				holder->setPosition(player->getPosition());

				auto ring = CCDrawNode::create();
				ccColor4F c = {color.r / 255.f, color.g / 255.f, color.b / 255.f, 1.f};
				ring->drawCircle({0.f, 0.f}, 11.f, {0.f, 0.f, 0.f, 0.f}, 3.f, c, 32);
				holder->addChild(ring);

				auto num = CCLabelBMFont::create(std::to_string(f).c_str(), "bigFont.fnt");
				num->setScale(0.4f);
				num->setColor(color);
				num->setPosition({-18.f, 0.f});
				holder->addChild(num);

				holder->runAction(CCSequence::create(
					CCDelayTime::create(2.f),
					CCRemoveSelf::create(),
					nullptr
				));
				m_objectLayer->addChild(holder, 1000);
			}
		}
	}
};
