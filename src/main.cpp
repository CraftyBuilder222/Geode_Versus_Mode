// 모드 진입점. 모드 로드 시 에디션 정보를 로그로 남기고 업데이트 부팅 확인을 하며,
// CreatorLayer 에 독립된 Versus 버튼을 추가해 상단 메뉴와 자동 정렬한다.
#include <Geode/Geode.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include "Edition.hpp"
#include "update/UpdateManager.hpp"

using namespace geode::prelude;

// 모드가 로드되면 에디션 표시를 기록하고, 자체 업데이트 후 첫 부팅임을 확인 처리한다.
$on_mod(Loaded) {
    log::info("{}", versus::editionMarker());
    versus::update::confirmUpdateBoot();
}

// 메인 메뉴가 뜨면 업데이트 부팅 확인을 한 번 더 한다(모드 로드 시점에 놓친 경우 대비).
class $modify(VersusUpdateBootReceipt, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        versus::update::confirmUpdateBoot();
        return true;
    }
};

// GDTree 와의 충돌을 피하기 위해 기본 versus-button 을 건드리지 않고 상단 메뉴에 자동 정렬로 추가한다.
class $modify(VersusCreatorLayer, CreatorLayer) {
    static void onModify(auto& self) {
        (void)self.setHookPriority("CreatorLayer::init", 10000);
    }

    bool init() {
        if (!CreatorLayer::init()) return false;

        auto* activeSprite = CCSprite::createWithSpriteFrameName("GJ_versusBtn_001.png");
        if (!activeSprite) {
            log::warn("Unable to find GJ_versusBtn_001.png");
            return true;
        }
        activeSprite->setScale(0.65f);

        auto* button = CCMenuItemSpriteExtra::create(
            activeSprite,
            this,
            menu_selector(VersusCreatorLayer::onOpenVersus)
        );
        button->setID("versus-standalone-btn"_spr);
        button->setZOrder(10);

        auto* targetMenu = this->getChildByID("top-right-menu");
        if (!targetMenu) {
            targetMenu = this->getChildByID("top-left-menu");
        }

        if (targetMenu) {
            targetMenu->addChild(button);
            targetMenu->updateLayout();
        } else {
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            auto* customMenu = CCMenu::create();
            customMenu->setID("versus-top-menu"_spr);
            customMenu->setContentSize({200.f, 50.f});
            customMenu->setAnchorPoint({1.f, 1.f});
            customMenu->setPosition({winSize.width - 10.f, winSize.height - 10.f});
            customMenu->setZOrder(105);

            auto layout = RowLayout::create()
                ->setGap(5.f)
                ->setAxisAlignment(AxisAlignment::End)
                ->setCrossAxisAlignment(AxisAlignment::Center);
            customMenu->setLayout(layout);

            customMenu->addChild(button);
            customMenu->updateLayout();
            this->addChild(customMenu);
        }

        return true;
    }

    // 버튼 클릭 시 업데이트 확인부터 진행한다.
    void onOpenVersus(CCObject*) {
        versus::update::showUpdateCheck();
    }
};
