#pragma once
#include "AppConfig.h"
#include "gui/GuiState.h"
#include "core/Scoreboard.h"
#include "core/Analytics.h"

using namespace std;

class DashboardWindow {
public:
    DashboardWindow();
    ~DashboardWindow();

    void renderConfigScreen(AppConfig& config, bool& startQuiz);
    void renderDashboard(GuiState& state, Scoreboard& scoreboard, Analytics& analytics);
};
