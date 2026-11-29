#include "game/squads/SquadView.h"

#include "engine/assets/Symbols.h"
#include "game/data/Language.h"
#include "game/gui/HintWindow.h"
#include "game/hud/WindowController.h"
#include "game/level/Level.h"
#include "game/media/SoundConst.h"
#include "game/resources/TOResManager.h"
#include "game/resources/XMLData.h"
#include "game/sim/abilities/Abilities.h"
#include "game/sim/abilities/AbilityEffects.h"
#include "game/sim/abilities/UnitParams.h"
#include "game/sim/battle/ArmyStat.h"
#include "game/squads/SquadIcon.h"
#include "game/units/UnitNameModifiers.h"

#include "engine/display/MovieClip.h"
#include "engine/events/Event.h"

#include <algorithm>
#include <cctype>

namespace takeover {

    // /----- HINT TEXTS -----/

    namespace {
        std::string upper(std::string text) {
            std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
            return text;
        }
    } // namespace

    SquadView::SquadView(std::shared_ptr<Squad> squad, TOResManager& resources, Level& level)
        : squad_(std::move(squad)), resources_(&resources), level_(&level) {
        squad_->setObserver(this);
    }

    SquadView::~SquadView() { squad_->setObserver(nullptr); }

    std::string SquadView::attackSpeedText(double attackSpeed) {
        if (attackSpeed <= 1 * 10)
            return "v.fast";

        if (attackSpeed < 1.5 * 10)
            return "fast";

        if (attackSpeed < 2 * 10)
            return "";

        if (attackSpeed <= 3 * 10)
            return "slow";

        return "v.slow";
    }

    std::string SquadView::rangeText(double range) {
        if (range < 70)
            return "SHORT";

        if (range >= 200)
            return "VERY WIDE";

        if (range >= 130)
            return "WIDE";

        return "AVERAGE";
    }

    std::string SquadView::speedText(double speed) {
        if (speed < 25)
            return "VERY SLOW";

        if (speed < 35)
            return "SLOW";

        if (speed < 45)
            return "AVERAGE";

        if (speed < 65)
            return "HIGH";

        return "VERY HIGH";
    }

    std::string SquadView::moraleText(double morale, bool moraleNone) {
        if (moraleNone)
            return "N/A";

        if (morale < 25)
            return "VERY LOW";

        if (morale < 40)
            return "LOW";

        if (morale < 60)
            return "NORMAL";

        if (morale < 75)
            return "HIGH";

        return "VERY HIGH";
    }

    // /----- SETUP -----/

    void SquadView::onDispose() {
        if (level_ != nullptr)
            for (const auto& [index, view] : views_)
                level_->rasterLayer().removeRGLObject(view.get());

        views_.clear();
        resources_ = nullptr;
        signalIcon.dispose();
        signalLeftNode.dispose();
        signalAtPosition.dispose();
        disposeIcon();
        level_->forgetSquad(*squad_);
        level_ = nullptr;
    }

    // /----- FRAME -----/

    void SquadView::onUpdated(double dt) {
        hideUnitsUnderBuildings();
        updateIconAndHint(dt);
    }

    void SquadView::onUnitCreated(int index, const std::shared_ptr<Unit>& unit) {
        // Units without a naming rule would use the older art set.
        const ArmyStat& stat = *squad_->getArmyStat();
        const bool oldArt = stat.animModifier == nullptr;
        const UnitPhaseNameModifier oldPhases(XMLData::raceColor(stat.side));
        const kiln::INameModifier& phases = oldArt ? static_cast<const kiln::INameModifier&>(oldPhases) : *stat.animModifier;
        const std::string unitId = oldArt ? XMLData::unitTypeName(stat.unitType)
                                          : unit_types::toString(stat.unitType) + (stat.techLevel > 1 ? std::to_string(stat.techLevel) : "");
        views_[index] = std::make_shared<UnitView>(unit, *resources_, unitId, phases);
    }

    void SquadView::onUnitReady(int index) {
        const std::shared_ptr<UnitView>& view = views_.at(index);
        view->connect();
        view->signalAnim.addListener(this, &SquadView::onUnitAnim);
        level_->rasterLayer().addRGLObject(view, kiln::RasterGraphicLayer::LAYER_UNIT);
    }

    UnitView* SquadView::viewOf(const Unit* unit) const {
        for (const auto& [index, view] : views_)
            if (&view->unit() == unit)
                return view.get();

        return nullptr;
    }

    // /----- UNIT EVENTS -----/

    void SquadView::onAllDead() { icon_->icon()->setVisible(false); }

    kiln::Sprite* SquadView::icon() const { return icon_ ? icon_->icon().get() : nullptr; }
    std::shared_ptr<kiln::Sprite> SquadView::iconPtr() const { return icon_ ? icon_->icon() : nullptr; }

    // /----- HINT -----/

    void SquadView::fillHint(HintWindow2* hint, kiln::MovieClip* hintWindow) {
        hintWindow_ = hintWindow;
        if (hintWindow_ == nullptr)
            return;

        const ArmyStat& stat = *squad_->getArmyStat();
        const int unitsCount = stat.unitsCount + squad_->getArmyStatBonus().addUnit;
        const int penalty = stat.meleePenalty;
        const int range = stat.range;
        const std::vector<std::string> abilities = Abilities::splitAbilities(stat.abilities);
        std::string hintText = "<br><br><br><br><br>";
        kiln::symbols::setHtmlText(*hintWindow_, "_-y3", upper(stat.name));

        if (auto* number = kiln::symbols::child(*hintWindow_, "mcUnitNumber"))
            number->gotoAndStop(unitsCount);

        if (auto* ranged = kiln::symbols::child(*hintWindow_, "mcRangedBlock")) {
            ranged->setVisible(range != 0);

            if (range != 0) {
                kiln::symbols::setHtmlText(*ranged, "textRange", rangeText(range));
                kiln::symbols::setHtmlText(*ranged, "textMeleePenalty", "- " + std::to_string(penalty) + "%");
            }
        }

        bool hasAbility = false;
        const int level = squad_->getLevel();
        if (level > 0) {
            hintText += WindowController::levelColored(level, upper(WindowController::levelName(level)));
            hasAbility = true;
        }

        if (!abilities.empty() && !abilities[0].empty()) {
            for (const std::string& ability : abilities) {
                const std::vector<std::string> parts = Abilities::splitAbility(ability);
                const std::string param = parts.size() > 1 ? parts[1] : "";
                const std::string name = AbilityEffect::displayName(parts[0], param, squad_->getArmyStatBonus());

                if (!hasAbility)
                    hasAbility = true;
                else
                    hintText += ", ";

                hintText += language::translate(name);
            }
        }

        if (auto* abilitiesTitle = kiln::symbols::child<kiln::DisplayObject>(*hintWindow_, "_-ig"))
            abilitiesTitle->setVisible(hasAbility);

        if (hint != nullptr)
            hint->setText(hintText);
    }

    // /----- ICON -----/

    void SquadView::createIcon() {
        icon_ = std::make_unique<SquadIcon>(*squad_, *resources_);
        listenIcon(*icon_->body());
        hintWindow_ = nullptr;
    }

    void SquadView::disposeIcon() {
        fillHint(nullptr, nullptr);

        if (icon_) {
            if (icon_->body())
                unlistenIcon(*icon_->body());

            icon_->dispose();
            icon_.reset();
        }
    }

    void SquadView::updateIconAndHint(double timeElapsed) {
        icon_->update(timeElapsed, *squad_);

        if (hintWindow_ == nullptr)
            return;

        Unit* main = squad_->getMainUnit();
        const ArmyStat& stat = *squad_->getArmyStat();
        const ArmyStatBonus& bonus = squad_->getArmyStatBonus();
        const int unitsCount = stat.unitsCount + bonus.addUnit;
        const int hp = main->getMaxHP();
        const int level = squad_->getLevel();
        const int minDamage = UnitParams::levelDamageMin(stat, bonus, level);
        const int maxDamage = UnitParams::levelDamageMax(stat, bonus, level);
        std::string hpText = WindowController::levelColored(level, std::to_string(hp));

        if (unitsCount > 1)
            hpText += "<FONT COLOR='#999999'>  (" + std::to_string(squad_->getHP()) + ")</FONT>";

        std::string damageText = WindowController::levelColored(level, std::to_string(minDamage) + " - " + std::to_string(maxDamage));

        if (unitsCount > 1)
            damageText += "<FONT COLOR='#999999'>  (" + std::to_string(minDamage * squad_->aliveCount()) + " - " +
                          std::to_string(maxDamage * squad_->aliveCount()) + ")</FONT>";
        kiln::symbols::setHtmlText(*hintWindow_, "textUnitsNum", std::to_string(squad_->aliveCount()) + " / " + std::to_string(unitsCount));
        kiln::symbols::setHtmlText(*hintWindow_, "textHp", hpText);
        kiln::symbols::setHtmlText(*hintWindow_, "textDamage", damageText);
    }

    // /----- STATUS EVENTS -----/

    void SquadView::onActionChanged() { icon_->setActionStatus(squad_->getActionState()); }

    void SquadView::onMoraleChanged() {
        const MoraleStatus morale = squad_->getMoraleStatus();
        icon_->removeMorale();
        icon_->showMorale(morale);
        SoundConst::playMorale(squad_->getArmyStat(), morale);
    }

    void SquadView::onLevelUp(int level) {
        if (icon_)
            icon_->levelUp(level);

        if (level > 0)
            SoundConst::play(SoundId::SQUAD_LEVEL_UP);
    }

    // /----- ICON LISTENERS -----/

    void SquadView::listenIcon(kiln::Sprite& icon) {
        icon.addEventListener(kiln::MouseEvent::MOUSE_OVER, this, &SquadView::onIconOver);
        icon.addEventListener(kiln::MouseEvent::MOUSE_OUT, this, &SquadView::onIconOut);
        icon.addEventListener(kiln::MouseEvent::MOUSE_DOWN, this, &SquadView::onIconDown);
        icon.addEventListener(kiln::MouseEvent::MOUSE_UP, this, &SquadView::onIconUp);
        icon.addEventListener(kiln::MouseEvent::CLICK, this, &SquadView::onIconClick);
    }

    void SquadView::unlistenIcon(kiln::Sprite& icon) {
        icon.removeEventListener(kiln::MouseEvent::MOUSE_OVER, this, &SquadView::onIconOver);
        icon.removeEventListener(kiln::MouseEvent::MOUSE_OUT, this, &SquadView::onIconOut);
        icon.removeEventListener(kiln::MouseEvent::MOUSE_DOWN, this, &SquadView::onIconDown);
        icon.removeEventListener(kiln::MouseEvent::MOUSE_UP, this, &SquadView::onIconUp);
        icon.removeEventListener(kiln::MouseEvent::CLICK, this, &SquadView::onIconClick);
    }

    void SquadView::onIconClick(kiln::MouseEvent&) { signalIcon.dispatch(&squad_->getKey(), ICON_EVENT_CLICK); }
    void SquadView::onIconUp(kiln::MouseEvent&) { signalIcon.dispatch(&squad_->getKey(), ICON_EVENT_UP); }
    void SquadView::onIconDown(kiln::MouseEvent&) { signalIcon.dispatch(&squad_->getKey(), ICON_EVENT_DOWN); }
    void SquadView::onIconOut(kiln::MouseEvent&) { signalIcon.dispatch(&squad_->getKey(), ICON_EVENT_OUT); }
    void SquadView::onIconOver(kiln::MouseEvent&) { signalIcon.dispatch(&squad_->getKey(), ICON_EVENT_OVER); }

    // /----- UNITS -----/

    void SquadView::hideUnitsUnderBuildings() {
        const bool stateVisible = !squad_->isInside();

        for (const auto& [index, view] : views_) {
            const Unit& soldier = view->unit();
            view->hidden = !(stateVisible && !level_->battle().isHitColor(static_cast<int>(soldier.getX()),
                                                                static_cast<int>(soldier.getY() / Level::Y_KOEFF),
                                                                0xFF0000));
        }
    }

    void SquadView::onUnitAnim(UnitView* view, int animId) {
        switch (animId) {
        case UnitView::ANIM_FALL_DOWN:
            SoundConst::playDeath(squad_->getArmyStat());
            break;
        case UnitView::ANIM_FALL_DOWN_FINISH:
            for (const auto& [index, owned] : views_) {
                if (owned.get() == view) {
                    level_->rasterLayer().removeRGLObject(view);
                    level_->rasterLayer().addRGLObject(owned, kiln::RasterGraphicLayer::LAYER_CORPSE);
                }
            }
            break;
        case UnitView::ANIM_ATTACK:
            level_->signalUnitAttack.dispatch(view);
            break;
        default:
            break;
        }
    }

    // /----- BATTLE STATE -----/

    void SquadView::onStartBattle() { SoundConst::playBattleCry(squad_->getArmyStat()); }

    void SquadView::onStateChange(int state) {
        auto* node = level_->viewOf<StrongholdView>(squad_->getKeyNode()).get();

        if (node == nullptr)
            return;

        const bool inside = state == Squad::STATE_INSIDE;

        if (inside && !squad_->isInside()) {
            node->addIcon(icon_->icon());
        } else if (!inside && squad_->isInside()) {
            signalLeftNode.dispatch(this);
            node->updateIconView();
        }
    }

    void SquadView::setIconHighlight(bool enable, std::vector<swf::Filter> filters) {
        if (icon() == nullptr)
            return;

        icon()->setFilters(enable ? std::move(filters) : std::vector<swf::Filter>{});
        iconHighlighted_ = enable;
    }

} // namespace takeover
