// Crysis, recorded: a clip of the game played back from the microSD card, in colour and
// sideways (sd/crysis.vid, made by host/clip_art.py from a recording the
// badge's owner supplied, not in the repo: `python3 host/clip_art.py crysis.webm crysis 0 48 24`,
// its first 48 s). Middle pauses, top skips 10 s back, bottom 10 s on.
#pragma once
#include "effects/video.h"

inline void crysis_app_frame(void *state, BadgeFrame &f, BadgeGrb grb) { video_file_frame(*(VideoApp *)state, "crysis.vid", f, grb); }

constexpr BadgeApp APP_CRYSIS = {"CRYSIS", BADGE_SHOW, sizeof(VideoApp), true, nullptr, crysis_app_frame};
