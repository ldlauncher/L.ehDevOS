#pragma once

#include "GlobalParentClass.h"
#include "MyOS.h"

class MainMenuV2 : public GlobalParentClass
{
public:
    explicit MainMenuV2(MyOS *os) : GlobalParentClass(os) {}

    void Begin() override;
    void Loop() override;
    void Draw() override;

private:
    void rebuildList();
    void setTab(int next);
    void launchSelected();
    String entryName(int id) const;
    void drawDetails(M5Canvas &canvas) const;

    // Non-negative entries are app IDs. Negative entries refer to pinned files.
    std::vector<int> entries;
    String query;
    String wallpaperPath;
    int tab = 0;
    int selected = 0;
    bool searching = false;
    bool details = false;
};
