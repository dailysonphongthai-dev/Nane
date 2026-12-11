#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/ui/Notification.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <fstream>
#include <random>
#include <string>
#include <vector>

using namespace geode::prelude;

static constexpr int PANEL_TAG = 0xF4CF;
static constexpr int MARKER_TAG = 0xF4D0;
static constexpr float MARKER_SECONDS = 2.0f; // how long ring + number stay
static constexpr float RING_THICKNESS = 3.5f; // ring thickness
static constexpr float RING_OUTLINE = 1.2f;   // black outline width (inside and outside the ring)

static std::array<int, 8> g_counts{};
static double g_nextShow = 0.0; // for "Occasional" mode

static const char* ROW_NAMES[8] = {
	"0-1:", "1-2:", "2-3:", "3-4:", "4-5:", "5-6:", "6-8:", "8-10:"
};
static const ccColor3B ROW_COLORS[8] = {
	{255, 110, 110}, {255, 140, 100}, {255, 175, 90}, {255, 230, 120},
	{140, 235, 150}, {110, 230, 220}, {110, 170, 255}, {190, 140, 255}
};
// ding pitch per row: row 4-5 = the original sound, rows above go up,
// rows below drop fast (0-1 is the deepest). Edit these to taste.
static const float ROW_PITCH[8] = {
	0.40f, 0.52f, 0.65f, 0.81f, 1.00f, 1.15f, 1.32f, 1.52f
};

// The ding sound, embedded in the code (no external file needed)
static const std::string DING_B64 =
	"T2dnUwACAAAAAAAAAADO11goAAAAAC6N74oBHgF2b3JiaXMAAAAAAQB9AAAAAAAAIMsAAAAAAAC4AU9nZ1MAAAAAAAAAAAAAztdYKAEAAADH7kuMDUD/////"
	"/////////8kDdm9yYmlzDQAAAExhdmY2MC4xNi4xMDABAAAAHwAAAGVuY29kZXI9TGF2YzYwLjMxLjEwMiBsaWJ2b3JiaXMBBXZvcmJpcx9CQ1YBAAABABhj"
	"VClGmVLSSokZc5QxRplikkqJpYQWQkidcxRTqTnXnGusubUghBAaU1ApBZlSjlJpGWOQKQWZUhBLSSV0EjonnWMQW0nB1phri0G2HIQNmlJMKcSUUopCCBlT"
	"jCnFlFJKQgcldA465hxTjkooQbicc6u1lpZji6l0kkrnJGRMQkgphZJKB6VTTkJINZbWUikdc1JSakHoIIQQQrYghA2C0JBVAAABAMBAEBqyCgBQAAAQiqEY"
	"igKEhqwCADIAAASgKI7iKI4jOZJjSRYQGrIKAAACABAAAMBwFEmRFMmxJEvSLEvTRFFVfdU2VVX2dV3XdV3XdSA0ZBUAAAEAQEinmaUaIMIMZBgIDVkFACAA"
	"AABGKMIQA0JDVgEAAAEAAGIoOYgmtOZ8c46DZjloKsXmdHAi1eZJbirm5pxzzjknm3PGOOecc4pyZjFoJrTmnHMSg2YpaCa05pxznsTmQWuqtOacc8Y5p4Nx"
	"RhjnnHOatOZBajbW5pxzFrSmOWouxeaccyLl5kltLtXmnHPOOeecc84555xzqhenc3BOOOecc6L25lpuQhfnnHM+Gad7c0I455xzzjnnnHPOOeecc4LQkFUA"
	"ABAAAEEYNoZxpyBIn6OBGEWIacikB92jwyRoDHIKqUejo5FS6iCUVMZJKZ0gNGQVAAAIAAAhhBRSSCGFFFJIIYUUUoghhhhiyCmnnIIKKqmkoooyyiyzzDLL"
	"LLPMMuuws8467DDEEEMMrbQSS0211VhjrbnnnGsO0lpprbXWSimllFJKKQgNWQUAgAAAEAgZZJBBRiGFFFKIIaaccsopqKACQkNWAQCAAAACAAAAPMlzREd0"
	"REd0REd0REd0RMdzPEeUREmUREm0TMvUTE8VVdWVXVvWZd32bWEXdt33dd/3dePXhWFZlmVZlmVZlmVZlmVZlmVZgtCQVQAACAAAgBBCCCGFFFJIIaUYY8wx"
	"56CTUEIgNGQVAAAIACAAAADAURzFcSRHciTJkixJkzRLszzN0zxN9ERRFE3TVEVXdEXdtEXZlE3XdE3ZdFVZtV1Ztm3Z1m1flm3f933f933f933f933f93Ud"
	"CA1ZBQBIAADoSI6kSIqkSI7jOJIkAaEhqwAAGQAAAQAoiqM4juNIkiRJlqRJnuVZomZqpmd6qqgCoSGrAABAAAABAAAAAAAomuIppuIpouI5oiNKomVaoqZq"
	"riibsuu6ruu6ruu6ruu6ruu6ruu6ruu6ruu6ruu6ruu6ruu6ruu6LhAasgoAkAAA0JEcyZEcSZEUSZEcyQFCQ1YBADIAAAIAcAzHkBTJsSxL0zzN0zxN9ERP"
	"9ExPFV3RBUJDVgEAgAAAAgAAAAAAMCTDUixHczRJlFRLtVRNtVRLFVVPVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVNU3TNE0gNGQlAAAEAMBi"
	"jcHlICElJeXeEMIQk54xJiG1XiEEkZLeMQYVg54yogxy3kLjEIMeCA1ZEQBEAQAAxiDHEHPIOUepkxI556h0lBrnHKWOUmcpxZhizSiV2FKsjXOOUketo5Ri"
	"LC12lFKNqcYCAAACHAAAAiyEQkNWBABRAACEMUgppBRijDmnnEOMKeeYc4Yx5hxzjjnnoHRSKuecdE5KxBhzjjmnnHNSOieVc05KJ6EAAIAABwCAAAuh0JAV"
	"AUCcAIBBkjxP8jRRlDRPFEVTdF1RNF3X8jzV9ExTVT3RVFVTVW3ZVFVZljzPND3TVFXPNFXVVFVZNlVVlkVV1W3TdXXbdFXdlm3b911bFnZRVW3dVF3bN1XX"
	"9l3Z9n1Z1nVj8jxV9UzTdT3TdGXVdW1bdV1d90xTlk3XlWXTdW3blWVdd2XZ9zXTdF3TVWXZdF3ZdmVXt11Z9n3TdYXflWVfV2VZGHZd94Vb15XldF3dV2VX"
	"N1ZZ9n1b14Xh1nVhmTxPVT3TdF3PNF1XdV1fV13X1jXTlGXTdW3ZVF1ZdmXZ911X1nXPNGXZdF3bNl1Xll1Z9n1XlnXddF1fV2VZ+FVX9nVZ15Xh1m3hN13X"
	"91VZ9oVXlnXh1nVhuXVdGD5V9X1TdoXhdGXf14XfWW5dOJbRdX1hlW3hWGVZOX7hWJbd95VldF1fWG3ZGFZZFoZf+J3l9n3jeHVdGW7d58y67wzH76T7ytPV"
	"bWOZfd1ZZl93juEYOr/w46mqr5uuKwynLAu/7evGs/u+soyu6/uqLAu/KtvCseu+8/y+sCyj7PrCasvCsNq2Mdy+biy/cBzLa+vKMeu+UbZ1fF94CsPzdHVd"
	"eWZdx/Z1dONHOH7KAACAAQcAgAATykChISsCgDgBAI8kiaJkWaIoWZYoiqbouqJouq6kaaapaZ5pWppnmqZpqrIpmq4saZppWp5mmpqnmaZomq5rmqasiqYp"
	"y6ZqyrJpmrLsurJtu65s26JpyrJpmrJsmqYsu7Kr267s6rqkWaapeZ5pap5nmqZqyrJpmq6reZ5qep5oqp4oqqpqqqqtqqosW55nmproqaYniqpqqqatmqoq"
	"y6aq2rJpqrZsqqptu6rs+rJt67ppqrJtqqYtm6pq267s6rIs27ovaZppap5nmprnmaZpmrJsmqorW56nmp4oqqrmiaZqqqosm6aqypbnmaoniqrqiZ5rmqoq"
	"y6Zq2qppmrZsqqotm6Yqy65t+77ryrJuqqpsm6pq66ZqyrJsy77vyqruiqYpy6aq2rJpqrIt27Lvy7Ks+6JpyrJpqrJtqqouy7JtG7Ns+7pomrJtqqYtm6oq"
	"27It+7os27rvyq5vq6qs67It+7ru+q5w67owvLJs+6qs+ror27pv6zLb9n1E05RlUzVt21RVWXZl2fZl2/Z90TRtW1VVWzZN1bZlWfZ9WbZtYTRN2TZVVdZN"
	"1bRtWZZtYbZl4XZl2bdlW/Z115V1X9d949dl3ea6su3Lsq37qqv6tu77wnDrrvAKAAAYcAAACDChDBQashIAiAIAAIxhjDEIjVLOOQehUco55yBkzkEIIZXM"
	"OQghlJI5B6GUlDLnIJSSUgihlJRaCyGUlFJrBQAAFDgAAATYoCmxOEChISsBgFQAAIPjWJbnmaJq2rJjSZ4niqqpqrbtSJbniaJpqqptW54niqapqq7r65rn"
	"iaJpqqrr6rpomqapqq7ruroumqKpqqrrurKum6aqqq4ru7Ls66aqqqrryq4s+8Kquq4ry7Jt68Kwqq7ryrJs27Zv3Lqu677v+8KRreu6LvzCMQxHAQDgCQ4A"
	"QAU2rI5wUjQWWGjISgAgAwCAMAYhgxBCBiGEkFJKIaWUEgAAMOAAABBgQhkoNGQlABADAAAQASGDEEIIIYQQQgghhBBCCCGEEELnnHPOOeecc84JANiPcACQ"
	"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"
	"g+EbACCD8+10AAAAAAgoAACg9W+fVQAA4IFBAQ=="
;

static std::vector<unsigned char> decodeBase64(const std::string& in) {
	static const std::string chars =
		"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	std::vector<unsigned char> out;
	unsigned int val = 0;
	int bits = -8;
	for (unsigned char c : in) {
		auto pos = chars.find(static_cast<char>(c));
		if (pos == std::string::npos) continue; // skip '=' and others
		val = (val << 6) + static_cast<unsigned int>(pos);
		bits += 6;
		if (bits >= 0) {
			out.push_back(static_cast<unsigned char>((val >> bits) & 0xFF));
			bits -= 8;
		}
	}
	return out;
}

// writes the ding to the mod's save folder once, returns its path ("" on failure)
static std::string getDingPath() {
	static std::string path;
	static bool tried = false;
	if (tried) return path;
	tried = true;

	std::string p = (Mod::get()->getSaveDir() / "ding.ogg").string();
	auto bytes = decodeBase64(DING_B64);
	if (bytes.empty()) return path;

	std::ofstream f(p, std::ios::binary | std::ios::trunc);
	if (!f) return path;
	f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
	f.close();
	if (f.fail()) return path;

	path = p;
	return path;
}

static std::mt19937& rng() {
	static std::mt19937 r{std::random_device{}()};
	return r;
}

static double nowSeconds() {
	using namespace std::chrono;
	return duration<double>(steady_clock::now().time_since_epoch()).count();
}

enum class Dist { Uniform, Realistic, Sloppy };

// picks a number in [lo, hi] following the chosen click mode
static float sampleValue(Dist d, float lo, float hi) {
	float range = hi - lo;
	if (range <= 0.f) return lo;
	switch (d) {
		case Dist::Realistic: {
			// bell curve: mostly the middle rows, rarely the very low or very high ones
			float v = std::normal_distribution<float>(lo + range * 0.5f, range / 5.f)(rng());
			return std::clamp(v, lo, hi);
		}
		case Dist::Sloppy: {
			// mostly high numbers, but now and then a really low one (about 12% of clicks)
			if (std::uniform_real_distribution<float>(0.f, 1.f)(rng()) < 0.12f) {
				if (std::uniform_real_distribution<float>(0.f, 1.f)(rng()) < 0.7f) return lo;
				return std::min(hi, lo + std::uniform_real_distribution<float>(0.f, 0.4f)(rng()));
			}
			float v = std::normal_distribution<float>(lo + range * 0.85f, range * 0.08f)(rng());
			return std::clamp(v, lo, hi);
		}
		default:
			return std::uniform_real_distribution<float>(lo, hi)(rng());
	}
}

// upper bound inclusive: 1 -> "0-1", 2 -> "1-2", 3 -> "2-3", ...
static int bucketOf(float v) {
	if (v <= 1.f) return 0;
	if (v <= 2.f) return 1;
	if (v <= 3.f) return 2;
	if (v <= 4.f) return 3;
	if (v <= 5.f) return 4;
	if (v <= 6.f) return 5;
	if (v <= 8.f) return 6;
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
		g_nextShow = 0.0;
		if (Mod::get()->getSettingValue<bool>("enabled") &&
			Mod::get()->getSettingValue<bool>("show-table")) {
			buildPanel(this);
			refreshPanel(this);
		}
		// prepare the sound file and load it into memory now,
		// so there is no delay when you click
		auto dingPath = getDingPath();
		if (!dingPath.empty()) {
			FMODAudioEngine::sharedEngine()->preloadEffect(dingPath);
		}
	}

	void resetLevel() {
		PlayLayer::resetLevel();
		g_counts.fill(0);
		g_nextShow = 0.0;
		refreshPanel(this);

		// remove old numbers + rings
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
		struct Snap {
			PlayerObject* player;
			bool onGround;
			double yVel;
		};
		std::vector<Snap> snaps;
		PlayLayer* pl = nullptr;

		if (Mod::get()->getSettingValue<bool>("enabled")) {
			auto p = PlayLayer::get();
			if (p && static_cast<GJBaseGameLayer*>(p) == this) pl = p;
		}

		if (pl) {
			// Dual mode with one player controlling both icons: one click moves
			// both icons, so both of them count. In 2-player mode every icon has
			// its own click, so each click counts only for its own icon.
			bool twoPlayer = m_levelSettings && m_levelSettings->m_twoPlayerMode;
			bool dual = m_gameState.m_isDualMode;
			bool mirror = dual && !twoPlayer && m_player2;

			if (Mod::get()->getSettingValue<bool>("debug-info")) {
				Notification::create(
					fmt::format("btn={} down={} p1={} dual={} 2p={} mirror={}",
						button, down, isPlayer1, dual, twoPlayer, mirror),
					NotificationIcon::None, 0.8f
				)->show();
			}

			std::vector<PlayerObject*> targets;
			if (mirror) {
				// handle both icons whichever way the game calls us, but only once
				// per click (in case the game calls handleButton for each icon)
				static double lastTime = 0.0;
				static bool lastDown = false;
				static int mask = 0;
				double now = nowSeconds();
				if (now - lastTime > 0.01 || lastDown != down) mask = 0;
				lastTime = now;
				lastDown = down;
				if (!(mask & 1)) {
					targets.push_back(m_player1);
					mask |= 1;
				}
				if (!(mask & 2)) {
					targets.push_back(m_player2);
					mask |= 2;
				}
			} else {
				auto t = isPlayer1 ? m_player1 : m_player2;
				if (!t) t = m_player1;
				targets.push_back(t);
			}

			bool waveRelease = Mod::get()->getSettingValue<bool>("wave-release");
			for (auto t : targets) {
				if (!t) continue;
				// letting go only counts while in wave
				if (!down && !(t->m_isDart && waveRelease)) continue;
				snaps.push_back({t, t->m_isOnGround, t->m_yVelocity});
			}
		}

		GJBaseGameLayer::handleButton(down, button, isPlayer1);

		if (!pl || snaps.empty() || !m_objectLayer) return;

		// cube: clicking in mid-air (not on the ground, and not on an orb) does not count
		std::vector<PlayerObject*> valid;
		for (auto& s : snaps) {
			auto t = s.player;
			bool cube = !(t->m_isShip || t->m_isBird || t->m_isBall || t->m_isDart ||
				t->m_isRobot || t->m_isSpider || t->m_isSwing);
			if (down && cube) {
				bool didSomething = s.onGround || t->m_yVelocity != s.yVel;
				if (!didSomething) continue;
			}
			valid.push_back(t);
		}
		if (valid.empty()) return;

		std::string mode = Mod::get()->getSettingValue<std::string>("click-mode");
		bool alwaysOne = mode.find("Always") != std::string::npos;
		bool occasional = mode.find("Occasional") != std::string::npos;
		// number style is its own setting, so it works together with any click mode
		std::string style = Mod::get()->getSettingValue<std::string>("number-style");
		Dist dist = Dist::Uniform;
		if (style.find("Realistic") != std::string::npos) dist = Dist::Realistic;
		else if (style.find("Sloppy") != std::string::npos) dist = Dist::Sloppy;
		bool decimals = Mod::get()->getSettingValue<bool>("decimals");

		if (occasional) {
			double now = nowSeconds();
			if (now < g_nextShow) return;
			g_nextShow = now + std::uniform_real_distribution<double>(1.0, 5.0)(rng());
		}

		float lo = static_cast<float>(Mod::get()->getSettingValue<double>("min-number"));
		float hi = static_cast<float>(Mod::get()->getSettingValue<double>("max-number"));
		if (hi < lo) std::swap(lo, hi);
		float size = static_cast<float>(Mod::get()->getSettingValue<double>("circle-size"));
		float numberSize = static_cast<float>(Mod::get()->getSettingValue<double>("number-size"));
		bool instant = Mod::get()->getSettingValue<std::string>("ring-style").find("Instant") != std::string::npos;
		bool playSound = Mod::get()->getSettingValue<bool>("play-sound");

		for (auto player : valid) {
			float value;
			std::string text;
			if (alwaysOne) {
				value = 1.f;
				text = decimals ? "1.000" : "1";
			} else if (decimals) {
				value = sampleValue(dist, lo, hi);
				value = std::round(value * 100.f) / 100.f;
				text = fmt::format("{:.3f}", value);
			} else {
				int ilo = static_cast<int>(std::ceil(lo));
				int ihi = static_cast<int>(std::floor(hi));
				if (ihi < ilo) ihi = ilo;
				int n;
				if (dist == Dist::Uniform) {
					n = std::uniform_int_distribution<int>(ilo, ihi)(rng());
				} else {
					n = static_cast<int>(std::lround(
						sampleValue(dist, static_cast<float>(ilo), static_cast<float>(ihi))));
					n = std::clamp(n, ilo, ihi);
				}
				value = static_cast<float>(n);
				text = std::to_string(n);
			}

			int idx = bucketOf(value);
			ccColor3B col = ROW_COLORS[idx];

			if (playSound) {
				std::string dingPath = getDingPath();
				if (!dingPath.empty()) {
					FMODAudioEngine::sharedEngine()->playEffect(dingPath, ROW_PITCH[idx], 0.f, 1.f);
				} else {
					FMODAudioEngine::sharedEngine()->playEffect("counter003.ogg", ROW_PITCH[idx], 0.f, 1.f);
				}
			}

			g_counts[idx]++;

			// placed where the icon was, attached to the level so it stays in place
			auto holder = CCNode::create();
			holder->setTag(MARKER_TAG);
			holder->setPosition(player->getPosition());

			// ring: black outline on both sides (outer edge and the inner circle) + colored band
			auto ring = CCDrawNode::create();
			ccColor4F clear = ccc4f(0.f, 0.f, 0.f, 0.f);
			ring->drawCircle({0.f, 0.f}, size, clear, RING_THICKNESS + RING_OUTLINE * 2.f,
				ccc4f(0.f, 0.f, 0.f, 1.f), 48);
			ring->drawCircle({0.f, 0.f}, size, clear, RING_THICKNESS,
				ccc4f(col.r / 255.f, col.g / 255.f, col.b / 255.f, 1.f), 48);

			if (instant) {
				// shows up right away, no zoom
				ring->runAction(CCSequence::create(
					CCDelayTime::create(MARKER_SECONDS - 0.2f),
					CCScaleTo::create(0.2f, 0.f),
					nullptr
				));
			} else {
				ring->setScale(0.6f);
				ring->runAction(CCSequence::create(
					CCScaleTo::create(0.1f, 1.f),
					CCDelayTime::create(MARKER_SECONDS - 0.3f),
					CCScaleTo::create(0.2f, 0.f),
					nullptr
				));
			}
			holder->addChild(ring);

			// number on the left of the ring, same color
			auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
			label->setColor(col);
			label->setScale(numberSize);
			label->setAnchorPoint({1.f, 0.5f});
			label->setPosition({-(size + RING_THICKNESS * 0.5f + RING_OUTLINE + 5.f), 0.f});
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

		refreshPanel(pl);
	}
};
