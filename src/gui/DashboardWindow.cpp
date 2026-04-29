#include "DashboardWindow.h"
#include "imgui.h"
#include <string>
#include <algorithm>

using namespace std;

DashboardWindow::DashboardWindow() {}
DashboardWindow::~DashboardWindow() {}

void DashboardWindow::renderConfigScreen(AppConfig& config, bool& startQuiz) {
    ImGui::SetNextWindowPos(ImVec2(1280 * 0.5f, 720 * 0.5f), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
    ImGui::Begin("Startup Configuration", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize);
    
    float windowWidth = ImGui::GetWindowSize().x;
    const char* title = "Multi-threaded Online Quiz System";
    float titleWidth = ImGui::CalcTextSize(title).x;
    ImGui::SetCursorPosX((windowWidth - titleWidth) * 0.5f);
    ImGui::Text("%s", title);

    const char* subtitle = "Configure your simulation below";
    float subtitleWidth = ImGui::CalcTextSize(subtitle).x;
    ImGui::SetCursorPosX((windowWidth - subtitleWidth) * 0.5f);
    ImGui::Text("%s", subtitle);

    ImGui::Separator();

    ImGui::SliderInt("Number of Students", &config.numStudents, 1, 10);
    ImGui::SliderInt("Number of Admins", &config.numAdmins, 1, 5);
    ImGui::SliderInt("Quiz Timer (seconds)", &config.timerSeconds, 5, 120);
    ImGui::SliderInt("Max Concurrent Submissions (Semaphore Limit)", &config.maxConcurrent, 1, 5);
    ImGui::InputText("CSV Path", config.csvPath, sizeof(config.csvPath));

    ImGui::Separator();

    const char* btnText = "Launch Quiz";
    float btnWidth = 120.0f;
    ImGui::SetCursorPosX((windowWidth - btnWidth) * 0.5f);
    if (ImGui::Button(btnText, ImVec2(btnWidth, 40.0f))) {
        startQuiz = true;
    }

    ImGui::End();
}

void DashboardWindow::renderDashboard(GuiState& state, Scoreboard& scoreboard, Analytics& analytics) {
    ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(1260, 700), ImGuiCond_FirstUseEver);
    ImGui::Begin("Live Dashboard", nullptr, ImGuiWindowFlags_NoCollapse);

    int finishedCount = 0;
    int totalStudents = 0;

    {
        lock_guard<mutex> lock(state.guiMutex);
        
        ImGui::Text("Simulation Status: %s", state.simulationRunning ? "[RUNNING]" : "[COMPLETE]");
        for (const auto& s : state.students) { if (s.isFinished || s.timedOut) finishedCount++; }
        totalStudents = static_cast<int>(state.students.size());
        ImGui::Text("Finished: %d / %d", finishedCount, totalStudents);
        ImGui::Separator();
        
        float panelHeight = ImGui::GetContentRegionAvail().y * 0.65f;
        
        ImGui::BeginChild("StudentsPanel", ImVec2(ImGui::GetContentRegionAvail().x * 0.6f, panelHeight), true);
        ImGui::Text("Student Quiz Panels");
        ImGui::Separator();
        for (const auto& s : state.students) {
            ImGui::PushID(s.id);
            ImGui::Text("Student ID: %d", s.id);
            
            if (!s.timedOut && !s.isFinished) {
                string qtext = s.currentQuestion;
                if (!qtext.empty()) {
                    if (qtext.length() > 50) qtext = qtext.substr(0, 47) + "...";
                    ImGui::Text("Current Question: %s", qtext.c_str());
                }
            }
            
            if (s.timedOut) {
                ImGui::TextColored(ImVec4(1,0,0,1), "[EXPIRED] Time Expired");
            } else if (s.isFinished) {
                ImGui::TextColored(ImVec4(0,1,0,1), "[DONE] Submitted");
            } else if (s.isWaiting) {
                ImGui::TextColored(ImVec4(1,1,0,1), "[WAITING] Submission slot...");
            } else {
                float progress = s.maxTime > 0 ? (float)s.timeRemaining / s.maxTime : 0.0f;
                if (progress < 0) progress = 0;
                char buf[32];
                snprintf(buf, sizeof(buf), "%ds remaining", s.timeRemaining);
                ImGui::ProgressBar(progress, ImVec2(-1.0f, 0.0f), buf);
            }
            ImGui::Text("Current Score: %d", s.currentScore);
            
            ImGui::Separator();
            ImGui::PopID();
        }
        ImGui::EndChild();
    }
    
    ImGui::SameLine();
    
    float panelHeight = ImGui::GetContentRegionAvail().y * 0.65f;
    ImGui::BeginChild("LeaderboardPanel", ImVec2(0, panelHeight), true);
    ImGui::Text("Live Leaderboard");
    ImGui::Separator();
    
    auto scores = scoreboard.getAllScores();
    vector<pair<int, int>> sortedScores(scores.begin(), scores.end());
    sort(sortedScores.begin(), sortedScores.end(), [](auto& a, auto& b) { return a.second > b.second; });
    
    if (ImGui::BeginTable("Leaderboard", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Rank");
        ImGui::TableSetupColumn("Student ID");
        ImGui::TableSetupColumn("Score");
        ImGui::TableHeadersRow();
        
        int rank = 1;
        for (const auto& p : sortedScores) {
            ImGui::TableNextRow();
            if (rank == 1) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.84f, 0.0f, 1.0f));
            }
            
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%d", rank);
            ImGui::TableSetColumnIndex(1);
            ImGui::Text("%d", p.first);
            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%d", p.second);
            
            if (rank == 1) {
                ImGui::PopStyleColor();
            }
            rank++;
        }
        ImGui::EndTable();
    }
    
    ImGui::EndChild();

    ImGui::BeginChild("AnalyticsPanel", ImVec2(0, 0), true);
    ImGui::Text("Analytics Dashboard");
    ImGui::Separator();
    
    AnalyticsData data = analytics.getData();
    
    ImGui::Text("Total Students Finished: %d / %d", finishedCount, totalStudents);
    ImGui::Text("Mean Score:    %.2f", data.mean);
    ImGui::Text("Median Score:  %.2f", data.median);
    ImGui::Text("Highest Score: %d", data.highest);
    ImGui::Text("Lowest Score:  %d", data.lowest);
    
    ImGui::Spacing();
    
    float avgProgress = data.mean / 5.0f;
    if (avgProgress < 0.0f) avgProgress = 0.0f;
    if (avgProgress > 1.0f) avgProgress = 1.0f;
    ImGui::ProgressBar(avgProgress, ImVec2(-1.0f, 0.0f), "Average Performance");
    
    ImGui::EndChild();

    ImGui::End();
}
