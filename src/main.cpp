#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <random>

using namespace geode::prelude;

static constexpr int FAKE_NODE_TAG = 0xF4CE;

static int randomNumber(int lo, int hi) {
	if (hi < lo) std::swap(lo, hi);
	static std::mt19937 rng{std::random_device{}()};
	return std::uniform_int_distribution<int>(lo, hi)(rng);
}

class $modify(FakeFrameLayer, GJBaseGameLayer) {
	void handleButton(bool down, int button, bool isPlayer1) {
		GJBaseGameLayer::handleButton(down, button, isPlayer1);

		if (!down) return;
		if (!Mod::get()->getSettingValue<bool>("enabled")) return;

		// chỉ chạy trong màn chơi thật, không chạy trong editor
		auto pl = PlayLayer::get();
		if (!pl || static_cast<GJBaseGameLayer*>(pl) != this) return;

		auto lo = static_cast<int>(Mod::get()->getSettingValue<int64_t>("min-number"));
		auto hi = static_cast<int>(Mod::get()->getSettingValue<int64_t>("max-number"));
		auto size = static_cast<float>(Mod::get()->getSettingValue<double>("circle-size"));

		if (Mod::get()->getSettingValue<bool>("play-sound")) {
			// dùng sẵn âm thanh của GD nên không cần file ngoài
			FMODAudioEngine::sharedEngine()->playEffect("counter003.ogg");
		}

		// xoá cái cũ nếu còn
		if (auto old = pl->getChildByTag(FAKE_NODE_TAG)) old->removeFromParent();

		auto winSize = CCDirector::sharedDirector()->getWinSize();

		auto holder = CCNode::create();
		holder->setTag(FAKE_NODE_TAG);
		holder->setPosition({winSize.width - 40.f, winSize.height / 2.f});

		auto circle = CCDrawNode::create();
		circle->drawDot({0, 0}, size, ccc4f(1.f, 1.f, 1.f, 0.85f));
		holder->addChild(circle);

		auto label = CCLabelBMFont::create(std::to_string(randomNumber(lo, hi)).c_str(), "bigFont.fnt");
		label->setColor({0, 0, 0});
		label->setScale(size / 30.f);
		holder->addChild(label);

		// pop lên rồi mờ dần
		holder->setScale(0.6f);
		holder->runAction(CCSequence::create(
			CCEaseBackOut::create(CCScaleTo::create(0.08f, 1.f)),
			CCDelayTime::create(0.25f),
			CCFadeOut::create(0.0f),
			nullptr
		));
		circle->runAction(CCSequence::create(
			CCDelayTime::create(0.33f),
			CCFadeOut::create(0.25f),
			nullptr
		));
		label->runAction(CCSequence::create(
			CCDelayTime::create(0.33f),
			CCFadeOut::create(0.25f),
			nullptr
		));
		holder->runAction(CCSequence::create(
			CCDelayTime::create(0.6f),
			CCRemoveSelf::create(),
			nullptr
		));

		pl->addChild(holder, 1000);
	}
};
