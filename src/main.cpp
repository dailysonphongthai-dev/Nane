#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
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

static std::array<int, 8> g_counts{};
static double g_nextShow = 0.0; // for "Occasional" mode

static const char* ROW_NAMES[8] = {
	"0-1:", "1-2:", "2-3:", "3-4:", "4-5:", "5-6:", "6-8:", "8-10:"
};
static const ccColor3B ROW_COLORS[8] = {
	{255, 110, 110}, {255, 140, 100}, {255, 175, 90}, {255, 230, 120},
	{140, 235, 150}, {110, 230, 220}, {110, 170, 255}, {190, 140, 255}
};
// ding pitch per row: top row = original sound, lower rows = lower pitch
static const float ROW_PITCH[8] = {
	0.58f, 0.65f, 0.72f, 0.79f, 0.85f, 0.91f, 0.96f, 1.00f
};

// The ding sound, embedded in the code (no external file needed)
static const std::string DING_B64 =
	"T2dnUwACAAAAAAAAAACAt0ksAAAAADJLKMoBHgF2b3JiaXMAAAAAAQB9AAAAAAAAIMsAAAAAAAC4AU9nZ1MAAAAAAAAAAAAAgLdJLAEAAACRnVqmDUD/////"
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
		bool show = false;
		float value = 1.f;
		std::string text = "1";
		int idx = 0;

		if (down && Mod::get()->getSettingValue<bool>("enabled")) {
			auto pl = PlayLayer::get();
			if (pl && static_cast<GJBaseGameLayer*>(pl) == this) {
				std::string mode = Mod::get()->getSettingValue<std::string>("click-mode");
				bool alwaysOne = mode.find("Always") != std::string::npos;
				bool occasional = mode.find("Occasional") != std::string::npos;
				bool decimals = Mod::get()->getSettingValue<bool>("decimals");

				show = true;
				if (occasional) {
					double now = nowSeconds();
					if (now < g_nextShow) {
						show = false;
					} else {
						g_nextShow = now + std::uniform_real_distribution<double>(1.0, 5.0)(rng());
					}
				}

				if (show) {
					if (alwaysOne) {
						value = 1.f;
						text = decimals ? "1.000" : "1";
					} else {
						float lo = static_cast<float>(Mod::get()->getSettingValue<double>("min-number"));
						float hi = static_cast<float>(Mod::get()->getSettingValue<double>("max-number"));
						if (hi < lo) std::swap(lo, hi);

						if (decimals) {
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
					}
					idx = bucketOf(value);

					// play the sound FIRST, before anything else, to keep delay minimal
					if (Mod::get()->getSettingValue<bool>("play-sound")) {
						std::string dingPath = getDingPath();
						if (!dingPath.empty()) {
							FMODAudioEngine::sharedEngine()->playEffect(dingPath, ROW_PITCH[idx], 0.f, 1.f);
						} else {
							FMODAudioEngine::sharedEngine()->playEffect("counter003.ogg", ROW_PITCH[idx], 0.f, 1.f);
						}
					}
				}
			}
		}

		GJBaseGameLayer::handleButton(down, button, isPlayer1);

		if (!show) return;

		auto pl = PlayLayer::get();
		if (!pl) return;

		auto player = isPlayer1 ? m_player1 : m_player2;
		if (!player) player = m_player1;
		if (!player || !m_objectLayer) return;

		float size = static_cast<float>(Mod::get()->getSettingValue<double>("circle-size"));
		ccColor3B col = ROW_COLORS[idx];

		// add to the counter table
		g_counts[idx]++;
		refreshPanel(pl);

		// placed where you clicked, attached to the level so it stays in place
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

		// number on the left of the ring, small and same color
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
