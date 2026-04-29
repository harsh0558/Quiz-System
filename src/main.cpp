#include <iostream>
#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "core/QuestionBank.h"
#include "core/Scoreboard.h"
#include "core/SubmissionQueue.h"
#include "threads/StudentThread.h"
#include "threads/AdminThread.h"
#include "core/Analytics.h"
#include "gui/AppConfig.h"
#include "gui/DashboardWindow.h"
#include "gui/GuiState.h"
#include <thread>
#include <chrono>
#include <vector>
#include <mutex>

using namespace std;

mutex coutMutex;

static void glfw_error_callback(int error, const char* description) {
    lock_guard<mutex> lock(coutMutex);
    cerr << "GLFW Error " << error << ": " << description << endl;
}

int main(int, char**) {
    glfwSetErrorCallback(glfw_error_callback);
    if (!glfwInit())
        return 1;

    const char* glsl_version = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "Multi-threaded Online Quiz System", nullptr, nullptr);
    if (window == nullptr) {
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    AppConfig config;
    bool startQuiz = false;
    DashboardWindow dashboard;

    while (!glfwWindowShouldClose(window) && !startQuiz) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        dashboard.renderConfigScreen(config, startQuiz);

        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    if (startQuiz) {
        GuiState guiState;
        guiState.simulationRunning = true;
        for (int i = 1; i <= config.numStudents; ++i) {
            StudentStatus ss;
            ss.id = i;
            ss.timeRemaining = config.timerSeconds;
            ss.maxTime = config.timerSeconds;
            guiState.students.push_back(ss);
        }

        Scoreboard scoreboard;
        Analytics analytics(scoreboard);
        SubmissionQueue subQueue(config.maxConcurrent);

        thread simThread([&]() {
            QuestionBank qb;
            if (qb.loadFromCSV(config.csvPath)) {
                lock_guard<mutex> lock(coutMutex);
                cout << "Successfully loaded " << qb.getSize() << " questions from CSV." << endl;
            } else {
                lock_guard<mutex> lock(coutMutex);
                cerr << "Failed to load questions from CSV." << endl;
            }

            if (guiState.globalCancel) return;

            {
                lock_guard<mutex> lock(coutMutex);
                cout << "\n===== ADMIN PHASE =====" << endl;
            }
            vector<thread> adminThreads1;
            for (int i = 1; i <= config.numAdmins; ++i) {
                adminThreads1.emplace_back([i, &qb, &guiState]() {
                    if (guiState.globalCancel) return;
                    AdminThread at(i, qb);
                    at();
                });
            }
            for (auto& t : adminThreads1) { t.join(); }

            if (guiState.globalCancel) return;

            {
                lock_guard<mutex> lock(coutMutex);
                cout << "\n===== QUIZ PHASE =====" << endl;
            }
            analytics.startBackgroundThread();
            vector<thread> studentThreads;
            for (int i = 1; i <= config.numStudents; ++i) {
                studentThreads.emplace_back([i, &qb, &scoreboard, &subQueue, timerSec=config.timerSeconds, &guiState]() {
                    if (guiState.globalCancel) return;
                    StudentThread st(i, qb, scoreboard, subQueue, timerSec, guiState);
                    st();
                });
            }
            for (auto& t : studentThreads) { t.join(); }

            analytics.stop();
            if (guiState.globalCancel) return;

            analytics.compute();
            AnalyticsData finalData = analytics.getData();
            {
                lock_guard<mutex> lock(coutMutex);
                cout << "\n===== FINAL ANALYTICS =====" << endl;
                cout << "Total Students : " << finalData.totalStudents << endl;
                cout << "Mean Score     : " << finalData.mean << endl;
                cout << "Median Score   : " << finalData.median << endl;
                cout << "Highest Score  : " << finalData.highest << endl;
                cout << "Lowest Score   : " << finalData.lowest << endl;
            }

            if (guiState.globalCancel) return;

            {
                lock_guard<mutex> lock(coutMutex);
                cout << "\n===== ADMIN PHASE =====" << endl;
            }
            vector<thread> adminThreads2;
            for (int i = 1; i <= config.numAdmins; ++i) {
                adminThreads2.emplace_back([i, &qb, &guiState]() {
                    if (guiState.globalCancel) return;
                    AdminThread at(i, qb);
                    at();
                });
            }
            for (auto& t : adminThreads2) { t.join(); }

            {
                lock_guard<mutex> lock(guiState.guiMutex);
                guiState.simulationRunning = false;
            }
        });

        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            dashboard.renderDashboard(guiState, scoreboard, analytics);

            ImGui::Render();
            int display_w, display_h;
            glfwGetFramebufferSize(window, &display_w, &display_h);
            glViewport(0, 0, display_w, display_h);
            glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

            glfwSwapBuffers(window);
        }

        guiState.globalCancel = true;
        subQueue.cancel();
        
        simThread.join();
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
