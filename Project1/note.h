#pragma once
#include "DxLib.h"
#include <array>

constexpr float VTLNOTE = 149.9f; // ノーツとノーツの間のピクセル数
constexpr float IDOLNOTE = 140.8f;
constexpr float CHELLYNOTE = 152.2f;
constexpr float KICKNOTE = 114.7f;
constexpr float KNOWNOTE = 78.08f;
constexpr float GRAYNOTE = 72.1f;
constexpr float BLINGNOTE = 148.9f;
constexpr float RGBNOTE = 91.47f;

constexpr int LANE_COUNT = 4;
constexpr float NOTE_SPEED = 13.0f;
constexpr float JUDGE_MIN_Y = 500.0f;
constexpr float JUDGE_MAX_Y = 650.0f;
constexpr float AUTO_HIT_Y = 570.0f;
constexpr float MISS_Y = 700.0f;

constexpr std::array<int, LANE_COUNT> LANE_KEYS = {
    KEY_INPUT_D,
    KEY_INPUT_F,
    KEY_INPUT_J,
    KEY_INPUT_K
};

constexpr int GetLaneNoteX(int lane) {
    return 140 + lane * 100;
}

class InputManager {
public:
    InputManager() {
        currKeys.fill(0);
        prevKeys.fill(0);
    }

    void Update() {
        prevKeys = currKeys;
        GetHitKeyStateAll(currKeys.data());
    }

    bool IsHeld(int key) const {
        return currKeys[key] != 0;
    }

    bool IsTriggered(int key) const {
        return currKeys[key] != 0 && prevKeys[key] == 0;
    }

    bool IsReleased(int key) const {
        return currKeys[key] == 0 && prevKeys[key] != 0;
    }

private:
    std::array<char, 256> currKeys;
    std::array<char, 256> prevKeys;
};

struct NoteResources {
    int tapSound = -1;
    int blueNoteGh = -1;
    int longEndGh = -1;
    int longBodyGh = -1;

    void Load() {
        tapSound = LoadSoundMem("38.mp3");
        blueNoteGh = LoadGraph("Blue.png");
        longEndGh = LoadGraph("long1.png");
        longBodyGh = LoadGraph("long2.png");
    }

    void Release() {
        if (tapSound != -1) {
            DeleteSoundMem(tapSound);
            tapSound = -1;
        }
        if (blueNoteGh != -1) {
            DeleteGraph(blueNoteGh);
            blueNoteGh = -1;
        }
        if (longEndGh != -1) {
            DeleteGraph(longEndGh);
            longEndGh = -1;
        }
        if (longBodyGh != -1) {
            DeleteGraph(longBodyGh);
            longBodyGh = -1;
        }
    }
};

struct PlayStats {
    int combo = 0;
    int miss = 0;
    int good = 0;
    int r = 0;
    int g = 0;
    int b = 0;
    std::array<int, LANE_COUNT> goodTimer = { 0, 0, 0, 0 };
    bool autoMode = false;

    void Reset() {
        combo = 0;
        miss = 0;
        good = 0;
        r = 0;
        g = 0;
        b = 0;
        goodTimer.fill(0);
    }

    void RegisterGood(int lane, bool showEffect = true) {
        combo++;
        good++;
        if (showEffect && lane >= 0 && lane < LANE_COUNT) {
            goodTimer[lane] = 20;
        }
    }

    void RegisterMiss() {
        combo = 0;
        miss++;
        r = 255;
    }

    void UpdateAndDraw() {
        SetFontSize(60);
        DrawFormatString(540, 350, GetColor(r, g, b), "%d", combo);
        if (combo > 99) {
            r = 150;
        }
        else if (combo < 100 && r != 255) {
            r = 0;
        }
        for (int& timer : goodTimer) {
            if (timer > 0) {
                timer--;
            }
        }
    }
};

class Note {
public:
    Note(int lane, float startY)
        : lane(lane), x(static_cast<float>(GetLaneNoteX(lane))), y(startY), live(true) {}
    virtual ~Note() = default;

    virtual void UpdateAndDraw(
        const InputManager& input,
        const NoteResources& res,
        PlayStats& stats,
        std::array<bool, LANE_COUNT>& laneConsumed) = 0;

    bool IsLive() const { return live; }

protected:
    int lane;
    float x;
    float y;
    bool live;
};

class TapNote : public Note {
public:
    TapNote(int lane, float startY) : Note(lane, startY) {}

    void UpdateAndDraw(
        const InputManager& input,
        const NoteResources& res,
        PlayStats& stats,
        std::array<bool, LANE_COUNT>& laneConsumed) override {
        if (live) {
            const int key = LANE_KEYS[lane];
            if (input.IsTriggered(key) && !laneConsumed[lane] && y > JUDGE_MIN_Y && y < JUDGE_MAX_Y) {
                PlaySoundMem(res.tapSound, DX_PLAYTYPE_BACK);
                live = false;
                laneConsumed[lane] = true;
                stats.RegisterGood(lane);
            }
            else if (y > MISS_Y) {
                live = false;
                stats.RegisterMiss();
            }

            if (live) {
                DrawGraph(static_cast<int>(x), static_cast<int>(y), res.blueNoteGh, TRUE);
                if (stats.autoMode && y > AUTO_HIT_Y) {
                    live = false;
                    PlaySoundMem(res.tapSound, DX_PLAYTYPE_BACK);
                }
            }
        }
        y += NOTE_SPEED;
    }
};

class LongNote : public Note {
public:
    LongNote(int lane, float startY, int lengthUnits, float spacing)
        : Note(lane, startY),
          lengthUnits(lengthUnits),
          spacing(spacing),
          tickCounter(0),
          isHolding(false) {}

    void UpdateAndDraw(
        const InputManager& input,
        const NoteResources& res,
        PlayStats& stats,
        std::array<bool, LANE_COUNT>& laneConsumed) override {
        const float bodyLength = spacing * static_cast<float>(lengthUnits - 1);

        if (live) {
            tickCounter++;
            const int key = LANE_KEYS[lane];

            if (input.IsHeld(key)) {
                if (input.IsTriggered(key) && !laneConsumed[lane] &&
                    y > JUDGE_MIN_Y - (20.0f + bodyLength) &&
                    y < JUDGE_MAX_Y - (20.0f + bodyLength)) {
                    PlaySoundMem(res.tapSound, DX_PLAYTYPE_BACK);
                    isHolding = true;
                    laneConsumed[lane] = true;
                    stats.RegisterGood(lane);
                }
                else if (isHolding && y < 550.0f && y > 600.0f - (20.0f + bodyLength)) {
                    if (tickCounter > spacing / NOTE_SPEED) {
                        tickCounter = 1;
                        stats.RegisterGood(lane, false);
                    }
                }
            }
            else {
                if (isHolding && y > JUDGE_MIN_Y && y < JUDGE_MAX_Y) {
                    PlaySoundMem(res.tapSound, DX_PLAYTYPE_BACK);
                    live = false;
                    isHolding = false;
                    stats.RegisterGood(lane);
                }
                else if (isHolding) {
                    isHolding = false;
                }
                else if (y < JUDGE_MIN_Y && y > JUDGE_MAX_Y - bodyLength) {
                    if (tickCounter > spacing / NOTE_SPEED) {
                        tickCounter = 1;
                        stats.RegisterMiss();
                    }
                }
            }

            if (live && y > MISS_Y) {
                live = false;
                isHolding = false;
                stats.RegisterMiss();
            }

            if (live) {
                if (stats.autoMode && y > AUTO_HIT_Y) {
                    live = false;
                    PlaySoundMem(res.tapSound, DX_PLAYTYPE_BACK);
                }
                const int drawX = static_cast<int>(x);
                const int drawY = static_cast<int>(y);
                const int tailOffset = static_cast<int>(bodyLength);
                DrawGraph(drawX, drawY, res.longEndGh, TRUE);
                DrawExtendGraph(drawX, drawY + 20, drawX + 79, drawY + 20 + tailOffset, res.longBodyGh, FALSE);
                DrawGraph(drawX, drawY + tailOffset, res.longEndGh, TRUE);
            }
        }
        y += NOTE_SPEED;
    }

private:
    int lengthUnits;
    float spacing;
    int tickCounter;
    bool isHolding;
};
