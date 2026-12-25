#include "DxLib.h"
#include "note.h"
#include "live.h"
#include "god.h"
#include "idol.h"
#include "chelly.h"
#include "kick.h"
#include "gray.h"
#include "bling.h"
#include "san.h"

#include <algorithm>
#include <array>
#include <memory>
#include <vector>

constexpr int SELECT_X = 4;
constexpr int SELECT_Y = 2;
constexpr float ZURE = 0.0f;
constexpr int WINDOW_X = 640;
constexpr int WINDOW_Y = 700;

enum class GameState {
    Title,
    HowToPlay,
    Select,
    Playing,
    Clear,
    Result
};

struct ExtraNote {
    int lane;
    float beatIndex;
};

struct SongData {
    const char* soundFile;
    int soundHandle;
    int previewPos;
    const int (*chart)[LANE_COUNT];
    int chartRows;
    float noteSpacing;
    float startSec;
    float startSecOffset;
    float offsetZ;
    std::vector<ExtraNote> extraNotes;
};

class GameControl {
public:
    GameControl()
        : state(GameState::Title),
          titlegh(LoadGraph("Title.png")),
          cleargh(LoadGraph("Clear.png")),
          gamegh(LoadGraph("Game.png")),
          howgh(LoadGraph("How.png")),
          checkgh(LoadGraph("Check.png")),
          selectgh1(LoadGraph("Select1.png")),
          selectgh2(LoadGraph("Select2.png")),
          fontHandle(CreateFontToHandle(NULL, 40, 3)),
          selectX(0),
          selectY(0),
          volume(180),
          confirmingStart(false) {
        noteResources.Load();
        blackTimer.fill(0);
        InitSongs();
    }

    ~GameControl() {
        notes.clear();
        for (SongData& song : songs) {
            if (song.soundHandle != -1) {
                DeleteSoundMem(song.soundHandle);
                song.soundHandle = -1;
            }
        }
        noteResources.Release();
        InitGraph();
        if (fontHandle != -1) {
            DeleteFontToHandle(fontHandle);
        }
    }

    void Update() {
        input.Update();

        switch (state) {
        case GameState::Title:
            UpdateTitle();
            break;
        case GameState::HowToPlay:
            UpdateHowToPlay();
            break;
        case GameState::Select:
            UpdateSelect();
            break;
        case GameState::Playing:
            UpdatePlaying();
            break;
        case GameState::Clear:
            UpdateClear();
            break;
        case GameState::Result:
            UpdateResult();
            break;
        }
    }

private:
    InputManager input;
    NoteResources noteResources;
    PlayStats stats;
    std::vector<SongData> songs;
    std::vector<std::unique_ptr<Note>> notes;
    std::array<int, LANE_COUNT> blackTimer;

    GameState state;
    int titlegh, cleargh, gamegh, howgh, checkgh, selectgh1, selectgh2;
    int fontHandle;
    int selectX, selectY;
    int volume;
    bool confirmingStart;

    void InitSongs() {
        // Index order: row * SELECT_X + col
        songs = {
            // (0, 0): Virtual to LIVE
            {
                "vtl.mp3", -1, 1730000, live, LIVE_X, VTLNOTE, static_cast<float>(LIVE), 0.0f, static_cast<float>(VTLZ),
                {
                    { 0, 171.5f - 6.0f }, { 1, 587.5f - 6.0f }, { 0, 575.5f - 6.0f },
                    { 2, 571.5f - 6.0f }, { 2, 603.5f - 6.0f }, { 3, 591.5f - 6.0f },
                    { 3, 555.5f - 6.0f }
                }
            },
            // (0, 1): God knows...
            {
                "god.mp3", -1, 1603000, knows, GOD_X, KNOWNOTE, static_cast<float>(KNOWS), -3.5f, static_cast<float>(KNOWSZ),
                {
                    { 1, 96.5f },   { 2, 98.5f },   { 1, 100.5f },  { 2, 102.5f },
                    { 1, 104.5f },  { 2, 106.5f },  { 1, 108.5f },  { 2, 110.5f },
                    { 1, 114.5f },  { 2, 112.5f },  { 1, 118.5f },  { 2, 116.5f },
                    { 1, 122.5f },  { 2, 120.5f },  { 1, 126.5f },  { 2, 124.5f },
                    { 2, 224.5f },  { 2, 226.5f },  { 2, 228.5f },  { 2, 230.5f },
                    { 2, 232.5f },  { 2, 234.5f },  { 2, 236.5f },  { 2, 238.5f },
                    { 1, 1706.5f }, { 2, 1708.5f }, { 1, 1710.5f }, { 2, 1712.5f },
                    { 1, 1714.5f }, { 2, 1716.5f }, { 1, 1718.5f }, { 2, 1720.5f }
                }
            },
            // (0, 2): Senbonzakura
            {
                "chelly.mp3", -1, 1371000, blossom, CHELLY_X, CHELLYNOTE, static_cast<float>(CHELLY), 0.0f, static_cast<float>(CHELLYZ),
                {}
            },
            // (0, 3): Kagirinaku Haiiro e
            {
                "gray.mp3", -1, 2850000, hai, GRAY_X, GRAYNOTE, static_cast<float>(GRAY), 0.0f, static_cast<float>(GRAYZ),
                {}
            },
            // (1, 0): KICK BACK
            {
                "Kick.mp3", -1, 1250000, back, KICK_X, KICKNOTE, static_cast<float>(KICK), 0.0f, static_cast<float>(KICKZ),
                {}
            },
            // (1, 1): Idol
            {
                "idol.mp3", -1, 1385000, osi, IDOL_X, IDOLNOTE, static_cast<float>(IDOL), 0.0f, static_cast<float>(IDOLZ),
                {
                    { 0, 495.5f - 6.0f }, { 1, 167.5f - 6.0f }, { 1, 199.5f - 6.0f },
                    { 2, 175.5f - 6.0f }, { 2, 207.5f - 6.0f }, { 3, 495.5f - 6.0f }
                }
            },
            // (1, 2): Bling-Bang-Bang-Born
            {
                "Bling.mp3", -1, 1497000, bom, BLING_X, BLINGNOTE, static_cast<float>(BLING), 0.0f, static_cast<float>(BLINGZ),
                {}
            },
            // (1, 3): Sangensyoku
            {
                "sangensyoku.mp3", -1, 0, san, RGB_X, RGBNOTE, static_cast<float>(RGB), 0.0f, static_cast<float>(RGBZ),
                {}
            }
        };

        for (SongData& song : songs) {
            song.soundHandle = LoadSoundMem(song.soundFile);
        }
    }

    SongData& GetSelectedSong() {
        return songs[selectY * SELECT_X + selectX];
    }

    void StopAllSounds() {
        for (const SongData& song : songs) {
            StopSoundMem(song.soundHandle);
        }
    }

    void PlaySelectedPreview() {
        StopAllSounds();
        const SongData& song = GetSelectedSong();
        SetCurrentPositionSoundMem(song.previewPos, song.soundHandle);
        PlaySoundMem(song.soundHandle, DX_PLAYTYPE_BACK, FALSE);
    }

    void StartSelectedSong() {
        StopAllSounds();
        notes.clear();
        stats.Reset();
        blackTimer.fill(0);

        const SongData& song = GetSelectedSong();
        const float baseY = (song.startSec + song.startSecOffset) * 780.0f + song.offsetZ + ZURE;

        for (int row = 0; row < song.chartRows; ++row) {
            for (int lane = 0; lane < LANE_COUNT; ++lane) {
                const int cell = song.chart[row][lane];
                if (cell == 1) {
                    const float y = baseY - static_cast<float>(row) * song.noteSpacing;
                    notes.push_back(std::make_unique<TapNote>(lane, y));
                }
                else if (cell > 1) {
                    const float y = baseY - static_cast<float>(row + cell - 1) * song.noteSpacing;
                    notes.push_back(std::make_unique<LongNote>(lane, y, cell, song.noteSpacing));
                }
            }
        }

        for (const ExtraNote& extra : song.extraNotes) {
            const float y = baseY - extra.beatIndex * song.noteSpacing;
            notes.push_back(std::make_unique<TapNote>(extra.lane, y));
        }

        SetCurrentPositionSoundMem(static_cast<int>(24000 * song.startSec), song.soundHandle);
        PlaySoundMem(song.soundHandle, DX_PLAYTYPE_BACK, FALSE);
        confirmingStart = false;
        state = GameState::Playing;
    }

    void UpdatePlaying() {
        if (input.IsHeld(KEY_INPUT_UP)) {
            volume = (std::min)(255, volume + 10);
        }
        if (input.IsHeld(KEY_INPUT_DOWN)) {
            volume = (std::max)(0, volume - 10);
        }
        if (input.IsHeld(KEY_INPUT_A)) {
            stats.autoMode = true;
        }
        if (input.IsHeld(KEY_INPUT_Q)) {
            stats.autoMode = false;
        }

        const SongData& song = GetSelectedSong();
        ChangeVolumeSoundMem(volume, song.soundHandle);

        DrawGraph(90, 0, gamegh, TRUE);

        // Highlight pressed lanes and update long-note bottom mask
        for (int lane = 0; lane < LANE_COUNT; ++lane) {
            if (input.IsHeld(LANE_KEYS[lane])) {
                DrawBox(130 + lane * 100, 570, 230 + lane * 100, 620, GetColor(180, 180, 230), TRUE);
                blackTimer[lane] = 2;
            }
        }

        // Update and draw notes
        std::array<bool, LANE_COUNT> laneConsumed = { false, false, false, false };
        bool anyLive = false;
        for (const auto& note : notes) {
            note->UpdateAndDraw(input, noteResources, stats, laneConsumed);
            if (note->IsLive()) {
                anyLive = true;
            }
        }

        // Draw lane borders and judgment line
        DrawBox(0, 0, 130, WINDOW_Y, GetColor(128, 128, 128), TRUE);
        DrawBox(530, 0, WINDOW_X, WINDOW_Y, GetColor(128, 128, 128), TRUE);
        DrawBox(130, 570, 531, 620, GetColor(255, 0, 255), FALSE);
        for (int i = 0; i <= LANE_COUNT; ++i) {
            const int lineX = 130 + i * 100;
            DrawLine(lineX, 0, lineX, WINDOW_Y + 1, GetColor(255, 0, 255));
        }

        stats.UpdateAndDraw();

        // Draw "good" popups and long-note bottom mask boxes
        for (int lane = 0; lane < LANE_COUNT; ++lane) {
            if (stats.goodTimer[lane] > 0) {
                DrawStringToHandle(140 + lane * 100, 480 + stats.goodTimer[lane], "good", GetColor(255, 255, 255), fontHandle);
            }
            if (blackTimer[lane] > 0) {
                DrawBox(131 + lane * 100, 621, 230 + lane * 100, 700, GetColor(0, 0, 0), TRUE);
                blackTimer[lane]--;
            }
        }

        if (stats.autoMode) {
            DrawStringToHandle(0, 0, "auto", GetColor(255, 255, 255), fontHandle);
        }

        if (!anyLive || input.IsTriggered(KEY_INPUT_RETURN)) {
            state = GameState::Clear;
        }
    }

    void UpdateClear() {
        confirmingStart = false;
        DrawGraph(0, 0, cleargh, TRUE);
        if (input.IsTriggered(KEY_INPUT_SPACE)) {
            StopAllSounds();
            state = GameState::Result;
        }
    }

    void UpdateSelect() {
        // Draw song select background for the current page
        DrawGraph(0, 0, (selectX / 2 == 0) ? selectgh1 : selectgh2, TRUE);

        if (!confirmingStart) {
            bool moved = false;
            if (input.IsTriggered(KEY_INPUT_DOWN) && selectY < SELECT_Y - 1) {
                selectY++;
                moved = true;
            }
            if (input.IsTriggered(KEY_INPUT_UP) && selectY > 0) {
                selectY--;
                moved = true;
            }
            if (input.IsTriggered(KEY_INPUT_RIGHT) && selectX < SELECT_X - 1) {
                selectX++;
                moved = true;
            }
            if (input.IsTriggered(KEY_INPUT_LEFT) && selectX > 0) {
                selectX--;
                moved = true;
            }
            if (moved) {
                PlaySelectedPreview();
            }

            if (input.IsTriggered(KEY_INPUT_RETURN)) {
                confirmingStart = true;
            }
        }

        if (confirmingStart) {
            DrawBox(0, 0, WINDOW_X, WINDOW_Y, GetColor(0, 0, 0), TRUE);
            DrawGraph(0, 0, checkgh, TRUE);
            if (input.IsTriggered(KEY_INPUT_SPACE)) {
                StartSelectedSong();
            }
        }
        else {
            const int triX = 180 + (selectX % 2) * 300;
            const int triY = (selectY == 0) ? 70 : 340;
            DrawTriangle(triX, triY, triX - 10, triY - 10, triX + 10, triY - 10, GetColor(255, 255, 255), TRUE);
        }
    }

    void UpdateResult() {
        DrawFormatString(0, 50, GetColor(255, 255, 255), "Result");
        DrawFormatString(0, 250, GetColor(255, 255, 255), "good %d", stats.good);
        DrawFormatString(0, 450, GetColor(255, 255, 255), "miss %d", stats.miss);
        DrawFormatString(300, 600, GetColor(255, 255, 255), "push Space");
        if (input.IsTriggered(KEY_INPUT_SPACE)) {
            stats.Reset();
            state = GameState::Title;
        }
    }

    void UpdateTitle() {
        DrawGraph(0, 0, titlegh, TRUE);
        if (input.IsTriggered(KEY_INPUT_SPACE)) {
            state = GameState::HowToPlay;
        }
    }

    void UpdateHowToPlay() {
        DrawGraph(0, 170, howgh, TRUE);
        if (input.IsTriggered(KEY_INPUT_SPACE)) {
            selectX = 0;
            selectY = 0;
            confirmingStart = false;
            PlaySelectedPreview();
            state = GameState::Select;
        }
    }
};

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
    LPSTR lpCmdLine, int nCmdShow) {
    ChangeWindowMode(TRUE);
    SetGraphMode(WINDOW_X, WINDOW_Y, 32);
    if (DxLib_Init() == -1) return -1;
    SetDrawScreen(DX_SCREEN_BACK);

    auto game = std::make_unique<GameControl>();

    while (ProcessMessage() != -1) {
        const int startTime = GetNowCount();
        ScreenFlip();
        ClearDrawScreen();

        game->Update();

        if (CheckHitKey(KEY_INPUT_ESCAPE) == 1) break;
        const int elapsed = GetNowCount() - startTime;
        const int waitMs = (1000 / 60) - elapsed;
        if (waitMs > 0) {
            WaitTimer(waitMs);
        }
    }

    game.reset();
    DxLib_End();
    return 0;
}
