#include <FS.h>
#include "MainMenuV2.h"
#include "Pic/MainMenu2Pic.cpp"
#include "Pic/MainMenuPic.c"
#include "FileBrowser.h"
#include "MusicCreator.h"
#include "FUN/UnitAudioPlayerController.h"
#include "Setting.h"
#include "Painter.h"
#include "tools/Calculator.h"
#include "tools/IRedit.h"
#include "PasswordVault.h"
#include "GamesV2.h"
#include "wifiSpectrum.h"
#include "Timer.h"
#include "AlarmClock.h"
#include "LoanCalculator.h"
#include "RecordV2.h"
#include "tools/ColorCode.h"
#include "partition_maneger.h"
#include "FUN/BotyV2.1.h"
#include "Function.h"
#include "Notes.h"
#include "Theme_Maneger.h"
#include "Classes/EspProjectRC/EspProjectRemoteControl.h"

#include "Cardputer_Remote.h"
#include "GameKeyRemapper.h"
#include <algorithm>
#include <cctype>

namespace
{
constexpr uint16_t Paper = 0x10A3;
constexpr uint16_t Panel = 0x2126;
constexpr uint16_t Muted = 0xAD55;
constexpr uint16_t Amber = 0xFE32;
constexpr uint16_t Ink = 0x18A2;
constexpr int Rows = 5;
constexpr int RowHeight = 15;
constexpr int AppStart = 6;
constexpr const char *Tabs[] = {"Home", "Audio", "Studio", "Tools"};
constexpr int TabCount = sizeof(Tabs) / sizeof(Tabs[0]);

String label(String text)
{
    text.replace("\n", " ");
    return text;
}

String fit(String text, unsigned limit)
{
    if (text.length() > limit)
        return text.substring(0, limit - 3) + "...";
    return text;
}

void printAt(M5Canvas &canvas, int x, int y, uint16_t color, const String &text)
{
    canvas.setTextColor(color);
    canvas.setCursor(x, y);
    canvas.print(text);
}

bool ShowInfoWindow = false;
constexpr uint16_t CategoryColor = TFT_NAVY;
}

void MainMenuV2::Begin()
{
    mainOS->FileOpenFromMainMenu = false;
    ShowInfoWindow = false;
    mainOS->allApps = {
        // 0 – Sound
        {"Audio", CategoryColor, Speaker32, 32, 32, CATEGORY, 0, nullptr},
        // 1 – Fun Stuff
        {"Studio", CategoryColor, BallonsPA, 32, 32, CATEGORY, 1, nullptr},
        // 2 – Tools
        {"Tools", CategoryColor, toolPic, 32, 32, CATEGORY, 2, nullptr},
        // Reserved IDs retained for settings compatibility.
        {"Home", CategoryColor, nullptr, 0, 0, CATEGORY, 3, nullptr},
        {"Home", CategoryColor, nullptr, 0, 0, CATEGORY, 4, nullptr},
        {"Home", CategoryColor, nullptr, 0, 0, CATEGORY, 5, nullptr},
        // ── Apps (indices 6–25) ──────────────────────────────
        // 6  – Music Player
        {"Music\nPlayer", 0x07FF, Headphone, 32, 32, APP, -1, []()
         { os.EnterMusicPlayer(); }, "Music player\n Press + or - to change Volume\n Press > or < to change song\n press [ or ] to\n fast forward or backwords"},
        // 7  – Music Composer
        {"Music\nComposer", 0xF81F, composer, 32, 32, APP, -1, []()
         { os.ChangeMenu(new MusicCreator(&os)); }, "Composer, Create Your Music \n Press \\ To Add Or Delete Note\n Press ENTER to Play\n Press SPACE To play From Courser\n Press D F G T To move note\n to any direction\n S to save A To Load From File"},
        // 8  – Unit AudioPlayer
        {"Unit\nAudioPlayer\nN9301", 0xFFE0, MusicPic, 32, 32, APP, -1, []()
         { os.ChangeMenu(new UnitAudioPlayerController(&os)); }, "Unit Audio Player\n Play Audio From\n Connected Unit Module"},
        // 9  – Record To SD
        {"Record\nTo SD", 0xFFE0, MicPA, 32, 32, APP, -1, []()
         { os.ChangeMenu(new RecordV2(&os)); }, "Record Audio To SD Card\n Press ENTER to Start\n Press ENTER again to Stop\n Files saved as WAV"},
        // 10 – Games
        {"Games", 0x07E0, ChessPA, 32, 32, APP, -1, []()
         { os.ShowOnScreenMessege("Loading...",1); os.ChangeMenu(new GamesV2(&os)); }, "Games\n Arduboy Games\n Keys: Arrows and Z and X\n Press [ or ] to change volume\n Press 1 to change color palette"},
        // 11 – Mr.BOT
        {"Mr.BOT", 0x001F, botPA, 32, 32, APP, -1, []()
         { os.ChangeMenu(new BotyV2(&os)); }, "Enjoy To Talk To Our Chatbot"},
        // 12 – Painter
        {"Painter", 0x07E0, PAinterPA, 32, 32, APP, -1, []()
         { os.ChangeMenu(new Painter(&os)); }, "Painter !!\n ESC Open Menu\n See shortcut in Menu\n Hold FN to Move Slower\n Press 2 or 3 To Zoom In Or Out"},
        // 13 – Calculator
        {"Calculator", 0x001F, PACalc, 32, 32, APP, -1, []()
         { os.ChangeMenu(new Calculator(&os)); }, "Calculator\n Basic Math Operations\n Press Numbers and Operators"},
        // 14 – Loan Calculator
        {"Loan\nCalculator", 0x001F, PACalc, 32, 32, APP, -1, []()
         { os.ChangeMenu(new LoanCalculator(&os)); }, "Loan Calculator\n Calculate Monthly Payments\n Enter Principal Amount\n Enter Interest Rate\n Enter Loan Duration"},
        // 15 – Create IR File
        {"Create\nIR File", 0xFD20, irRemote, 32, 32, APP, -1, []()
         { os.ChangeMenu(new IR_Editor(&os)); }, "IR Remote Editor\n Create And Edit\n Infrared Signal Files\n Send IR Commands\n Save To SD Card"},
        // 16 – Password Vault
        {"Password\nVault", 0xF800, KEYPA, 32, 32, APP, -1, []()
         { os.ChangeMenu(new PasswordVault(&os)); }, "Password Vault\n Securely Store Passwords\n Press + to Add Entry\n Press DEL to Delete\n Data Encrypted On SD"},
        // 17 – Wifi Spectrum
        {"Wifi\nSpectrum", 0xF800, WIFI32, 32, 32, APP, -1, []()
         { os.ChangeMenu(new wifiSpectrum(&os)); }, "WiFi Spectrum Analyzer\n Scan Nearby Networks\n View Signal Strength\n Channel Distribution"},
        // 18 – Timer
        {"Timer", 0xF800, timerPA, 32, 32, APP, -1, []()
         { os.ChangeMenu(new Timer(&os)); }, "Timer\n Countdown and Stopwatch\n Press ENTER to Start or Stop\n Press ESC to Reset"},
        // 19 – Alarm Clock
        {"Alarm\nClock", 0xF800, aLArmPic, 32, 32, APP, -1, []()
         { os.ChangeMenu(new AlarmClock(&os)); }, "Alarm Clock\n Set time and the cardputer will go to deep sleep, do not turn off the switch"},
        // 20 – Color Code
        {"Color\nCode", 0xF800, ColorCodePic, 32, 32, APP, -1, []()
         { os.ChangeMenu(new ColorPicker(&os)); }, "Color Code Picker\n Browse And Pick Colors\n View HEX and RGB Values\n Press Arrows to Navigate\n Press ENTER to Select"},
        // 21 – Partition Viewer
        {"Partition\nViewer", 0xF800, PicPartition, 32, 32, APP, -1, []()
         { os.ChangeMenu(new partition_maneger(&os)); }, "Partition Viewer of the ESP32 flash"},
        // 22 – Cardputer INFO
        {"Cardputer", CategoryColor, PCIcon, 32, 32, APP, -1, []()
         { ShowInfoWindow = true; }, "Cardputer Info\n View Device Information\n CPU and Memory Stats\n Firmware Version\n Hardware Details"},
        // 23 – File Browser
        {"Files", CategoryColor, folderPIC, 32, 32, APP, -1, []()
         { os.ShowOnScreenMessege("Loading...",1);
   os.ChangeMenu(new FileBrowser(&os)); }, "File Explorer\n Move Copy Delete\n Multiple Files\n Text Edit\n Image View"},
        // 24 – Settings
        {"Settings", CategoryColor, GearPic, 32, 32, APP, -1, []()
         { os.ChangeMenu(new Setting(&os)); }, "Settings\n The OS Setting"},
        // 25 – Notes
        {"Notes", CategoryColor, WriteNotesPA, 32, 32, APP, -1, []()
         { os.ChangeMenu(new Notes(&os)); }, "Notes\n Save And Edit\n Multiple Notes"},
        // 26
        {"ESP Project\nRemote Controll", CategoryColor, esp32PIC, 32, 32, APP, -1, []()
         { os.ChangeMenu(new EspProjectRemoteControl(&os)); }, "Remote Controll on your esp project by ESP NOW"},
        // 27
        {"Theme Maneger", CategoryColor, themePA, 32, 32, APP, -1, []()
         { os.ChangeMenu(new Theme_Maneger(&os)); }, "Edit The OS colors"},
        // 28
        {"Quick IR \nRemote Signals", CategoryColor, nullptr, 32, 32, APP, -1, []()
         {delay(500); os.ChangeMenu(new Cardputer_Remote(&os)); }, "Beta"},
        // 29
        {"Game Key\nRemapper", CategoryColor, nullptr, 32, 32, APP, -1, []()
         { os.ChangeMenu(new GameKeyRemapper(&os)); }, "Beta"},
    };
    auto &pinned = mainOS->mainScreenIndices;
    const int appCount = mainOS->allApps.size();
    pinned.erase(std::remove_if(pinned.begin(), pinned.end(), [appCount](int id)
    {
        return id < 0 || id >= appCount || (id >= 3 && id < AppStart);
    }), pinned.end());
    if (pinned.empty())
        pinned = {23, 25, 6, 9, 18, 24, 22};

    const auto &saved = mainOS->savedMainMenu;
    tab = constrain(saved.tab, 0, TabCount - 1);
    searching = saved.searching;
    query = saved.query;
    selected = saved.selected;

    if (mainOS->ShowWallpaperInMainMenu && !mainOS->CurrentThemeSelectedPath.isEmpty())
    {
        const String path = mainOS->FromFilePathToFolderPath(mainOS->CurrentThemeSelectedPath) + "/Wallpaper.png";
        if (SD.exists(path.c_str()))
            wallpaperPath = path;
    }

    rebuildList();
    Draw();
}

void MainMenuV2::rebuildList()
{
    entries.clear();
    if (searching)
    {
        for (int id = AppStart; id < static_cast<int>(mainOS->allApps.size()); ++id)
        {
            String name = label(mainOS->allApps[id].name);
            name.toLowerCase();
            if (query.isEmpty() || name.indexOf(query) >= 0)
                entries.push_back(id);
        }
    }
    else
    {
        switch (tab)
        {
        case 0:
            entries = mainOS->mainScreenIndices;
            for (size_t file = 0; file < mainOS->filesInMainMenu.size(); ++file)
                entries.push_back(-1 - static_cast<int>(file));
            break;
        case 1:
            entries = {6, 9, 7, 8};
            break;
        case 2:
            entries = {25, 12, 20, 10, 29, 11};
            break;
        case 3:
            entries = {23, 24, 13, 18, 19, 15, 28, 16, 17, 14, 21, 26, 27, 22};
            break;
        }
    }
    selected = constrain(selected, 0, entries.empty() ? 0 : static_cast<int>(entries.size()) - 1);
}

void MainMenuV2::Loop()
{
    if (mainOS->screenOff)
        return;

    auto &keys = mainOS->NewKey;
    const bool left = keys.ifKeyJustPress(',');
    const bool right = keys.ifKeyJustPress('/');
    const bool up = keys.ifKeyJustPress(';');
    const bool down = keys.ifKeyJustPress('.');
    const bool enter = keys.ifKeyJustPress(KEY_ENTER);
    const bool back = keys.ifKeyJustPress('`');
    const bool find = keys.ifKeyJustPress('f');
    const bool info = keys.ifKeyJustPress('i');
    const bool erase = keys.ifKeyJustPress(KEY_BACKSPACE);

    if (ShowInfoWindow || details)
    {
        if (back || enter || info)
        {
            ShowInfoWindow = details = false;
            Draw();
        }
        return;
    }

    if (searching)
    {
        bool changed = false;
        if (erase && !query.isEmpty())
        {
            query.remove(query.length() - 1);
            changed = true;
        }
        if (!erase && M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed())
        {
            for (unsigned char key : M5Cardputer.Keyboard.keysState().word)
            {
                if ((std::isalnum(key) || key == ' ') && query.length() < 25)
                {
                    query += static_cast<char>(std::tolower(key));
                    changed = true;
                }
            }
        }
        if (changed)
        {
            selected = 0;
            rebuildList();
            Draw();
            return;
        }
    }

    if (back && (searching || tab != 0))
    {
        setTab(searching ? tab : 0);
    }
    else if (find && !searching)
    {
        searching = true;
        query = "";
        selected = 0;
        rebuildList();
    }
    else if (!searching && (left || right))
    {
        setTab((tab + (right ? 1 : TabCount - 1)) % TabCount);
    }
    else if (!entries.empty() && (up || down))
    {
        const int count = entries.size();
        selected = (selected + (down ? 1 : count - 1)) % count;
    }
    else if (!entries.empty() && info && !searching)
    {
        details = true;
    }
    else if (!entries.empty() && enter)
    {
        mainOS->PlayCuteEvilTone();
        launchSelected();
        return;
    }
    else
    {
        return;
    }

    mainOS->PlayCuteEvilTone();
    Draw();
}

void MainMenuV2::setTab(int next)
{
    tab = next;
    searching = false;
    query = "";
    selected = 0;
    rebuildList();
}

void MainMenuV2::launchSelected()
{
    const int id = entries[selected];
    if (id >= 0 && mainOS->allApps[id].type == CATEGORY)
    {
        setTab(id + 1);
        Draw();
        return;
    }

    mainOS->savedMainMenu = {tab, selected, searching, query};
    if (id < 0)
    {
        mainOS->FileSelectedInFS = mainOS->filesInMainMenu[-id - 1];
        mainOS->FileOpenFromMainMenu = true;
        mainOS->ChangeMenu(new FileBrowser(mainOS));
        return;
    }

    auto &item = mainOS->allApps[id];
    if (item.onLaunch)
        item.onLaunch();
    if (ShowInfoWindow)
        Draw();
}

String MainMenuV2::entryName(int id) const
{
    if (id >= 0)
        return label(mainOS->allApps[id].name);
    const String &path = mainOS->filesInMainMenu[-id - 1];
    return path.substring(path.lastIndexOf('/') + 1);
}

void MainMenuV2::Draw()
{
    if (mainOS->screenOff)
        return;

    auto &canvas = mainOS->sprite;
    const int height = SCREEN_H - mainOS->TopBarYsize;
    if (!canvas.createSprite(SCREEN_W, height))
        return;
    canvas.setFont(&fonts::Font0);
    canvas.setTextSize(1);
    canvas.setTextWrap(false);
    canvas.fillSprite(Paper);
    if (!wallpaperPath.isEmpty())
        canvas.drawPngFile(static_cast<fs::FS &>(SD), wallpaperPath.c_str(), 0, 0, SCREEN_W, height);

    canvas.fillRect(0, 0, SCREEN_W, 18, Ink);
    if (searching)
    {
        printAt(canvas, 6, 5, Amber, "FIND");
        printAt(canvas, 42, 5, TFT_WHITE, query + "_");
    }
    else
    {
        for (int i = 0; i < TabCount; ++i)
        {
            int x = i * 60;
            printAt(canvas, x + 7, 5, i == tab ? Amber : Muted, Tabs[i]);
            if (i == tab)
                canvas.fillRect(x + 5, 15, 49, 2, Amber);
        }
    }

    canvas.fillRoundRect(5, 22, 150, 74, 4, Paper);
    canvas.fillRoundRect(160, 22, 75, 74, 4, Panel);
    const int count = entries.size();
    const int first = (selected / Rows) * Rows;
    for (int row = 0; row < Rows && first + row < count; ++row)
    {
        const int pos = first + row;
        const int y = 22 + row * RowHeight;
        const int id = entries[pos];
        const bool current = pos == selected;
        if (current)
            canvas.fillRoundRect(5, y, 150, 14, 3, Amber);
        else
            canvas.drawFastHLine(9, y + 13, 142, Panel);
        const uint16_t textColor = current ? Ink : TFT_WHITE;
        printAt(canvas, 10, y + 3, textColor, fit(entryName(id), 21));
        if (id >= 0 && mainOS->allApps[id].type == CATEGORY)
            printAt(canvas, 143, y + 3, textColor, ">");
    }
    if (entries.empty())
        printAt(canvas, 10, 27, Muted, "No matches");

    printAt(canvas, 167, 28, Amber, searching ? "RESULTS" : "BROWSE");
    printAt(canvas, 167, 43, TFT_WHITE, String(count ? selected + 1 : 0) + " / " + count);
    canvas.drawFastHLine(167, 55, 60, Muted);
    printAt(canvas, 167, 63, Muted, "microSD");
    printAt(canvas, 167, 77, mainOS->haveSDcard ? TFT_WHITE : Amber,
            mainOS->haveSDcard ? "Ready" : "Missing");

    canvas.fillRect(0, 101, SCREEN_W, 16, Ink);
    printAt(canvas, 7, 105, Muted, searching ? "Type: filter   Enter: open   Esc: back"
                                           : "< > tabs  ^ v list  F search  I info");

    if (ShowInfoWindow || details)
        drawDetails(canvas);

    canvas.pushSprite(0, 0);
    canvas.deleteSprite();
}

void MainMenuV2::drawDetails(M5Canvas &canvas) const
{
    canvas.fillRoundRect(10, 8, 220, 101, 5, Ink);
    canvas.drawRoundRect(10, 8, 220, 101, 5, Amber);
    String title;
    String description;
    if (ShowInfoWindow)
    {
        title = "Cardputer ADV";
        description = "CPU " + String(getCpuFrequencyMhz()) + " MHz\n";
        if (mainOS->haveSDcard)
        {
            const float gib = 1073741824.0f;
            description += "microSD " + String(SD.usedBytes() / gib, 1) + " / "
                         + String(SD.totalBytes() / gib, 1) + " GiB";
        }
        else
        {
            description += "microSD missing";
        }
    }
    else
    {
        const int id = entries[selected];
        title = entryName(id);
        description = id < 0 ? mainOS->filesInMainMenu[-id - 1] : mainOS->allApps[id].HelpText;
        if (description.isEmpty())
            description = "Press Enter to open.";
    }
    printAt(canvas, 17, 15, Amber, fit(title, 33));
    canvas.setClipRect(17, 30, 207, 64);
    canvas.setTextWrap(true);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(17, 30);
    canvas.print(description.substring(0, 210));
    canvas.setTextWrap(false);
    canvas.clearClipRect();
    canvas.fillRect(14, 95, 212, 11, Ink);
    printAt(canvas, 17, 96, Muted, "Esc: close");
}
