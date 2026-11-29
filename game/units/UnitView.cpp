#include "game/units/UnitView.h"

#include "engine/core/As3.h"
#include "engine/raster/ResourceManager.h"
#include "game/level/Level.h"
#include "game/media/SoundConst.h"
#include "game/sim/abilities/Abilities.h"
#include "game/sim/abilities/AbilityEffects.h"
#include "game/sim/battle/ArmyStat.h"
#include "game/units/UnitNameModifiers.h"

#include <cmath>
#include <numbers>

namespace takeover {

    // /----- UNIT 3D ANIMATION -----/

    Unit3DAnimation::Unit3DAnimation(kiln::ResourceManager& resources, const std::string& unitId, const kiln::INameModifier& directions,
                                     const kiln::INameModifier& phases)
        : phaseCount_(phases.count()) {
        for (int i = 0; i < directions.count(); ++i)
            directions_.push_back(std::make_shared<kiln::UnitAnimation>(resources, directions.name(unitId, i), phases));

        current_ = &directions_[0]->animation(0);
        show(0, 0);
        speed_ = 1;
    }

    void Unit3DAnimation::play(kiln::RasterAnimation& animation, int repeatCount, double startTime) {
        const bool wasRunning = current_->running();
        current_ = &animation;
        current_->restart(repeatCount, startTime);
        current_->setRunning(wasRunning);
    }

    void Unit3DAnimation::setSpeedFactor(double factor) {
        if (speed_ == factor)
            return;

        speed_ = factor;

        for (auto& animation : directions_)
            animation->setSpeedFactor(speed_);
    }

    void Unit3DAnimation::show(int phase, int direction, int repeatCount) {
        const double x = current_->getX(), y = current_->getY();
        play(directions_[static_cast<std::size_t>(direction)]->animation(phase), repeatCount, 0);
        current_->setX(x);
        current_->setY(y);
        direction_ = direction;
        phase_ = phase;
    }

    void Unit3DAnimation::turn(int direction) {
        const double x = current_->getX(), y = current_->getY();
        const double lifetime = current_->elapsedMs() / 1000;
        const int repeatCount = current_->repeatCounter();
        const int frame = current_->currentFrame();
        play(directions_[static_cast<std::size_t>(direction)]->animation(phase_), repeatCount, lifetime);
        current_->setX(x);
        current_->setY(y);
        current_->setTweenValue(frame);
        direction_ = direction;
    }

    void Unit3DAnimation::update(double timeElapsed) {
        current_->update(timeElapsed);
        kiln::UpdatableObject::update(timeElapsed);
    }

    // /----- UNIT VIEW -----/

    namespace {
        BitSet& maskPoison() {
            static BitSet mask(1);
            return mask;
        }

        BitSet& maskFreeze() {
            static BitSet mask(2);
            return mask;
        }
    } // namespace

    const kiln::ColorTransform UnitView::COLOR_POISON{1, 1, 1, 1, 0, 150, 0, 0};
    const kiln::ColorTransform UnitView::COLOR_FREEZE{1, 1, 1, 1, 0, 0, 150, 0};

    UnitView::UnitView(std::shared_ptr<Unit> unit, kiln::ResourceManager& resources, const std::string& unitId,
                       const kiln::INameModifier& phases)
        : unit_(std::move(unit)), resources_(&resources),
          animation_(std::make_shared<Unit3DAnimation>(resources, unitId, UnitDirectionNameModifier(), phases)) {
        unit_->setObserver(this);
    }

    UnitView::~UnitView() { unit_->setObserver(nullptr); }

    void UnitView::connect() {
        Abilities& abilities = unit_->getAbilities();
        abilities.addEventListener(Abilities::EVENT_PROPERTY_ADDED, unit_->getId(),
                                   [this](int t, BaseObject* s, const std::any& d) { onEffectAdded(t, s, d); });
        abilities.addEventListener(Abilities::EVENT_PROPERTY_REMOVED, unit_->getId(),
                                   [this](int t, BaseObject* s, const std::any& d) { onEffectRemoved(t, s, d); });

        if (abilities.size == UnitSize::Giant) {
            healthBarWidth_ = 24;
            healthBarHeight_ = 2;
            healthBarOffset_ = -40;
        } else {
            healthBarWidth_ = 10;
            healthBarHeight_ = 1;
            healthBarOffset_ = -20;
        }
    }

    void UnitView::onFrame(double dt) {
        animation_->update(dt);
        animation_->setX(unit_->getX());
        animation_->setY(unit_->getY());
    }

    void UnitView::drawTo(kiln::BitmapData& place, double x, double y, double yScale, const kiln::ColorTransform* color) {
        if (!visible_ || hidden)
            return;

        const kiln::ColorTransform* filter = tintFor(color);
        attached_.drawBelow(place, x + unit_->getX(), y + unit_->getY(), yScale, filter);
        animation_->drawTo(place, x, y, yScale, filter);
        attached_.drawAbove(place, x + unit_->getX(), y + unit_->getY(), yScale, filter);

        if (unit_->hasMissile()) {
            const ArmyStat& stat = *unit_->getArmyStat();
            const double towardsFacing = std::numbers::pi * (90 * animation_->direction() + 45) / 180;

            switch (stat.unitType) {
            case UnitType::Siege:
                drawCatapultStone(place, x, y, yScale, color);
                break;
            case UnitType::Archers:
                if (stat.side == Race::TheCult) {
                    // Robots shoot bullets from their gun. As in the original, the
                    // tier 1 robot draws its bullet twice (the code falls
                    // through to the tier 2 case).
                    if (stat.techLevel == 3) {
                        drawBullet(place, x + std::cos(towardsFacing) * 5, y + std::sin(towardsFacing) * 5,
                                   "GiantbotBulletClass", yScale, color);
                    } else if (stat.techLevel == 1 || stat.techLevel == 2) {
                        if (stat.techLevel == 1)
                            drawBullet(place, x, y, "BulletClass", yScale, color);

                        drawBullet(place, x + std::cos(towardsFacing) * 10, y + std::sin(towardsFacing) * 10,
                                   "GunbotBulletClass", yScale, color);
                    }
                } else {
                    drawArrow(place, x, y, yScale, color);
                }
                break;
            case UnitType::Magic:
                if (stat.side == Race::Westaria)
                    drawBullet(place, x, y, "ZealotBulletClass", yScale, color);
                else if (stat.side == Race::TheCult)
                    drawBullet(place, x, y, "AcolytesBulletClass", yScale, color);
                break;
            default:
                break;
            }
        } else {
            prevArrowPos1_.reset();
            prevArrowPos2_.reset();
        }

        if (Level::isModeOn(Level::ST_SHOW_UNIT_HEALTH)) {
            const double health = unit_->getHP();
            if (health == unit_->getMaxHP() || health <= 0)
                return;

            const double barY = (y + unit_->getY()) * yScale + healthBarOffset_;
            const double length = health * healthBarWidth_ / unit_->getMaxHP();
            const double left = x + unit_->getX() - healthBarWidth_ / 2;
            place.fillRect({static_cast<int>(left), static_cast<int>(barY), static_cast<int>(length), static_cast<int>(healthBarHeight_)},
                           0xFF00FF00);
            place.fillRect({static_cast<int>(left + length), static_cast<int>(barY), static_cast<int>(healthBarWidth_ - length),
                            static_cast<int>(healthBarHeight_)},
                           0xFFFF0000);
        }
    }

    void UnitView::setVisible(bool visible) {
        if (unit_->isDead())
            return;

        visible_ = visible;
    }

    void UnitView::onGo() {
        if (animation_->phase() != UnitPhaseNameModifier::PHASE_ID_GO) {
            animation_->setPhase(UnitPhaseNameModifier::PHASE_ID_GO);
            const double startTime = kiln::as3::cosmeticRandom() * animation_->current().transition().mscDuration / 1000;
            animation_->current().restart(-1, startTime);
            onSpeedChanged();
        }
    }

    void UnitView::onSpecial() {
        animation_->setPhase(UnitPhaseNameModifier::PHASE_ID_SPECIAL);
        animation_->current().restart(1, 0);
    }

    void UnitView::onSpeedChanged() {
        setVisible(true);
        animation_->setSpeedFactor(unit_->getSpeed() / unit_->getArmyStat()->baseSpeedAnimWalk);
    }

    void UnitView::onAttack(int attack, double seconds) {
        setVisible(true);
        animation_->setPhase(UnitPhaseNameModifier::PHASE_ID_ATTACK1 + attack);
        animation_->setSpeedFactor(1);
        animation_->current().restart(1);
        signalAnim.dispatch(this, ANIM_ATTACK);

        const double natural = animation_->current().transition().mscDuration / 1000;

        if (natural > seconds)
            animation_->setSpeedFactor(seconds / natural);
    }

    void UnitView::onStand() {
        // Standing still is the first frame of the death animation.
        animation_->setPhase(UnitPhaseNameModifier::PHASE_ID_DIE);
        animation_->current().setTweenValue(0);
        animation_->setRunning(false);
        setVisible(true);
    }

    bool UnitView::isLyingDead() const {
        return animation_->phase() == UnitPhaseNameModifier::PHASE_ID_DIE && !animation_->isRunning();
    }

    void UnitView::onFallDown() {
        setVisible(true);

        if (animation_->phase() != UnitPhaseNameModifier::PHASE_ID_DIE || isLyingDead()) {
            animation_->setPhase(UnitPhaseNameModifier::PHASE_ID_DIE);
            animation_->current().restart(1);
            animation_->current().signalFinish.addListener(this, &UnitView::onFallDownFinished);
            animation_->setSpeedFactor(1);
            animation_->setRunning(true);
            signalAnim.dispatch(this, ANIM_FALL_DOWN);
        }
    }

    void UnitView::onFallDownFinished(kiln::Tween*) {
        setVisible(true);
        signalAnim.dispatch(this, ANIM_FALL_DOWN_FINISH);
    }

    void UnitView::drawLine(kiln::BitmapData& place, int x1, int y1, int x2, int y2, std::uint32_t color) {
        const int deltaX = std::abs(x2 - x1), deltaY = std::abs(y2 - y1);
        const int signX = x1 < x2 ? 1 : -1, signY = y1 < y2 ? 1 : -1;
        int error = deltaX - deltaY;

        while (true) {
            place.setPixel32(x1, y1, color);

            if (x1 == x2 && y1 == y2)
                break;

            const int error2 = error * 2;
            if (error2 > -deltaY)
                error -= deltaY, x1 += signX;

            if (error2 < deltaX)
                error += deltaX, y1 += signY;
        }
    }

    double UnitView::arcHeight(double time) const {
        const double half = unit_->missileFlightTime() / 2;
        const double k = (unit_->missileFlightTime() - time - half) / half;
        return 80 * (1 - k * k);
    }

    void UnitView::onEffectAdded(int, BaseObject*, const std::any& data) {
        const auto effect = std::dynamic_pointer_cast<AbilityEffect>(std::any_cast<std::shared_ptr<IProperty>>(data));
        if (!effect)
            return;

        if (effect->getName() == AbilityEffect::ATK_POISON)
            magicMarks_.unite(maskPoison());
        else if (effect->getName() == AbilityEffect::ATK_FREEZE)
            magicMarks_.unite(maskFreeze());

        SoundConst::playEffect(effect->getName());
    }

    void UnitView::onEffectRemoved(int, BaseObject*, const std::any& data) {
        const auto effect = std::dynamic_pointer_cast<AbilityEffect>(std::any_cast<std::shared_ptr<IProperty>>(data));
        if (!effect)
            return;

        if (effect->getName() == AbilityEffect::ATK_POISON)
            magicMarks_.subtract(maskPoison());
        else if (effect->getName() == AbilityEffect::ATK_FREEZE)
            magicMarks_.subtract(maskFreeze());
    }

    const kiln::ColorTransform* UnitView::tintFor(const kiln::ColorTransform* color) const {
        if (magicMarks_.intersects(maskPoison()))
            return &COLOR_POISON;

        if (magicMarks_.intersects(maskFreeze()))
            return &COLOR_FREEZE;

        return color;
    }

    void UnitView::drawCatapultStone(kiln::BitmapData& place, double x, double y, double yScale,
                                  const kiln::ColorTransform* color) {
        if (!missilePicture_)
            missilePicture_ = resources_->createRasterObject("CatapultMissileClass");

        const double height = arcHeight(unit_->missileTimeLeft()) +
                              unit_->getArmyStat()->distAttackStartHeight * unit_->missileTimeLeft() / unit_->missileFlightTime();
        missilePicture_->drawTo(place, std::round(x + unit_->missilePosition().x), std::round(y + unit_->missilePosition().y - height), yScale, color);
    }

    void UnitView::drawBullet(kiln::BitmapData& place, double x, double y, const std::string& className, double yScale,
                           const kiln::ColorTransform* color) {
        if (!missilePicture_)
            missilePicture_ = resources_->createRasterObject(className);

        double height = unit_->getArmyStat()->distAttackStartHeight;
        height -= height / 2 * ((unit_->missileFlightTime() - unit_->missileTimeLeft()) / unit_->missileFlightTime());
        const double posX = std::round(x + unit_->missilePosition().x);
        const double posY = std::round(y + unit_->missilePosition().y - height);

        // Not drawn while still in the shooter's hands.
        if (unit_->getPosition().distanceTo(posX, posY + height) >= unit_->getArmyStat()->radAfterShowBullet)
            missilePicture_->drawTo(place, posX, posY, yScale, color);
    }

    void UnitView::drawArrow(kiln::BitmapData& place, double x, double y, double yScale, const kiln::ColorTransform*) {
        const double height = arcHeight(unit_->missileTimeLeft());
        const double height2 = arcHeight(unit_->missileTimeLeft() + 0.033);

        // The previous position is drawn faint, as a short trail.
        if (prevArrowPos1_) {
            drawLine(place, static_cast<int>(prevArrowPos1_->x), static_cast<int>(prevArrowPos1_->y),
                     static_cast<int>(prevArrowPos2_->x), static_cast<int>(prevArrowPos2_->y), 0xA0000000);
        } else {
            prevArrowPos1_.emplace();
            prevArrowPos2_.emplace();
        }

        prevArrowPos1_->x = std::round(x + unit_->missilePosition().x);
        prevArrowPos1_->y = std::round((y + unit_->missilePosition().y - height) * yScale);
        prevArrowPos2_->x = std::round(x + unit_->missilePreviousPosition().x);
        prevArrowPos2_->y = std::round((y + unit_->missilePreviousPosition().y - height2) * yScale);
        drawLine(place, static_cast<int>(prevArrowPos1_->x), static_cast<int>(prevArrowPos1_->y),
                 static_cast<int>(prevArrowPos2_->x), static_cast<int>(prevArrowPos2_->y), 0xB0000000);
    }

    void UnitView::onMissileHit() { SoundConst::playHit(unit_->getArmyStat()); }
    void UnitView::onStrike() { SoundConst::playAttack(unit_->getArmyStat(), false); }
    void UnitView::onShot() { SoundConst::playAttack(unit_->getArmyStat(), true); }

} // namespace takeover
