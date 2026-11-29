// Branding.h - the IriySoft / Armor Games / A10 logos and their links. The port always uses the Armor Games branding (the
// original picked A10 when served from a10.com).
#pragma once

#include "engine/display/MovieClip.h"
#include "engine/display/MovieClipButton.h"

#include <memory>

namespace takeover {

    class Branding {
    public:
        // Branding links are in data/game.json (GameData::Links).

        static constexpr bool A10_COM = false;

        Branding(
            kiln::MovieClip* iriy, 
            kiln::MovieClip* armor, 
            kiln::MovieClip* a10com, 
            bool preloader = false
        );
        
        ~Branding() { dispose(); }
        void dispose();

    private:
        void enableIriyLinks(kiln::MovieClip* logo, bool enable);
        void enableA10Link(kiln::MovieClip* logo, bool enable);
        void onA10(kiln::MouseEvent&);
        void onTwitter(kiln::MouseEvent&);
        void onFacebook(kiln::MouseEvent&);
        void onIriySoft(kiln::MouseEvent&);
        void onArmorGames(kiln::MouseEvent&);

        std::shared_ptr<kiln::MovieClip> iriy_;
        std::shared_ptr<kiln::MovieClip> a10_;
        std::unique_ptr<kiln::MovieClipButton> armor_;
    };

} // namespace takeover
