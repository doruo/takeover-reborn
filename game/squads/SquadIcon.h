// SquadIcon.h - the round icon floating above a squad.
//
// It shows the unit portrait in the race color, a health ring, the level
// stars, and two small animations: what the squad is doing (moving,
// fighting, repairing...) and its morale.
#pragma once

#include "game/sim/battle/Race.h"
#include "game/sim/squads/MoraleStatus.h"

#include <memory>
#include <optional>
#include <string>

namespace kiln {
    class View;
    class SpriteAnimation;
    class DisplayObjectContainer;
    class MovieClip;
    class Sprite;
}

namespace takeover {

    class ArmyStat;
    class Squad;
    class TOResManager;

    class SquadIcon {
    public:
        SquadIcon(Squad& squad, TOResManager& resources);
        ~SquadIcon();

        /// Frame of the race color in icon clips.
        static int raceColorFrame(Race race);

        /// Library class of a unit portrait, "IconT2_W_ArchersClass".
        static std::string unitIconClass(UnitType type, Race race, int techLevel);

        /// Replaces the content of a container by a picture of it.
        static void rasterizeContents(kiln::DisplayObjectContainer& container);

        [[nodiscard]] const std::shared_ptr<kiln::Sprite>& icon() const { return icon_; }
        /// The clickable part.
        [[nodiscard]] const std::shared_ptr<kiln::Sprite>& body() const { return body_; }
        void dispose();
        void update(double timeElapsed, Squad& squad);
        void setActionStatus(std::optional<SquadState> status);
        void showMorale(MoraleStatus status);
        void removeMorale();
        void levelUp(int level);

    private:
        std::shared_ptr<kiln::Sprite> createBody(Squad& squad);
        void showAction(std::optional<SquadState> status);
        void showLevel(int level);
        void removeAction();
        void removeLevel();
        void removeAll();
        std::shared_ptr<kiln::SpriteAnimation> addAnimation(const std::string& key, double delay);

        const ArmyStat* stat_;
        TOResManager* resources_;
        std::shared_ptr<kiln::Sprite> icon_;
        std::shared_ptr<kiln::Sprite> body_;
        std::shared_ptr<kiln::MovieClip> round_;  ///< SquadRoundIconClass.
        std::shared_ptr<kiln::SpriteAnimation> action_;
        std::shared_ptr<kiln::SpriteAnimation> morale_;
        std::shared_ptr<kiln::SpriteAnimation> star_;
        std::shared_ptr<kiln::View> view_;
    };

} // namespace takeover
