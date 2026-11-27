
#include "MyOS.h"
#include "Classes/MainMenuV2.h"
#include <Preferences.h>
Preferences prefsForRestart;
#include "Fonts/Ariel12.h"
#if defined(COMPILE_WIFI_THINGS)
#include "Classes/EspProjectRC/EspProjectRemoteControl.h"
#endif
#include <ArduinoJson.h>
#include "Pic/TopBarIcons.c"
#include "Function.h"
#include "Classes/RecordV2.h"
#include "Fonts/DryBrush15.h"
#include "Classes/FileBrowser.h"
#include "Classes/RecordV2.h"
#include "Classes/GamesV2.h"
#include "esp_task_wdt.h" // Watchdog timer

void MyOS::showBrandScreen()
{
    auto &display = M5Cardputer.Display;
    display.fillScreen(0x0823);
    display.fillRect(12, 34, 4, 48, 0x366F);
    display.setTextSize(3);
    display.setTextColor(WHITE);
    display.setCursor(27, 47);
    display.print("L.ehDevOS");
    display.setTextSize(1);
    display.setCursor(27, 83);
    display.print("Cardputer ADV");
    display.setCursor(12, 115);
    display.print("Based on AdvanceOS by bomberman30");
    display.setTextColor(BLACK);
}

//  Stteper Variable
static elapsedMillis sampleTimer;
static elapsedMillis debounceTimer;
static const uint32_t SAMPLE_INTERVAL = 50;   // every 50ms ≈ 20Hz
static const uint32_t STEP_DEBOUNCE_MS = 300; // prevent double-tap

static float baseline = 9.81; //(EMA)
static const float BASELINE_ALPHA = 0.02;
static const float STEP_THRESHOLD = 1.0;

// sd define
#define SD_SCK 40
#define SD_MISO 39
#define SD_MOSI 14
#define SD_CS 12
void DrawWordWrap(M5Canvas &spr, String text, int x, int y, int maxWidth, int lineHeight)
{
    String word = "";
    String line = "";

    for (int i = 0; i < text.length(); i++)
    {
        char c = text[i];

        if (c == ' ' || c == '\n')
        {
            String testLine = line;
            if (testLine.length() > 0)
                testLine += " ";
            testLine += word;

            if (spr.textWidth(testLine) > maxWidth)
            {
                spr.drawString(line, x, y);
                y += lineHeight;
                line = word;
            }
            else
            {
                if (line.length() > 0)
                    line += " ";
                line += word;
            }

            word = "";

            if (c == '\n')
            {
                spr.drawString(line, x, y);
                y += lineHeight;
                line = "";
            }
        }
        else
        {
            word += c;
        }
    }

    if (word.length() > 0)
    {
        String testLine = line;
        if (testLine.length() > 0)
            testLine += " ";
        testLine += word;

        if (spr.textWidth(testLine) > maxWidth)
        {
            spr.drawString(line, x, y);
            y += lineHeight;
            line = word;
        }
        else
        {
            if (line.length() > 0)
                line += " ";
            line += word;
        }
    }

    if (line.length() > 0)
        spr.drawString(line, x, y);
}
String getHeapInfoKB()
{
    uint32_t total = ESP.getHeapSize();
    uint32_t free = ESP.getFreeHeap();
    uint32_t used = total - free;

    String s;
    s += "Heap Total: " + String(total / 1024) + " KB\n";
    s += "Heap Used : " + String(used / 1024) + " KB\n";
    // s += "Heap Free : " + String(free  / 1024) + " KB";
    return s;
}
char MyOS::AskForAnyKey(String prompt)
{
    while (true)
    {
        M5Cardputer.update();

        sprite.createSprite(SCREEN_W, SCREEN_H);
        sprite.fillSprite(TFT_BLACK);
        sprite.setTextSize(1);
        sprite.setTextColor(TFT_WHITE);
        DrawWordWrap(sprite, prompt, 10, 20, 220, 12);
        sprite.setTextColor(TFT_DARKGREY);
        sprite.setCursor(10, 100);
        sprite.print("BKSP = cancel");
        sprite.pushSprite(0, 0);
        sprite.deleteSprite();

        if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed())
        {
            Keyboard_Class::KeysState status = M5Cardputer.Keyboard.keysState();

            if (status.del) return 0; // cancelled
            if (status.enter) return KEY_ENTER; 

            if (!status.word.empty())
                return status.word[0];
        }
        delay(10);
    }
}
bool MyOS::AskSomthing(String Question)
{
    bool TheUserAnswer = false;
    bool theAnswer = false;
    while (!TheUserAnswer)
    {
        sprite.createSprite(240, 135 - TopBarYsize);
        sprite.unloadFont();
        sprite.setTextWrap(true);
        sprite.setTextSize(1);
        // content
        sprite.fillSprite(ORANGE);
        sprite.setTextColor(BLACK);

        // sprite.setCursor(10, 5);
        // sprite.print(Question);
        DrawWordWrap(sprite, Question, 10, 5, 220, 12);

        sprite.setCursor(10, 85);
        sprite.print("Press The Key To Answer");
        sprite.setCursor(30, 100);
        sprite.setTextColor(GREEN);
        sprite.print("Y");

        sprite.setCursor(150, 100);
        sprite.setTextColor(RED);
        sprite.print("N");

        sprite.pushSprite(0, 0);

        sprite.deleteSprite();
        M5Cardputer.update();

        if (NewKey.ifKeyJustPress('y'))
        {
            TheUserAnswer = true;
            theAnswer = true;
        }
        if (NewKey.ifKeyJustPress('n'))
        {
            TheUserAnswer = true;
            theAnswer = false;
        }
    }

    return theAnswer;
}

String MyOS::AskFromUserForString(String Question, bool NoSpecialChar, bool PasswordMode, bool OnlyDigit)
{
    String UserInput = "";
    bool Finished = false;

    while (!Finished)
    {
        M5Cardputer.update();

        sprite.createSprite(240, 135 - TopBarYsize);
        sprite.fillSprite(ORANGE);
        sprite.unloadFont();
        sprite.setTextSize(1);
        sprite.setTextColor(BLACK);
        // sprite.setCursor(10, 5);
        // sprite.print(Question);
        DrawWordWrap(sprite, Question, 10, 5, 220, 12);

        sprite.drawRect(5, 45, 230, 30, BLACK);

        // --- Password Mode Logic ---
        sprite.setCursor(10, 55);
        if (PasswordMode)
        {
            String masked = "";
            for (int i = 0; i < UserInput.length(); i++)
            {
                masked += "*";
            }
            sprite.print(masked + "_");
        }
        else
        {
            sprite.print(UserInput + "_");
        }
        // ---------------------------

        sprite.setCursor(10, 85);
        sprite.setTextColor(BLUE);
        sprite.print("Press ENTER to confirm");
        sprite.pushSprite(0, 0);
        sprite.deleteSprite();

        if (M5Cardputer.Keyboard.isChange())
        {
            if (M5Cardputer.Keyboard.isPressed())
            {
                Keyboard_Class::KeysState status = M5Cardputer.Keyboard.keysState();

                if (status.del && UserInput.length() > 0)
                {
                    UserInput.remove(UserInput.length() - 1);
                }

                for (auto i : status.word)
                {
                    if (NoSpecialChar)
                    {
                        if (isAlphaNumeric(i) || i == '_' || i == '-' || i == ' ')
                        {
                            UserInput += i;
                        }
                    }
                    else if (OnlyDigit)
                    {
                        if (isDigit(i))
                        {
                            UserInput += i;
                        }
                    }
                    else
                    {
                        UserInput += i;
                    }
                }
            }
        }

        if (NewKey.ifKeyJustPress(KEY_ENTER))
        {
            if (UserInput.isEmpty())
            {
                ShowOnScreenMessege("Entry Empty!");
            }
            else
            {
                Finished = true;
            }
        }
        delay(10);
    }

    return UserInput;
}
int MyOS::AskForColor(String Question, uint16_t DefaultColor)
{
    // split color
    uint8_t r = (DefaultColor >> 11) & 0x1F;
    uint8_t g = (DefaultColor >> 5) & 0x3F;
    uint8_t b = (DefaultColor & 0x1F);

    r = (r * 255) / 31;
    g = (g * 255) / 63;
    b = (b * 255) / 31;

    // color (Presets)
    int PreviwColorsCount = 12;
    uint16_t presetColors[PreviwColorsCount] = {BLACK, WHITE, SILVER, RED, YELLOW, BLUE, PURPLE, MAROON, GREEN, BROWN, PINK, CYAN, DARKCYAN};
    char presetLabels[PreviwColorsCount] = {'1', '2', '3', '4', '5', '6', '7', '8', '9', '0', 'q', 'w', 'e'};

    int selectedBar = 0;
    bool confirmed = false;

    while (!confirmed)
    {
        M5Cardputer.update();
        uint16_t currentColor = M5Cardputer.Display.color565(r, g, b);

        sprite.createSprite(240, 135 - TopBarYsize);
        sprite.fillSprite(currentColor);
        sprite.unloadFont();
        sprite.setTextSize(1);
        sprite.setTextColor(WHITE, BLACK);
        // sprite.setCursor(10, 5);
        // sprite.print(Question);
        DrawWordWrap(sprite, Question, 10, 1, 220, 12);
        const char *names[3] = {"R", "G", "B"};
        uint8_t *values[3] = {&r, &g, &b};
        uint16_t barColors[3] = {RED, GREEN, BLUE};

        for (int i = 0; i < 3; i++)
        {
            int y = 12 + (i * 12);
            sprite.setTextColor(i == selectedBar ? YELLOW : WHITE, BLACK);
            sprite.setCursor(5, y);
            sprite.print(i == selectedBar ? ">" : " ");
            sprite.setCursor(20, y);
            sprite.printf("%s: %3d", names[i], *values[i]);
            sprite.drawRect(70, y, 155, 12, BLACK);
            sprite.fillRect(71, y + 1, (int)(*values[i] * 0.6), 10, barColors[i]);
        }

        for (int i = 0; i < PreviwColorsCount; i++)
        {
            int xPos = 2 + (i * 15);
            int yPos = 80;
            sprite.fillRect(xPos, yPos, 13, 12, presetColors[i]);
            sprite.drawRect(xPos, yPos, 13, 12, WHITE);

            sprite.setTextColor(WHITE, BLACK);
            sprite.setCursor(xPos + 6, yPos - 10);
            sprite.print(presetLabels[i]);
        }
        sprite.setCursor(10, 50);
        sprite.print("Press Key To Quick Color Select");
        sprite.setCursor(10, 100);
        sprite.print("Press Arrows to select ENTER To Select");
        /*      char hexBuf[10];
             sprintf(hexBuf, "#%02X%02X%02X", r, g, b);
             sprite.setTextColor(WHITE, BLACK);
             sprite.setCursor(10, 85);
             sprite.printf("HEX: %s  INT: %d", hexBuf, currentColor);
      */
        sprite.pushSprite(0, 0);
        sprite.deleteSprite();

        // input hanlde
        for (int i = 0; i < PreviwColorsCount; i++)
        {
            if (NewKey.ifKeyJustPress(presetLabels[i]))
            {
                uint16_t pCol = presetColors[i];
                r = ((pCol >> 11) & 0x1F) * 255 / 31;
                g = ((pCol >> 5) & 0x3F) * 255 / 63;
                b = (pCol & 0x1F) * 255 / 31;
            }
        }

        if (NewKey.ifKeyJustPress('.'))
            selectedBar = (selectedBar + 1) % 3;
        if (NewKey.ifKeyJustPress(';'))
            selectedBar = (selectedBar - 1 + 3) % 3;

        uint8_t *currentVal = values[selectedBar];
        if (NewKey.Key_Press_1_Click_And_After_Few_MS_RepeatClick('/', 200, 1))
        {
            *currentVal = (*currentVal < 251) ? *currentVal + 5 : 255;
        }
        if (NewKey.Key_Press_1_Click_And_After_Few_MS_RepeatClick(',', 200, 1))
        {
            *currentVal = (*currentVal > 4) ? *currentVal - 5 : 0;
        }

        if (NewKey.ifKeyJustPress(KEY_ENTER))
            confirmed = true;

        delay(5);
    }

    return M5Cardputer.Display.color565(r, g, b);
}

void MyOS::AddFilePathToArrayOfMAinMenu(String Path)
{
    // בדיקה שהנתיב לא כבר קיים
    for (const String &p : filesInMainMenu)
        if (p == Path)
        {
            ShowOnScreenMessege("File Alredy In Main Menu");
            return;
        }

    filesInMainMenu.push_back(Path);
    ShowOnScreenMessege("File Added To Main Menu", 1000);
    saveSettings();
}

void MyOS::RemoveFilePathFromArrayOfMAinMenu(String Path)
{
    for (int i = 0; i < (int)filesInMainMenu.size(); i++)
    {
        if (filesInMainMenu[i] == Path)
        {
            filesInMainMenu.erase(filesInMainMenu.begin() + i);
            ShowOnScreenMessege("File Removed From Main Menu", 1000);
            saveSettings();
            return;
        }
    }
    ShowOnScreenMessege("File Not Exist in Main Menu", 3000);
}

void MyOS::begin()
{

    rtc.setTime(0, 0, 0, 1, 1, 2025); // או לסנכרן דרך NTP
    // app load code
    prefsForRestart.begin("app", true);
    LastAppInstalledPath = prefsForRestart.getString("AppLoadedPath", "");
    TryToRunApp = prefsForRestart.getBool("TryToRunApp", false);
    RunAppSucsses = prefsForRestart.getBool("RunAppSucsses", false);
    prefsForRestart.end();

    if (TryToRunApp)
    {
        TryToRunApp = false;
        prefsForRestart.begin("app", false);
        prefsForRestart.putBool("TryToRunApp", false);
        if (RunAppSucsses)
        {
            prefsForRestart.putBool("RunAppSucsses", false);
            RunAppSucsses = false;
        }
        else // if try app to load failed
        {
            LastAppInstalledPath = "";
            prefsForRestart.putString("AppLoadedPath", "");
        }
        prefsForRestart.end();
    }
    // end of app load code

    // Serial.print("start");
    //  step counter var
    steps = 0;
    baseline = 9.81;
    sampleTimer = 0;
    debounceTimer = STEP_DEBOUNCE_MS;

    lastTimeRotationUpdate = millis();

    // M5Cardputer.begin(true);
    auto cfg = M5.config();

    M5Cardputer.begin();
    M5Cardputer.Display.setRotation(1);

    // M5Cardputer.Speaker.begin();

    cfg.external_speaker.hat_spk = true;

    // If you want to play sound from HAT Speaker2, write this
    //  cfg.external_speaker.hat_spk2       = true;

    // If you want to play sound from ATOMIC Speaker, write this
    cfg.external_speaker.atomic_spk = true;

    M5.begin(cfg);

    { /// custom setting
        auto spk_cfg = M5.Speaker.config();
        /// Increasing the sample_rate will improve the sound quality instead of increasing the CPU load.
        spk_cfg.sample_rate = 96000; // default:64000 (64kHz)  e.g. 48000 , 50000 , 80000 , 96000 , 100000 , 128000 , 144000 , 192000 , 200000
        M5.Speaker.config(spk_cfg);
    }

    M5.Speaker.begin();

    SPI.begin(SD_SCK, SD_MISO, SD_MOSI); // set sd card
    if (!SD.begin(SD_CS))
    {
        Serial.println(F("ERROR: SD Mount Failed!"));
        haveSDcard = false;
        ShowOnScreenMessege("you don't have SD card Most Of The Functions will Not Work Or The OS will Crush in some menu", 10000);
    }
    loadSettings();
    if (CurrentThemeSelectedPath != "")
    {
        LoadTheme(CurrentThemeSelectedPath);
    }
    M5Cardputer.Display.setBrightness(brightness);
    // SPI.end();
    //  M5.Imu.begin();

    // logo

    if (loadFastBootVar() == 0) // normal boot show boot logo!!
    {
        showBrandScreen();
        delay(2000);
    }
    // vTaskSuspend(taskCore2Handle); // suspand the task
    // vTaskResume(taskCore2Handle);  // resume the task
    // vTaskDelete(taskCore2Handle);  // delete the task
    // taskCore2Handle = nullptr;     // after delete set to null
    if (loadFastBootVar() == 0 || loadFastBootVar() == 1) // normal boot or fast boot+
    {
        SetFastBootVar(0);
        //  saveSettings();

        currentApp = new MainMenuV2(this);
        currentApp->TopOffset = TopBarYsize;
        currentApp->Begin();
    }
    else if (loadFastBootVar() == 2) // boot to record
    {
        SetFastBootVar(0);
        // saveSettings();
        currentApp = new RecordV2(this);
        currentApp->TopOffset = TopBarYsize;
        currentApp->Begin();
    }
    else if (loadFastBootVar() == 3) // boot to Esp remote
    {
        // showTopBar = false;

        SetFastBootVar(0);
        //  saveSettings();
#if defined(COMPILE_WIFI_THINGS)

        currentApp = new EspProjectRemoteControl(this);
#endif
        currentApp->TopOffset = TopBarYsize;
        currentApp->Begin();
    }
    else if (loadFastBootVar() == 4) // boot to File Explorer
    {
        // showTopBar = false;
        currentPath = FromFilePathToFolderPath(FileSelectedInFS);
        currentMenuIndex = 1;
        SetFastBootVar(0);
        //  saveSettings();
        currentApp = new FileBrowser(this);
        currentApp->TopOffset = TopBarYsize;
        currentApp->Begin();
    }
    else if (loadFastBootVar() == 5) // boot to emulator not working deleted!!!
    {
        // showTopBar = false;

        SetFastBootVar(0);
        //  saveSettings();

        currentApp->TopOffset = TopBarYsize;
        currentApp->Begin();
    }
    else if (loadFastBootVar() == 6) // boot to Recorder
    {
        // showTopBar = false;

        SetFastBootVar(0);
        //  saveSettings();
        currentApp = new RecordV2(this);
        currentApp->TopOffset = TopBarYsize;
        currentApp->Begin();
    }
    else if (loadFastBootVar() == 7) // boot to GamesV2
    {
        showTopBar = false;
        currentMenuIndex = 7; // to fix if wrong index
        SetFastBootVar(0);
        //  saveSettings();
        currentApp = new GamesV2(this);
        currentApp->TopOffset = TopBarYsize;
        currentApp->Begin();
    }
    else if (loadFastBootVar() == 8) // alarm Clock fast boot
    {
        bool Play = true;
        SetFastBootVar(0);
        ShowOnScreenMessege("To Stop The Alarm Press Restart Or Use Turn Off Switch", 2);
        for (int vol = 10; vol <= 150; vol += 15)
        {
            M5Cardputer.Speaker.setVolume(vol); // הגדרת עוצמה (0-255)

            for (int i = 0; i < 3; i++)
            {

                M5Cardputer.Speaker.tone(1000, 100); // צפצוף קצר בתדר גבוה
                delay(150);

                M5Cardputer.Speaker.tone(1500, 100); // צפצוף שני בטון שונה (נשמע כמו אזעקה)
                delay(150);
            }
        }
        for (int i = 0; i < 7; i++)
        {

            M5Cardputer.Speaker.tone(1000, 100); // צפצוף קצר בתדר גבוה
            delay(150);

            M5Cardputer.Speaker.tone(1500, 100); // צפצוף שני בטון שונה (נשמע כמו אזעקה)
            delay(150);
        }
        esp_deep_sleep_start();
    }

    // String ff=AskFromUserForString("what the file name?");
    // ShowOnScreenMessege(ff,10000);
}
void MyOS::loop()
{
    M5Cardputer.update();
    // screen dim timer
    if (M5Cardputer.Keyboard.isPressed())
    {
        TurnOffTimer = 0;
        DimTimer = 0;
        // lastInputTime = millis();
        if (screenOff)
        {
            M5Cardputer.Display.setBrightness(brightness);
            screenOff = false;
        }
    }

    if (NewKey.ApplyPushedKeyEveryMS('-', 20)) // volume down
    {
        // uint8_t v = mainOS->volume;

        volume -= 3;
        if (volume <= 0)
        {
            volume = 0;
        }
        M5Cardputer.Speaker.setVolume(volume);
        //  outRes->SetGain(M5.Speaker.getVolume() / 255.0);
    }
    if (NewKey.ApplyPushedKeyEveryMS('=', 20)) // volume up
    {
        // uint8_t v = M5.Speaker.getVolume();

        volume += 3;
        if (volume >= 255)
        {
            volume = 255;
        }
        M5.Speaker.setVolume(volume);
        // outRes->SetGain(M5.Speaker.getVolume() / 255.0);
    }
    // takein screenshot of the screen
    if (M5Cardputer.BtnA.wasPressed())
    {
        SD.mkdir("/AdvanceOS/Screenshots");

        if (saveScreenshot("/AdvanceOS/Screenshots/screen_" + String(millis()) + ".bmp"))
        {
            ShowOnScreenMessege("image Saved in \"AdvanceOS\\Screenshots\" folder", 2000);
        }
    }

    if (TurnOffTimer > TimeToTurnOff)
    {
        esp_deep_sleep_start();
    }
    // if time pass turn off the display
    if (DimTimer > ScreenDimInTimeSecond && !screenOff)
    {
        M5Cardputer.Display.setBrightness(0);
        screenOff = true;
    }
    // loop for music player if loaded
    if (CurrentMusic != nullptr)
    {
        CurrentMusic->Loop();
        if (CurrentMusic->Focused)
        {
            fucisOnPlayer = true;
        }
        else
        {
            fucisOnPlayer = false;
        }
    }
    // if old class Marked to delete... delete it!!, free memory
    if (appToDelete != nullptr)
    {
        appToDelete->OnExit();
        delete appToDelete;
        appToDelete = nullptr;
        // Serial.println("Memory Cleaned Up Safely");
    }
    if (DeleteMusicPlayer)
    {
        DeleteMusicPlayer = false;
        if (CurrentMusic != nullptr)
        {
            delete CurrentMusic;
            CurrentMusic = nullptr;
        }
    }
    // loop for other classes
    if (currentApp != nullptr && fucisOnPlayer == false)
    {
        currentApp->Loop();
    }

    TimerLoop();
    if (StepCounterWork)
    {
        StepCounterLoop();
    }

    if (!screenOff)
    {
        Draw();
    }
}
void MyOS::Draw()
{
    UpdateTopBar();
}
void MyOS::ChangeMenu(GlobalParentClass *newApp)
{
    sprite.deleteSprite();
    sprite2.deleteSprite();
    sprite3.deleteSprite();
    // sprite4.deleteSprite();
    if (currentApp != nullptr)
    {
        // currentApp->OnExit();
        appToDelete = currentApp; // mark the app to delete after the finish of the loop

        currentApp->AddWillBeDeleted = true;
    }
    /*     if (CurrentMusic == nullptr)
        {
            CurrentMusic->OnExit();
        } */
    currentApp = newApp;
    if (currentApp != nullptr)
        currentApp->Begin();
    currentApp->TopOffset = TopBarYsize;
    showTopBar = currentApp->showTopBar;
    sprite.setTextDatum(TL_DATUM);
}
void MyOS::EnterMusicPlayer(bool Focus)
{
    ShowOnScreenMessege("loading Music Player", 1);
    sprite.deleteSprite();
    sprite2.deleteSprite();
    sprite3.deleteSprite();
    // sprite4.deleteSprite();
    /*   if (currentApp != nullptr)
      {
          //currentApp->OnExit();
          // appToDelete = currentApp;// mark the app to delete after the finish of the loop
      } */
    if (CurrentMusic == nullptr)
    {
        CurrentMusic = new MusicPlayerV2(this);
        CurrentMusic->Begin();
    }
    else
    {
        CurrentMusic->Begin();
    }
    if (Focus)
    {
        CurrentMusic->Focused = true;
        CurrentMusic->TopOffset = TopBarYsize;
        showTopBar = CurrentMusic->showTopBar;
    }
    else
    {
        CurrentMusic->Focused = false;
    }
}
void MyOS::ExitMusicPlayer()
{
    CurrentMusic->Focused = false;
}
void MyOS::getRGB_from_HEX(uint16_t hex565, uint8_t &r, uint8_t &g, uint8_t &b)
{
    r = ((hex565 >> 11) & 0x1F) << 3;
    g = ((hex565 >> 5) & 0x3F) << 2;
    b = (hex565 & 0x1F) << 3;
}
void MyOS::LoadTheme(String path, bool SetAsDefault)
{
    if (!SD.exists(path.c_str()))
    {
        Serial.println("theme file not found");
        return;
    }

    File file = SD.open(path.c_str(), FILE_READ);
    if (!file)
    {
        Serial.println("Failed to open theme file");
        return;
    }

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, file);
    file.close();

    if (err)
    {
        Serial.print("JSON error: ");
        Serial.println(err.c_str());
        return;
    }

    BAR_COLOR_1 = doc["BAR_COLOR_1"] | 0x1C5F;
    BAR_COLOR_2 = doc["BAR_COLOR_2"] | ILI9341_NAVY;

    BAR_TEXT_COLOR = doc["BAR_TEXT_COLOR"] | 0xFFFF;
    BACKGROUND_COLOR = doc["BACKGROUND_COLOR"] | BLACK;

    ShowWallpaperInMainMenu = doc["ShowWallpaperInMainMenu"] | true;

    if (SetAsDefault)
    {
        CurrentThemeSelectedPath = path;
        saveSettings();
    }
}
bool MyOS::SaveCurrentTheme(String Custom_path)
{

    String Path = "";

    if (Custom_path == "") // no specipic path

    {
        String themeName = AskFromUserForString("What Is The Theme Name?");

        Path += "/AdvanceOS/Theme";
        SD.mkdir(Path); // folder for the theme
        Path += "/";
        Path += themeName;
        SD.mkdir(Path); // folder for the theme

        Path += "/";
        Path += themeName;
        Path += ".thm"; // file in the theme folder}
    }
    JsonDocument Theme;
    Theme["BAR_COLOR_1"] = BAR_COLOR_1;
    Theme["BAR_COLOR_2"] = BAR_COLOR_2;
    Theme["BAR_TEXT_COLOR"] = BAR_TEXT_COLOR;
    Theme["BACKGROUND_COLOR"] = BACKGROUND_COLOR;
    Theme["ShowWallpaperInMainMenu"] = ShowWallpaperInMainMenu;
    /*     Theme["MENU_1_MUSIC_COLOR_1"] = MENU_1_MUSIC_COLOR_1;
        Theme["MENU_1_MUSIC_COLOR_2"] = MENU_1_MUSIC_COLOR_2;

        Theme["MENU_2_FILES_COLOR_1"] = MENU_2_FILES_COLOR_1;
        Theme["MENU_2_FILES_COLOR_2"] = MENU_2_FILES_COLOR_2;

        Theme["MENU_3_BOT_COLOR_1"] = MENU_3_BOT_COLOR_1;
        Theme["MENU_3_BOT_COLOR_2"] = MENU_3_BOT_COLOR_2;

        Theme["MENU_4_NOTES_COLOR_1"] = MENU_4_NOTES_COLOR_1;
        Theme["MENU_4_NOTES_COLOR_2"] = MENU_4_NOTES_COLOR_2;

        Theme["MENU_4_PAINT_COLOR_1"] = MENU_4_PAINT_COLOR_1;
        Theme["MENU_4_PAINT_COLOR_2"] = MENU_4_PAINT_COLOR_2;

        Theme["MENU_4_COMPOSER_COLOR_1"] = MENU_4_COMPOSER_COLOR_1;
        Theme["MENU_4_COMPOSER_COLOR_2"] = MENU_4_COMPOSER_COLOR_2;

        Theme["MENU_5_EXTRA_COLOR_1"] = MENU_5_EXTRA_COLOR_1;
        Theme["MENU_5_EXTRA_COLOR_2"] = MENU_5_EXTRA_COLOR_2;

        Theme["MENU_7_SETTINGS_COLOR_1"] = MENU_7_SETTINGS_COLOR_1;
        Theme["MENU_7_SETTINGS_COLOR_2"] = MENU_7_SETTINGS_COLOR_2; */
    File file;
    if (Custom_path == "")
    {
        file = SD.open(Path, FILE_WRITE);
        if (!file)
        {

            ShowOnScreenMessege("Failed to open file");
            return false;
        }
    }
    else // custom path edit specifit theme file
    {
        file = SD.open(Custom_path, FILE_WRITE);
        if (!file)
        {
            ShowOnScreenMessege("Failed to open file");
            return false;
        }
    }

    serializeJson(Theme, file);
    file.close();

    return true;
}
void MyOS::ResetToDefaultTheme()
{
    if (CurrentThemeSelectedPath == "")
    {
        ShowOnScreenMessege("Dafault Theme Alredy Selected", 2000);
        return;
    }
    BAR_COLOR_1 = 0x1C5F;
    BAR_COLOR_2 = ILI9341_NAVY;

    BAR_TEXT_COLOR = 0xFFFF;
    BACKGROUND_COLOR = BLACK;
    ShowWallpaperInMainMenu = true;

    CurrentThemeSelectedPath = "";

    saveSettings();
}
void MyOS::SetFontForSprite(M5Canvas &spriteReff)
{
    switch (FontSelected)
    {
    case 0:
        spriteReff.unloadFont();
        break;
    case 1:
        spriteReff.loadFont(ariel10BoldMT);
        break;
    default:
        break;
    }
}

static const size_t LAUNCHER_SPIFFS_SIZE = 1 * 1024 * 1024; // 1 MB
bool MyOS::isInBruceLauncherNormalLayout()
{
    const esp_partition_t *spiffs =
        esp_partition_find_first(ESP_PARTITION_TYPE_DATA,
                                 ESP_PARTITION_SUBTYPE_DATA_SPIFFS,
                                 "spiffs");

    if (!spiffs)
    {
        printf("[GUARD] No SPIFFS partition with label 'spiffs' found, aborting.\n");
        return false;
    }

    printf("[GUARD] Current SPIFFS size: 0x%X (%u KB)\n",
           (unsigned)spiffs->size, (unsigned)(spiffs->size / 1024));

    if (spiffs->size != LAUNCHER_SPIFFS_SIZE)
    {
        printf("[GUARD] SPIFFS size != 1 MiB (launcher layout), aborting.\n");
        return false;
    }

    printf("[GUARD] Launcher layout detected (SPIFFS = 1 MiB).\n");
    return true;
}
void MyOS::PlayCuteEvilTone()
{

    if (UI_SOUND == false)
    {
        return;
    }
    int vol = M5Cardputer.Speaker.getVolume();
    M5Cardputer.Speaker.setVolume(30);

    const int BASE_FREQ = 1800;
    const int RAND_RANGE = 600;
    const int DURATION = 20;

    int freq = BASE_FREQ + random(-RAND_RANGE, RAND_RANGE);
    freq = constrain(freq, 1200, 2600);
    M5Cardputer.Speaker.tone(freq, DURATION);
    delay(25);
    M5Cardputer.Speaker.setVolume(vol);
}
void MyOS::SampleGyroscope()
{
    unsigned long currentTime = millis();
    float deltaTime = (currentTime - lastTimeRotationUpdate) / 1000.0f;
    lastTimeRotationUpdate = currentTime;
    float gz = 0;
    float gy = 0;
    float gx = 0;

    M5.Imu.getGyroData(&gx, &gy, &gz);
    CardputerRotationZ += gz * deltaTime;
    CardputerRotationX += gx * deltaTime;
    CardputerRotationY += gy * deltaTime;
}

// צבעים

#define XP_RED RED
#define XP_GREEN GREEN
#define XP_BLUE BLUE
#define XP_YELLOW YELLOW

void MyOS::UpdateTopBar()
{
    if (!showTopBar)
        return;

    TopBarSprite.createSprite(240, TopBarYsize);

    // --- רקע 2 צבעים ---
    int half = TopBarYsize / 2;
    TopBarSprite.fillRect(0, 0, 240, half, BAR_COLOR_1);
    TopBarSprite.fillRect(0, half, 240, TopBarYsize - half, BAR_COLOR_2);

    // --- פס שחור עליון ---
    TopBarSprite.drawFastHLine(0, 0, 240, TFT_BLACK);

    // =====================
    // צד שמאל: 4 ריבועים (2x2) + "advanceOS"
    // =====================
    int sqSize = (TopBarYsize / 2) - 3;
    int sqGap = 1;
    int sqX = 3;
    int sqY1 = 2;
    int sqY2 = sqY1 + sqSize + sqGap;

    uint16_t colors[4] = {XP_RED, XP_GREEN, XP_BLUE, XP_YELLOW};

    TopBarSprite.fillRect(sqX, sqY1, sqSize, sqSize, colors[0]);
    TopBarSprite.drawRect(sqX, sqY1, sqSize, sqSize, 0x2104);
    TopBarSprite.fillRect(sqX + sqSize + sqGap, sqY1, sqSize, sqSize, colors[1]);
    TopBarSprite.drawRect(sqX + sqSize + sqGap, sqY1, sqSize, sqSize, 0x2104);

    TopBarSprite.fillRect(sqX, sqY2, sqSize, sqSize, colors[2]);
    TopBarSprite.drawRect(sqX, sqY2, sqSize, sqSize, 0x2104);
    TopBarSprite.fillRect(sqX + sqSize + sqGap, sqY2, sqSize, sqSize, colors[3]);
    TopBarSprite.drawRect(sqX + sqSize + sqGap, sqY2, sqSize, sqSize, 0x2104);

    // כיתוב "advanceOS"
    int textX = sqX + 2 * (sqSize + sqGap) + 3;
    int textY = (TopBarYsize - 8) / 2;

    TopBarSprite.setTextColor(0x2124);
    TopBarSprite.setCursor(textX + 1, textY + 1);
    TopBarSprite.print("L.ehDevOS");

    TopBarSprite.setTextColor(BAR_TEXT_COLOR);
    TopBarSprite.setCursor(textX, textY);
    TopBarSprite.print("L.ehDevOS");

    // =====================
    // עדכון סוללה
    // =====================
    if (BatteryUpdateTimer > 20)
    {
        batteryPercent = M5Cardputer.Power.getBatteryLevel();
        BatteryUpdateTimer = 0;
    }

    // =====================
    // צד ימין: Battery
    // =====================
    int vXb = 227;
    int vYb = (TopBarYsize - 10) / 2;
    int vWb = 8;
    int vHb = 12;

    TopBarSprite.drawRect(vXb, vYb, vWb, vHb, BAR_TEXT_COLOR);
    TopBarSprite.fillRect(vXb + 2, vYb - 2, 4, 2, BAR_TEXT_COLOR);

    int fillHb = map(batteryPercent, 0, 100, 0, vHb - 2);
    // 🔴 שינוי: צבע מילוי לבן תמיד (עם אדום בלבד כשנמוך)
    uint16_t batColor = (batteryPercent > 20) ? BAR_TEXT_COLOR : 0xF800;
    TopBarSprite.fillRect(
        vXb + 1,
        vYb + (vHb - 1 - fillHb),
        vWb - 2,
        fillHb,
        batColor);

    TopBarSprite.setTextColor(BAR_TEXT_COLOR);
    String BatteryStatus = String(batteryPercent) + "%";
    int batTextX = vXb - (BatteryStatus.length() * 6) - 2;
    TopBarSprite.setCursor(batTextX, (TopBarYsize - 8) / 2);
    TopBarSprite.print(BatteryStatus);

    // =====================
    // צד ימין: Volume
    // =====================
    int vX = batTextX - 12;
    int vY = 2;
    int vW = 5;
    int vH = TopBarYsize - 4;

    TopBarSprite.drawRect(vX, vY, vW, vH, BAR_TEXT_COLOR);
    int fillH = map(volume, 0, 255, 0, vH - 2);
    // 🔴 שינוי: צבע מילוי לבן (היה צהוב 0xFFE0)
    TopBarSprite.fillRect(
        vX + 1,
        vY + (vH - 1 - fillH),
        vW - 2,
        fillH,
        BAR_TEXT_COLOR);

    drawImageTransparent(vX - 20, 0, 20, 20, SpeakerIcon, [&](int x, int y, uint16_t c)
                         { TopBarSprite.drawPixel(x, y, c); }, 0xF800);

    // =====================
    // 🆕 שעון - מרכז הבר
    // =====================
    String timeStr = rtc.getTime("%H:%M:%S");

    // מחשב מיקום מרכזי מתחת ל-advanceOS
    int clockX = 140 - (timeStr.length() * 3); // ~מרכז ל-font רוחב 6px
    int clockY = (TopBarYsize - 8) / 2;

    // צל
    TopBarSprite.setTextColor(0x2124);
    TopBarSprite.setCursor(clockX + 1, clockY + 1);
    TopBarSprite.print(timeStr);

    // טקסט לבן
    TopBarSprite.setTextColor(BAR_TEXT_COLOR);
    TopBarSprite.setCursor(clockX, clockY);
    TopBarSprite.print(timeStr);

    // =====================
    // אלמנטים נוספים
    // =====================
    if (CurrentMusic != nullptr)
    {
        if (!CurrentMusic->pause && CurrentMusic->isPlaying)
        {
            drawImageTransparent(24, 1, 19, 18, NoteSpriteToolar, [&](int x, int y, uint16_t c)
                                 { TopBarSprite.drawPixel(x, y, c); }, 0xF800);
        }
    }

    if (WifiConnected)
    {
        drawImageTransparent(50, 1, 18, 17, WIFI_PIC, [&](int x, int y, uint16_t c)
                             { TopBarSprite.drawPixel(x, y, c); }, 0xF800);
    }

    if (showMemoryOnScreen)
    {
        TopBarSprite.setTextColor(BAR_TEXT_COLOR, BAR_COLOR_1);
        TopBarSprite.setCursor(2, 1);
        TopBarSprite.print(getHeapInfoKB());
    }

    TopBarSprite.pushSprite(0, 135 - TopBarYsize);
    TopBarSprite.deleteSprite();
}

void MyOS::saveSettings()
{
    if (!SD.begin())
    {
        Serial.println("SD init failed");
        return;
    }

    SD.mkdir("/AdvanceOS");

    JsonDocument doc;
    JsonArray menuOrder = doc["mainScreenIndices"].to<JsonArray>();
    for (int idx : mainScreenIndices)
        menuOrder.add(idx);
    doc["volume"] = volume;
    doc["brightness"] = brightness;
    doc["LastFolderOfSongPlayed"] = LastFolderPlaySongInSave;
    doc["InSong"] = InCurrentSong;

    doc["CustomFontPathToLoadInSave"] = CustomFontPathToLoadInSave;
    doc["ScreenDimInTimeSecond"] = ScreenDimInTimeSecond;
    doc["TextSizeInMenuesSAVE"] = TextSizeInMenuesSAVE;
    doc["TextSizeIntextEditorSAVE"] = TextSizeIntextEditorSAVE;
    doc["UI_SOUND"] = UI_SOUND;
    doc["FONT_SELECTED"] = FontSelected;
    doc["File_Selected"] = FileSelectedInFS;
    // doc["LastAppInstalledPath"] = LastAppInstalledPath;
    doc["showMemoryOnScreen"] = showMemoryOnScreen;
    doc["CurrentThemeSelected"] = CurrentThemeSelectedPath;
    doc["TimeToTurnOff"] = TimeToTurnOff;

    JsonArray filePathsArray = doc["filePathsInMainMenu"].to<JsonArray>();
    for (const String &path : filesInMainMenu)
        filePathsArray.add(path);

    File file = SD.open("/AdvanceOS/settings.json", FILE_WRITE);
    if (!file)
    {
        Serial.println("Failed to open file");
        return;
    }

    serializeJson(doc, file);
    file.close();

    // Serial.println("Settings saved!");
}

void MyOS::loadSettings()
{
    if (!SD.exists("/AdvanceOS/settings.json"))
    {
        Serial.println("Settings file not found");
        return;
    }

    File file = SD.open("/AdvanceOS/settings.json", FILE_READ);
    if (!file)
    {
        Serial.println("Failed to open settings file");
        return;
    }

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, file);
    file.close();

    if (err)
    {
        Serial.print("JSON error: ");
        Serial.println(err.c_str());
        return;
    }

    TimeToTurnOff = doc["TimeToTurnOff"] | 1800;

    volume = doc["volume"] | 50;
    M5Cardputer.Speaker.setVolume(volume);
    brightness = doc["brightness"] | 100;
    LastFolderPlaySongInSave = doc["LastFolderOfSongPlayed"] | "";
    CustomFontPathToLoadInSave = doc["CustomFontPathToLoadInSave"] | "";
    ScreenDimInTimeSecond = doc["ScreenDimInTimeSecond"] | 20;
    InCurrentSong = doc["InSong"] | 0;
    TextSizeInMenuesSAVE = doc["TextSizeInMenuesSAVE"] | 1;
    TextSizeIntextEditorSAVE = doc["TextSizeIntextEditorSAVE"] | 2;
    UI_SOUND = doc["UI_SOUND"] | true;
    FontSelected = doc["FONT_SELECTED"] | 0;
    // LastAppInstalledPath = doc["LastAppInstalledPath"] | "";

    if (doc["filePathsInMainMenu"].is<JsonArray>())
    {
        filesInMainMenu.clear();
        for (const String &path : doc["filePathsInMainMenu"].as<JsonArray>())
            filesInMainMenu.push_back(path);
    }
    FileSelectedInFS = doc["File_Selected"] | "";
    showMemoryOnScreen = doc["showMemoryOnScreen"] | false;
    CurrentThemeSelectedPath = doc["CurrentThemeSelected"] | "";
    if (doc["mainScreenIndices"].is<JsonArray>())
    {
        mainScreenIndices.clear();
        for (int idx : doc["mainScreenIndices"].as<JsonArray>())
            mainScreenIndices.push_back(idx);
    }
}

String MyOS::getFileNameFromPath(const String &path)
{
    int pos = path.lastIndexOf('/');
    if (pos == -1)
        return path;
    return path.substring(pos + 1);
}

String MyOS::GetExtensionLower(const char *filename)
{

    const char *dot = strrchr(filename, '.');
    if (!dot || dot == filename)
        return "none";

    String ext = String(dot + 1);
    ext.toLowerCase();
    return ext;
}

String MyOS::FromFilePathToFolderPath(String FilePath)
{

    if (FilePath.length() == 0)
        return FilePath;

    if (FilePath == "/")
        return "/";

    if (FilePath.endsWith("/"))
        FilePath.remove(FilePath.length() - 1);

    int lastSlash = FilePath.lastIndexOf('/');

    if (lastSlash == -1)
        return FilePath;

    if (FilePath.indexOf('.', lastSlash) == -1)
        return FilePath;

    return FilePath.substring(0, lastSlash);
}

void MyOS::ShowOnScreenMessege(String MSG, int TimeInMs)
{
    M5Cardputer.Display.fillScreen(BLACK);

    M5Cardputer.Display.unloadFont();
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextColor(WHITE);

    int padding = 15;
    int rectW = M5Cardputer.Display.width() - (padding * 2);
    int rectH = M5Cardputer.Display.height() - (padding * 2);
    int rectX = padding;
    int rectY = padding;

    M5Cardputer.Display.drawRoundRect(rectX, rectY, rectW, rectH, 10, YELLOW);

    int textX = rectX + 10;
    int textY = rectY + 10;
    int maxWidth = rectW - 20;
    int lineHeight = 12;

    String word = "";
    String line = "";

    for (int i = 0; i < MSG.length(); i++)
    {
        char c = MSG[i];

        if (c == ' ' || c == '\n')
        {
            String testLine = line;
            if (testLine.length() > 0)
                testLine += " ";
            testLine += word;

            if (M5Cardputer.Display.textWidth(testLine) > maxWidth)
            {
                M5Cardputer.Display.drawString(line, textX, textY);
                textY += lineHeight;
                line = word;
            }
            else
            {
                if (line.length() > 0)
                    line += " ";
                line += word;
            }

            word = "";

            if (c == '\n')
            {
                M5Cardputer.Display.drawString(line, textX, textY);
                textY += lineHeight;
                line = "";
            }
        }
        else
        {
            word += c;
        }
    }

    if (word.length() > 0)
    {
        String testLine = line;
        if (testLine.length() > 0)
            testLine += " ";
        testLine += word;

        if (M5Cardputer.Display.textWidth(testLine) > maxWidth)
        {
            M5Cardputer.Display.drawString(line, textX, textY);
            textY += lineHeight;
            line = word;
        }
        else
        {
            if (line.length() > 0)
                line += " ";
            line += word;
        }
    }

    if (line.length() > 0)
        M5Cardputer.Display.drawString(line, textX, textY);

    if (CurrentMusic != nullptr)
        CurrentMusic->first_frame = true;

    delay(TimeInMs);
}

void MyOS::StepCounterLoop()
{
    if (StepCounterWork)
    {
        if (sampleTimer < SAMPLE_INTERVAL)
            return;

        sampleTimer = 0;

        float ax, ay, az;
        M5.Imu.getAccel(&ax, &ay, &az);

        // magnitude
        float mag = sqrt(ax * ax + ay * ay + az * az);

        // base update
        baseline = baseline * (1.0f - BASELINE_ALPHA) + mag * BASELINE_ALPHA;

        // delta
        float delta = mag - baseline;

        // step cheak
        if (delta > STEP_THRESHOLD)
        {
            if (debounceTimer > STEP_DEBOUNCE_MS)
            {
                steps++;
                debounceTimer = 0;
            }
        }
    }
}
const int RingCount = 7;
int delayBetweenRings = 150;
elapsedMillis ringCounterMillis;
int InRing = 0;

void MyOS::TimerStart(int Second)
{
    remainingSeconds = Second;
    timerRunning = true;

    InRing = 0;
    ringCounterMillis = 0;
}

void MyOS::TimerLoop()
{
    if (timerRunning)
    {
        if (millis() - lastTick >= 1000)
        {
            lastTick = millis();
            if (remainingSeconds > 1)
            {
                remainingSeconds--;
            }
            else
            {
                M5Cardputer.Speaker.end();

                M5Cardputer.Speaker.setVolume(255);
                if (InRing < RingCount)
                {
                    if (ringCounterMillis > delayBetweenRings)
                    {
                        ringCounterMillis = 0;
                        M5Cardputer.Speaker.tone(400, 100);
                        InRing++;
                    }
                }
                else
                {
                    timerRunning = false;
                }
            }
        }
    }
}

void MyOS::SetFastBootVar(int nom) // save var to fareware to survive restart
{
    prefsForRestart.begin("app", false);
    prefsForRestart.putInt("BootTo", nom);
    prefsForRestart.end();
}

int MyOS::loadFastBootVar() // load var after restart
{
    prefsForRestart.begin("app", true);
    int v = prefsForRestart.getInt("BootTo", 0);
    prefsForRestart.end();
    return v;
}

/* void MyOS::LoopCore2(void *pvParameters)
{
    MyOS *mainOS = static_cast<MyOS *>(pvParameters);

    while (1)
    {
    }
} */

void MyOS::AddSongToTheList(const char *path)
{
    if (SongsInTheList > 199) // if pass the array of 200 songs
    {
        return;
    }
    CurrentMusic->SongList[SongsInTheList] = path;
    SongsInTheList++;
}

void MyOS::ClearAllSong()
{
    SongsInTheList = 0;
    InCurrentSong = 0;
}

void MyOS::GetAllSoundFileFromFolderToPlaylist(const char *dirname)
{
    LastFolderPlaySongInSave = dirname;
    saveSettings();
    File root = SD.open(dirname);

    if (!root)
    {
        Serial.println("Failed to open directory");
        return; // Exit function if directory can't be opened
    }

    if (!root.isDirectory())
    {
        Serial.println("Not a directory");
        root.close(); // Close the file handle
        return;       // Exit function if it's not a directory
    }

    // Open the first file in the directory
    File file = root.openNextFile();
    int fileCount = 0;

    // Loop through all files in the directory while fileCount is less than MAX_FILES
    while (file && fileCount < 100) // 100 max files
    {
        // Check if current item is a directory
        if (file.isDirectory())
        {
            file.close();               // Close current file handle
            file = root.openNextFile(); // Get next file in directory
            continue;
        }

        else // if normal file
        {
            // Current item is a file (not a directory)
            const char *name = file.name(); // Get the filename

            // Check if file has .mp3 extension
            // if (hasExtension(name, ".mp3")||hasExtension(name, ".m4a")||hasExtension(name, ".wav"))

            if (FilePathHasExtension(name, ".mp3") || FilePathHasExtension(name, ".wav"))
            {

                String CutrrentScan = name;
                String fullPath = String(dirname); // Start with directory path
                if (!fullPath.endsWith("/"))       // If no trailing slash
                    fullPath += "/";               // Add slash
                fullPath += name;                  // Append filename

                AddSongToTheList(fullPath.c_str());
                // Increment file counter to track how many MP3 files we've found
                // fileCount++;
            }
        }

        // Close current file handle and get next file from directory
        file.close();
        file = root.openNextFile();
    }

    // Close the root directory when done scanning all files
    root.close();
}

void MyOS::GetFilesToList(String FileExtension, String dirname)
{

    FileList.clear();
    // LastFolderPlaySongInSave = dirname;
    //  saveSettings();
    File root = SD.open(dirname);

    if (!root)
    {
        // Serial.println("Failed to open directory");
        return; // Exit function if directory can't be opened
    }

    if (!root.isDirectory())
    {
        // Serial.println("Not a directory");
        root.close(); // Close the file handle
        return;       // Exit function if it's not a directory
    }

    // Open the first file in the directory
    File file = root.openNextFile();
    int fileCount = 0;

    // Loop through all files in the directory while fileCount is less than MAX_FILES
    while (file && fileCount < 100) // 100 max files
    {
        // Check if current item is a directory
        if (file.isDirectory())
        {
            file.close();               // Close current file handle
            file = root.openNextFile(); // Get next file in directory
            continue;
        }

        else // if normal file
        {
            // Current item is a file (not a directory)
            const char *name = file.name(); // Get the filename

            // Check if file has .mp3 extension
            // if (hasExtension(name, ".mp3")||hasExtension(name, ".m4a")||hasExtension(name, ".wav"))

            if (FilePathHasExtension(name, FileExtension.c_str()))
            {

                // String CutrrentScan = name;
                String fullPath = String(dirname); // Start with directory path
                if (!fullPath.endsWith("/"))       // If no trailing slash
                    fullPath += "/";               // Add slash
                fullPath += name;                  // Append filename

                FileList.push_back(fullPath);
                // Increment file counter to track how many MP3 files we've found
                // fileCount++;
            }
        }

        // Close current file handle and get next file from directory
        file.close();
        file = root.openNextFile();
    }

    // Close the root directory when done scanning all files
    root.close();
}

bool MyOS::FilePathHasExtension(const char *filename, const char *ext)
{
    size_t len = strlen(filename);
    size_t extLen = strlen(ext);
    if (len < extLen)
        return false;
    return strcasecmp(filename + len - extLen, ext) == 0;
}

void MyOS::setBrightness(int brt)
{
    M5Cardputer.Display.setBrightness(brt);
    brightness = brt;
    saveSettings();
}

String MyOS::GetFileText(String path)
{
    String text = "";
    File f = SD.open(path);
    if (!f)
    {
        Serial.println("open failed");
        return "";
    }

    // TextFileText = "";
    while (f.available())
    {
        text += (char)f.read();
    }
    f.close();
    return text;
}

bool MyOS::deleteFromSd(FS fs, String path)
{
    File dir = fs.open(path);

    // normal file delete
    if (!dir.isDirectory())
    {
        dir.close();
        return fs.remove(path);
    }

    dir.rewindDirectory();
    bool success = true;

    File file = dir.openNextFile();
    while (file)
    {
        if (file.isDirectory())
        {

            success &= deleteFromSd(fs, file.path());
        }
        else
        {
            String path2 = file.path();
            file.close();
            success &= fs.remove(path2);
        }
        file = dir.openNextFile();
    }
    file.close();

    dir.close();

    // after all files  deleted delete the folder
    success &= fs.rmdir(path.c_str());

    return success;
}

bool MyOS::saveScreenshot(String fileName)
{
    // Check if the SD card is initialized (optional but recommended)
    if (!SD.begin())
    {
        ShowOnScreenMessege("SD Card not found!");
        return false;
    }

    // Open file for writing. If the file exists, it will be overwritten.
    File file = SD.open(fileName, FILE_WRITE);
    if (!file)
    {
        ShowOnScreenMessege("Failed to open file for writing");
        return false;
    }

    int image_height = M5.Display.height();
    int image_width = M5.Display.width();
    const uint pad = (4 - (3 * image_width) % 4) % 4;
    uint filesize = 54 + (3 * image_width + pad) * image_height;

    unsigned char header[54] = {
        'B', 'M',    // BMP signature
        0, 0, 0, 0,  // image file size
        0, 0, 0, 0,  // reserved
        54, 0, 0, 0, // start of pixel array
        40, 0, 0, 0, // info header size
        0, 0, 0, 0,  // width
        0, 0, 0, 0,  // height
        1, 0,        // planes
        24, 0,       // bits per pixel (RGB888)
        0, 0, 0, 0,  // compression
        0, 0, 0, 0,  // image size
        0, 0, 0, 0,  // horizontal res
        0, 0, 0, 0,  // vertical res
        0, 0, 0, 0,  // colors
        0, 0, 0, 0   // important colors
    };

    // Fill the header with the correct image data
    for (uint i = 0; i < 4; i++)
    {
        header[2 + i] = (char)((filesize >> (8 * i)) & 255);
        header[18 + i] = (char)((image_width >> (8 * i)) & 255);
        header[22 + i] = (char)((image_height >> (8 * i)) & 255);
    }

    // Write the header to the file on the SD card
    file.write(header, 54);

    // Create a buffer for one line to save RAM
    unsigned char line_data[image_width * 3 + pad];

    // Initialize padding to 0
    for (int i = image_width * 3; i < (image_width * 3 + pad); i++)
    {
        line_data[i] = 0;
    }

    // Read the screen from bottom to top (as per BMP format standard)
    for (int y = image_height; y > 0; y--)
    {
        // Read a line from the display in RGB888 format
        M5.Display.readRectRGB(0, y - 1, image_width, 1, line_data);

        // Swap color order from RGB to BGR (required format for BMP)
        for (int x = 0; x < image_width; x++)
        {
            unsigned char r_buff = line_data[x * 3];
            line_data[x * 3] = line_data[x * 3 + 2]; // Blue
            line_data[x * 3 + 2] = r_buff;           // Red
        }

        // Write the line data to the file
        file.write(line_data, (image_width * 3) + pad);
    }

    file.close();
    return true;
}
String MyOS::createFile(fs::FS &fs, const String &folderPath, const String &baseName)
{

    {
        int counter = 1;
        String path = folderPath + "/" + baseName;

        // search free name
        while (fs.exists(path))
        {

            int dot = baseName.lastIndexOf('.');
            String name = (dot >= 0) ? baseName.substring(0, dot) : baseName;
            String ext = (dot >= 0) ? baseName.substring(dot) : "";

            path = folderPath + "/" + name + String(counter) + ext;
            counter++;
        }

        File f = fs.open(path, FILE_WRITE);
        if (f)
        {
            f.close();
            return path;
        }

        return ""; // create filed
    }
}

// inplement the main picture logo
