#include "game/gui/PreloaderScreen.h"

#include "game/data/GameData.h"
#include "engine/assets/Symbols.h"
#include "game/gui/GameScreen.h"

#include <cmath>

namespace takeover {

    PreloaderScreen::PreloaderScreen(int statusTextNum, bool showButtonAfterComplete) : showButton_(showButtonAfterComplete) {
        clip_ = kiln::symbols::create("blackBack");
        clip_->removeChildAt(clip_->numChildren() - 1);
        clip_->gotoAndStop(FRAME_LOADING);

        // Children with short obfuscated names: _lrstf IriySoft logo, _bragsm
        // Armor Games logo, tprc_ percent, _tstt status, dt0_/dt2_ status texts,
        // dtp_ the "%" suffix, rbt_ progress bar, cmt_ advertisement place.
        branding_ = std::make_unique<Branding>(clip("_lrstf"), clip("_bragsm"), clip("mcLogoA10Com"), true);
        kiln::TextField* percent = text("tprc_");
        kiln::TextField* status = text("_tstt");
        status->setHtmlText(statusTextNum == 0 ? text("dt0_")->text() : text("dt2_")->text());
        const kiln::Rectangle r = status->getBounds(clip_.get());
        percent->setX((r.x + r.right() + status->textWidth() + 10) / 2);
        const double delta = (10 + percent->width()) / 2;
        percent->setX(percent->x() - delta);
        status->setX(status->x() - delta);
        percent->setHtmlText("0" + text("dtp_")->text());

        if (auto* ads = kiln::symbols::child<kiln::DisplayObject>(*clip_, "cmt_"))
            ads->setVisible(false);
    }

    kiln::TextField* PreloaderScreen::text(std::string_view name) const {
        return kiln::symbols::child<kiln::TextField>(*clip_, name);
    }

    kiln::MovieClip* PreloaderScreen::clip(std::string_view name) const { return kiln::symbols::child(*clip_, name); }

    void PreloaderScreen::customDispose() {
        signalStart.dispose();
        branding_.reset();

        if (startButton_) {
            startButton_->button()->removeEventListener(kiln::MouseEvent::CLICK, this, &PreloaderScreen::onStartClick);
            startButton_.reset();
        }

        if (clip_ && clip_->parent())
            clip_->parent()->removeChild(clip_.get());

        kiln::Disposable::customDispose();
    }

    void PreloaderScreen::setProgress(double fraction) {
        const int percent = static_cast<int>(std::round(fraction * 100));
        text("tprc_")->setHtmlText(std::to_string(percent) + text("dtp_")->text());
        kiln::MovieClip* bar = clip("rbt_");
        bar->gotoAndStop(static_cast<int>(std::round(bar->totalFrames() * fraction + 1)));
    }

    void PreloaderScreen::complete() {
        if (showButton_) {
            clip_->gotoAndStop(FRAME_COMPLETE);
            startButton_ = std::make_unique<kiln::MovieClipButton>(sharedClip(clip("butStart")));
            startButton_->button()->addEventListener(kiln::MouseEvent::CLICK, this, &PreloaderScreen::onStartClick);
        } else {
            signalStart.dispatch();
        }
    }

    void PreloaderScreen::onStartClick(kiln::MouseEvent&) { signalStart.dispatch(); }

    std::shared_ptr<kiln::MovieClip> createVersionLabel() {
        auto label = kiln::symbols::create("VersionNumClass");
        kiln::symbols::setHtmlText(*label, "txtCaption", GameData::get().game.version);

        return label;
    }

} // namespace takeover
