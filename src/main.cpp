#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <cmath>
#include <random>
#include <vector>

using namespace geode::prelude;

// Слой со снегом: сам двигает и рисует снежинки, текстуры не нужны
class SnowNode : public CCNode {
    struct Flake {
        float x, y, radius, speed, phase, sway;
    };

    std::vector<Flake> m_flakes;
    CCDrawNode* m_draw = nullptr;
    std::mt19937 m_rng{std::random_device{}()};
    float m_time = 0.f;
    float m_speed = 1.f;
    float m_wind = 0.f;
    float m_alpha = 0.7f;

    float random(float from, float to) {
        return std::uniform_real_distribution<float>(from, to)(m_rng);
    }

    bool init() override {
        if (!CCNode::init()) return false;

        auto mod = Mod::get();
        auto amount = mod->getSettingValue<int64_t>("amount");
        auto size = static_cast<float>(mod->getSettingValue<double>("size"));
        m_speed = static_cast<float>(mod->getSettingValue<double>("speed"));
        m_wind = static_cast<float>(mod->getSettingValue<double>("wind"));
        m_alpha = mod->getSettingValue<int64_t>("opacity") / 255.f;

        m_draw = CCDrawNode::create();
        m_draw->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
        this->addChild(m_draw);

        auto win = CCDirector::get()->getWinSize();
        for (int64_t i = 0; i < amount; ++i) {
            float depth = random(0.4f, 1.f); // дальние снежинки меньше и медленнее
            m_flakes.push_back({
                random(0.f, win.width),
                random(0.f, win.height),
                2.2f * depth * size,
                60.f * depth,
                random(0.f, 6.28f),
                random(5.f, 20.f)
            });
        }

        this->scheduleUpdate();
        return true;
    }

    void update(float dt) override {
        m_time += dt;
        auto win = CCDirector::get()->getWinSize();
        m_draw->clear();

        for (auto& f : m_flakes) {
            f.y -= f.speed * m_speed * dt;
            f.x += (m_wind + std::sin(m_time + f.phase) * f.sway) * dt;

            if (f.y < -f.radius) {
                f.y = win.height + f.radius;
                f.x = random(0.f, win.width);
            }
            if (f.x < -f.radius) f.x = win.width + f.radius;
            if (f.x > win.width + f.radius) f.x = -f.radius;

            m_draw->drawDot({f.x, f.y}, f.radius, {1.f, 1.f, 1.f, m_alpha});
        }
    }

public:
    static SnowNode* create() {
        auto ret = new SnowNode();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

static void addSnow(CCNode* parent) {
    if (!Mod::get()->getSettingValue<bool>("enabled")) return;
    if (auto snow = SnowNode::create()) {
        snow->setID("snow"_spr);
        parent->addChild(snow, 100);
    }
}

class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        addSnow(this);
        return true;
    }
};

class $modify(CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) return false;
        addSnow(this);
        return true;
    }
};

class $modify(LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) return false;
        addSnow(this);
        return true;
    }
};

class $modify(LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;
        addSnow(this);
        return true;
    }
};

class $modify(PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        if (Mod::get()->getSettingValue<bool>("in-levels")) addSnow(this);
        return true;
    }
};
