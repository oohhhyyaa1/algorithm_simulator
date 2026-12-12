#include "algorithms/sortingalgorithms.h"
#include "engine/playbackcontroller.h"
#include "controllers/structurecontroller.h"
#include "controllers/graphcontroller.h"
#include "controllers/settingscontroller.h"
#include "ui/theme.h"

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <sstream>
#include <thread>
#include <atomic>
#include <cctype>
#include <cmath>
#include <algorithm>
#include <chrono>

using namespace ftxui;

static bool parseInteger(const std::string &text, int &value)
{
    try {
        size_t first = 0;
        while (first < text.size() && std::isspace(static_cast<unsigned char>(text[first]))) ++first;
        size_t last = text.size();
        while (last > first && std::isspace(static_cast<unsigned char>(text[last - 1]))) --last;
        if (first == last) return false;
        const std::string trimmed = text.substr(first, last - first);
        size_t parsed = 0;
        const int result = std::stoi(trimmed, &parsed);
        if (parsed != trimmed.size()) return false;
        value = result;
        return true;
    } catch (...) {
        return false;
    }
}

// Custom sleek button style with crystal clear high-contrast text
ButtonOption StyledButton(bool primary = false) {
    ButtonOption opt = ButtonOption::Simple();
    opt.transform = [primary](const EntryState &state) {
        auto col = primary ? (state.focused ? theme::c_bg_base : theme::c_text_primary)
                           : (state.focused ? theme::c_text_primary : theme::c_text_secondary);
        auto bg = primary ? (state.focused ? theme::c_warning : theme::c_accent_sec)
                          : (state.focused ? theme::c_bg_hover : theme::c_bg_elevated);
        return text(" " + state.label + " ") | color(col) | bgcolor(bg) | (state.focused ? bold : bold);
    };
    return opt;
}

// Menu option for high-contrast crisp menu entries
MenuOption HighContrastMenuOption() {
    MenuOption opt;
    opt.entries_option.transform = [](const EntryState &state) {
        if (state.active) {
            return text(" > " + state.label + " ") | bold | color(theme::c_text_primary) | bgcolor(theme::c_bg_hover);
        } else if (state.focused) {
            return text("   " + state.label + " ") | bold | color(theme::c_warning) | bgcolor(theme::c_bg_elevated);
        } else {
            return text("   " + state.label + " ") | color(theme::c_text_secondary);
        }
    };
    return opt;
}

int main() {
    auto screen = ScreenInteractive::Fullscreen();

    int currentTab = 0;

    // Controllers
    PlaybackController sortPlayback;
    PlaybackController searchPlayback;
    searchPlayback.selectAlgorithm("Linear Search");
    searchPlayback.setSearchTarget(6);

    StructureController structureCtrl;
    GraphController graphCtrl;
    SettingsController settings;

    // Comparison controllers
    PlaybackController compA, compB;
    compA.selectAlgorithm("Bubble Sort");
    compB.selectAlgorithm("Quick Sort");

    // Sorting state
    std::string sortInputText = "8, 3, 6, 1, 9, 4, 2";
    std::string sortError = "";
    int sortAlgoSelected = 0;
    bool sortShowConfig = false;
    bool sortShowDetails = false;

    // Searching state
    std::string searchInputText = "1, 2, 4, 6, 8, 9, 13";
    std::string searchTargetText = "6";
    std::string searchError = "";
    int searchAlgoSelected = 0;
    bool searchShowConfig = false;
    bool searchShowDetails = false;
    searchPlayback.sortInput(searchInputText);

    // Structure state
    int structKindSelected = 0;
    std::string structValueText = "5";
    std::string structPosText = "0";
    std::string structInputError;
    int bstTraverseSelected = 0;

    // Graph state
    int graphAlgoSelected = 0;
    std::string graphStartText = "0";
    std::string graphDestinationText = "6";
    std::string graphEdgeFrom = "0";
    std::string graphEdgeTo = "1";
    std::string graphEdgeWeight = "3";
    std::string graphStatusMsg = "";
    bool graphShowConfig = false;
    bool graphShowDetails = false;

    // Comparison state
    int compAlgoASelected = 0;
    int compAlgoBSelected = 4;
    std::string compInputText = "8, 3, 6, 1, 9, 4, 2";
    std::string compError = "";

    // -------------------------------------------------------------
    // Unified Header & Footer
    // -------------------------------------------------------------
    auto renderHeader = [&](const std::string &sectionTitle, const std::string &extraInfo, bool showBack = true) -> Element {
        Elements leftGroup;
        leftGroup.push_back(text(" ALGORYTHM CLI ") | bold | color(theme::c_bg_base) | bgcolor(theme::c_accent));
        leftGroup.push_back(text("  "));
        leftGroup.push_back(text(sectionTitle) | bold | color(theme::c_text_primary));
        if (!extraInfo.empty()) {
            leftGroup.push_back(text(" ╱ ") | color(theme::c_text_muted));
            leftGroup.push_back(text(extraInfo) | color(theme::c_accent));
        }

        Elements rightGroup;
        if (showBack && currentTab != 0) {
        rightGroup.push_back(text("[Esc] Menu  ") | color(theme::c_text_muted));
        }

        return hbox({
            hbox(std::move(leftGroup)),
            filler(),
            hbox(std::move(rightGroup)),
        }) | bgcolor(theme::c_bg_secondary) | ftxui::size(HEIGHT, EQUAL, 1);
    };

    auto renderFooter = [&](const std::string &shortcuts) -> Element {
        return hbox({
            text(" ") | bgcolor(theme::c_bg_secondary),
            text(shortcuts) | color(theme::c_text_secondary),
            filler(),
            text("Algorythm TUI  ") | color(theme::c_text_muted),
        }) | bgcolor(theme::c_bg_secondary) | ftxui::size(HEIGHT, EQUAL, 1);
    };

    // -------------------------------------------------------------
    // Modern Visualization: Vertical proportional bar chart
    // -------------------------------------------------------------
    auto renderSortingVisual = [](const std::vector<int> &values, int activeA, int activeB, bool complete, const std::string &op) -> Element {
        if (values.empty()) return text("No values to display") | center | color(theme::c_text_muted);

        int maxVal = 1;
        for (int v : values) if (std::abs(v) > maxVal) maxVal = std::abs(v);

        // Maximum bar height in terminal rows: 12
        const int maxBarRows = 12;
        Elements columns;

        for (size_t i = 0; i < values.size(); ++i) {
            int val = values[i];
            bool isA = (static_cast<int>(i) == activeA);
            bool isB = (static_cast<int>(i) == activeB);
            bool isActive = isA || isB;
            bool isSwapping = isActive && (op.find("swap") != std::string::npos || op.find("Swap") != std::string::npos);

            auto barColor = complete ? theme::c_success
                         : isSwapping ? theme::c_swap
                         : isActive ? theme::c_warning
                         : theme::c_accent;

            int barHeight = std::max(1, (std::abs(val) * maxBarRows) / std::max(1, maxVal));

            // Fill space above bar to align to bottom
            Elements barRows;
            for (int r = 0; r < maxBarRows - barHeight; ++r) {
                barRows.push_back(text("     "));
            }
            // Bar segments
            for (int r = 0; r < barHeight; ++r) {
                barRows.push_back(text(" ███ ") | color(barColor));
            }

            auto col = vbox({
                text(std::to_string(val)) | bold | (isActive ? color(barColor) : color(theme::c_text_primary)) | center,
                separatorEmpty(),
                vbox(std::move(barRows)),
                separatorEmpty(),
                text(std::to_string(i)) | color(isActive ? barColor : theme::c_text_muted) | center,
            }) | center;

            columns.push_back(col);
            columns.push_back(text(" "));
        }

        return hbox(std::move(columns)) | center;
    };

    // -------------------------------------------------------------
    // 1. MAIN MENU SCREEN
    // -------------------------------------------------------------
    int menuSelected = 0;
    std::vector<std::string> menuEntries = {
        "1  Sorting       Bubble · Selection · Insertion · Merge · Quick",
        "2  Searching    Linear · Binary",
        "3  Structures   Linked list · Stack · Queue · BST",
        "4  Graphs       BFS · DFS · Dijkstra",
        "5  Compare      Run two sorting algorithms side by side",
        "6  Settings     Playback speed · Accessibility",
        "7  Exit"
    };

    auto openSelectedStudio = [&] {
        if (menuSelected == 0) currentTab = 1;
        else if (menuSelected == 1) currentTab = 2;
        else if (menuSelected == 2) currentTab = 3;
        else if (menuSelected == 3) currentTab = 4;
        else if (menuSelected == 4) currentTab = 5;
        else if (menuSelected == 5) currentTab = 6;
        else if (menuSelected == 6) screen.ExitLoopClosure()();
    };

    MenuOption mainMenuOption = HighContrastMenuOption();
    mainMenuOption.on_enter = openSelectedStudio;
    int lastMenuClickX = -1;
    int lastMenuClickY = -1;
    auto lastMenuClickTime = std::chrono::steady_clock::time_point{};
    auto mainMenu = CatchEvent(
        Menu(&menuEntries, &menuSelected, mainMenuOption),
        [&](Event event) {
            if (!event.is_mouse() || event.mouse().button != Mouse::Left ||
                event.mouse().motion != Mouse::Released) {
                return false;
            }

            const auto now = std::chrono::steady_clock::now();
            const bool doubleClick = event.mouse().x == lastMenuClickX &&
                event.mouse().y == lastMenuClickY &&
                now - lastMenuClickTime < std::chrono::milliseconds(500);
            lastMenuClickX = event.mouse().x;
            lastMenuClickY = event.mouse().y;
            lastMenuClickTime = now;
            if (doubleClick) {
                openSelectedStudio();
                return true;
            }
            return false;
        });

    auto btnOpenMenu = Button("Open Selected Studio", openSelectedStudio, StyledButton(true));

    auto mainContainer = Container::Vertical({
        mainMenu,
        btnOpenMenu,
    });

    auto mainRenderer = Renderer(mainContainer, [&]() -> Element {
        return vbox({
            renderHeader("Main Menu", "Select a workspace", false),
            separator() | color(theme::c_border),
            text("Choose a workspace") | bold | color(theme::c_accent),
            text("Use ↑/↓ and Enter, or press a number.") | color(theme::c_text_muted),
            separatorEmpty(),
            mainMenu->Render(),
            separatorEmpty(),
            [&]() -> Element {
                if (settings.recentActivities().empty()) return text("No recent sessions") | color(theme::c_text_muted);
                const auto &act = settings.recentActivities().front();
                return hbox({
                    text("Last session: ") | color(theme::c_text_muted),
                    text(act.section + " / " + act.algorithm) | color(theme::c_text_primary),
                });
            }(),
            filler(),
            renderFooter("↑/↓ Navigate  Enter Open  1–6 Jump  7/Q Quit"),
        }) | theme::bg_base;
    });

    // -------------------------------------------------------------
    // 2. REDESIGNED SORTING STUDIO (No sidebar, top contextual bar)
    // -------------------------------------------------------------
    std::vector<std::string> sortAlgoNames = SortingAlgorithms::names();
    auto sortAlgoRadio = Radiobox(&sortAlgoNames, &sortAlgoSelected);
    auto sortInputComp = Input(&sortInputText, "e.g. 8, 3, 6, 1, 9, 4, 2");

    auto btnSortApply = Button("Load Input", [&] {
        sortPlayback.selectAlgorithm(sortAlgoNames[sortAlgoSelected]);
        if (sortPlayback.sortInput(sortInputText, &sortError)) {
            sortError = "";
            settings.recordRecentActivity({"Sorting", sortAlgoNames[sortAlgoSelected], sortInputText});
        }
    }, StyledButton());

    auto btnSortRandom = Button("Randomize", [&] {
        std::vector<int> vals(7);
        for (int &v : vals) v = (rand() % 40) + 1;
        std::ostringstream ss;
        for (size_t i = 0; i < vals.size(); ++i) {
            if (i > 0) ss << ", ";
            ss << vals[i];
        }
        sortInputText = ss.str();
        sortPlayback.selectAlgorithm(sortAlgoNames[sortAlgoSelected]);
        sortPlayback.sortInput(sortInputText, &sortError);
    }, StyledButton());

    auto btnSortConfigToggle = Button("Config", [&] { sortShowConfig = !sortShowConfig; }, StyledButton());
    auto btnSortRestart = Button("Restart", [&] { sortPlayback.restart(); }, StyledButton());
    auto btnSortPrev = Button("Previous", [&] { sortPlayback.previous(); }, StyledButton());
    auto btnSortPlayPause = Button("Play/Pause", [&] { sortPlayback.playPause(); }, StyledButton(true));
    auto btnSortNext = Button("Next", [&] { sortPlayback.next(); }, StyledButton());
    auto btnSortDetailsToggle = Button("Details", [&] { sortShowDetails = !sortShowDetails; }, StyledButton());
    auto btnSortBack = Button("Menu", [&] { currentTab = 0; }, StyledButton());

    auto sortPlaybackBar = Container::Horizontal({
        btnSortRestart,
        btnSortPrev,
        btnSortPlayPause,
        btnSortNext,
        btnSortConfigToggle,
        btnSortDetailsToggle,
        btnSortBack,
    });

    auto sortConfigBar = Container::Horizontal({
        sortInputComp,
        btnSortApply,
        btnSortRandom,
    });

    auto sortOptionsContainer = Container::Vertical({
        sortAlgoRadio,
        sortConfigBar,
    });
    auto sortContainer = Container::Vertical({
        Maybe(sortOptionsContainer, [&] { return sortShowConfig; }),
        sortPlaybackBar,
    });

    auto sortRenderer = Renderer(sortContainer, [&]() -> Element {
        if (sortPlayback.algorithm() != sortAlgoNames[sortAlgoSelected]) {
            sortPlayback.selectAlgorithm(sortAlgoNames[sortAlgoSelected]);
            settings.recordRecentActivity({"Sorting", sortAlgoNames[sortAlgoSelected], sortInputText});
        }

        int curStep = sortPlayback.stepIndex() + 1;
        int totalSteps = std::max(1, sortPlayback.stepCount());
        float progress = static_cast<float>(curStep) / static_cast<float>(totalSteps);

        // Top Toolbar
        Element configPanel = text("");
        if (sortShowConfig) {
            configPanel = vbox({
                hbox({
                    text("Algorithm: ") | bold | color(theme::c_accent),
                    sortAlgoRadio->Render(),
                }),
                separatorEmpty(),
                hbox({
                    text("Array: ") | bold | color(theme::c_accent),
                    sortInputComp->Render() | bgcolor(theme::c_bg_elevated) | ftxui::size(WIDTH, EQUAL, 28),
                    text(" "),
                    btnSortApply->Render(),
                    text(" "),
                    btnSortRandom->Render(),
                }),
                (!sortError.empty() ? (text(sortError) | color(theme::c_swap)) : text("")),
            }) | theme::card;
        }

        // Details Panel (Drawer)
        Element detailsPanel = text("");
        if (sortShowDetails) {
            Elements varItems;
            for (const auto &pair : sortPlayback.variables()) {
                varItems.push_back(hbox({
                    text(pair.first + ": ") | bold | color(theme::c_text_muted),
                    text(pair.second + "   ") | color(theme::c_text_primary),
                }));
            }
            detailsPanel = vbox({
                hbox({
                    vbox({
                        text("Live Variables") | bold | color(theme::c_accent),
                        separator() | color(theme::c_border),
                        hbox(std::move(varItems)),
                    }) | xflex,
                    vbox({
                        text("Reasoning / Invariant") | bold | color(theme::c_accent),
                        separator() | color(theme::c_border),
                        paragraph(sortPlayback.why()) | color(theme::c_text_secondary),
                    }) | xflex,
                }),
            }) | theme::card;
        }

        return vbox({
            renderHeader("Sorting Algorithms", sortPlayback.algorithm()),
            
            // Sub-bar: Algorithm selection pill & Status
            hbox({
                text(" Algorithm: ") | color(theme::c_text_muted),
                text(" " + sortPlayback.algorithm() + " ") | bold | color(theme::c_accent) | bgcolor(theme::c_bg_elevated),
                text("  Step: ") | color(theme::c_text_muted),
                text(std::to_string(curStep) + " / " + std::to_string(totalSteps)) | bold | color(theme::c_text_primary),
                filler(),
                text("Comp: ") | color(theme::c_text_muted), text(std::to_string(sortPlayback.comparisons()) + "  ") | bold | color(theme::c_text_primary),
                text("Swaps: ") | color(theme::c_text_muted), text(std::to_string(sortPlayback.swaps()) + "  ") | bold | color(theme::c_text_primary),
                text("Writes: ") | color(theme::c_text_muted), text(std::to_string(sortPlayback.writes()) + " ") | bold | color(theme::c_text_primary),
            }) | bgcolor(theme::c_bg_secondary),

            configPanel,

            // Operation & Narration Callout
            hbox({
                text("  ") | bgcolor(sortPlayback.complete() ? theme::c_success : theme::c_warning),
                vbox({
                    text(" " + sortPlayback.operation()) | bold | (sortPlayback.complete() ? color(theme::c_success) : color(theme::c_warning)),
                    text(" " + sortPlayback.narration()) | color(theme::c_text_secondary),
                }),
                filler(),
            }) | bgcolor(theme::c_bg_secondary),

            // Main Visualization Centerpiece
            vbox({
                filler(),
                renderSortingVisual(sortPlayback.values(), sortPlayback.activeA(), sortPlayback.activeB(), sortPlayback.complete(), sortPlayback.operation()),
                filler(),
            }) | xflex | yflex,

            // Details Drawer
            detailsPanel,

            // Clean, Slim Progress Indicator
            gauge(progress) | color(theme::c_accent),

            // Playback Controls Bar
            hbox({
                filler(),
                sortPlaybackBar->Render(),
                filler(),
            }) | bgcolor(theme::c_bg_secondary),

            renderFooter("Space: Play/Pause  |  Left/Right: Step  |  R: Restart  |  Tab: Focus  |  Esc: Menu"),
        }) | theme::bg_base;
    });

    // -------------------------------------------------------------
    // 3. SEARCHING STUDIO (Linear & Binary Search)
    // -------------------------------------------------------------
    std::vector<std::string> searchAlgoNames = {"Linear Search", "Binary Search"};
    auto searchAlgoRadio = Radiobox(&searchAlgoNames, &searchAlgoSelected);
    auto searchInputComp = Input(&searchInputText, "Array values");
    auto searchTargetComp = Input(&searchTargetText, "Target");

    auto btnSearchApply = Button("Load & Search", [&] {
        int target = 0;
        if (!parseInteger(searchTargetText, target)) {
            searchError = "Target must be a whole number.";
            return;
        }

        PlaybackController updatedPlayback = searchPlayback;
        updatedPlayback.selectAlgorithm(searchAlgoNames[searchAlgoSelected]);
        updatedPlayback.setSearchTarget(target);
        if (!updatedPlayback.sortInput(searchInputText, &searchError)) return;

        searchPlayback = std::move(updatedPlayback);
        searchError.clear();
        settings.recordRecentActivity({"Searching", searchAlgoNames[searchAlgoSelected], searchInputText, target, true});
    }, StyledButton());

    auto btnSearchConfigToggle = Button("Config", [&] { searchShowConfig = !searchShowConfig; }, StyledButton());
    auto btnSearchRestart = Button("Restart", [&] { searchPlayback.restart(); }, StyledButton());
    auto btnSearchPrev = Button("Previous", [&] { searchPlayback.previous(); }, StyledButton());
    auto btnSearchPlayPause = Button("Play/Pause", [&] { searchPlayback.playPause(); }, StyledButton(true));
    auto btnSearchNext = Button("Next", [&] { searchPlayback.next(); }, StyledButton());
    auto btnSearchDetailsToggle = Button("Details", [&] { searchShowDetails = !searchShowDetails; }, StyledButton());
    auto btnSearchBack = Button("Menu", [&] { currentTab = 0; }, StyledButton());

    auto searchPlaybackBar = Container::Horizontal({
        btnSearchRestart,
        btnSearchPrev,
        btnSearchPlayPause,
        btnSearchNext,
        btnSearchConfigToggle,
        btnSearchDetailsToggle,
        btnSearchBack,
    });

    auto searchConfigBar = Container::Horizontal({
        searchInputComp,
        searchTargetComp,
        btnSearchApply,
    });

    auto searchOptionsContainer = Container::Vertical({
        searchAlgoRadio,
        searchConfigBar,
    });
    auto searchContainer = Container::Vertical({
        Maybe(searchOptionsContainer, [&] { return searchShowConfig; }),
        searchPlaybackBar,
    });

    auto searchRenderer = Renderer(searchContainer, [&]() -> Element {
        int curStep = searchPlayback.stepIndex() + 1;
        int totalSteps = std::max(1, searchPlayback.stepCount());
        float progress = static_cast<float>(curStep) / static_cast<float>(totalSteps);

        Element configPanel = text("");
        if (searchShowConfig) {
            configPanel = vbox({
                hbox({
                    text("Algorithm: ") | bold | color(theme::c_accent),
                    searchAlgoRadio->Render(),
                }),
                separatorEmpty(),
                hbox({
                    text("Array: ") | bold | color(theme::c_accent),
                    searchInputComp->Render() | bgcolor(theme::c_bg_elevated) | ftxui::size(WIDTH, EQUAL, 24),
                    text(" Target: ") | bold | color(theme::c_accent),
                    searchTargetComp->Render() | bgcolor(theme::c_bg_elevated) | ftxui::size(WIDTH, EQUAL, 8),
                    text(" "),
                    btnSearchApply->Render(),
                }),
                (!searchError.empty() ? (text(searchError) | color(theme::c_swap)) : text("")),
            }) | theme::card;
        }

        Element detailsPanel = text("");
        if (searchShowDetails) {
            detailsPanel = vbox({
                text("Invariant / Algorithm Principle:") | bold | color(theme::c_accent),
                paragraph(searchPlayback.why()) | color(theme::c_text_secondary),
            }) | theme::card;
        }

        return vbox({
            renderHeader("Searching Algorithms", searchPlayback.algorithm()),
            
            hbox({
                text(" Mode: ") | color(theme::c_text_muted),
                text(" " + searchPlayback.algorithm() + " ") | bold | color(theme::c_accent) | bgcolor(theme::c_bg_elevated),
                text("  Target: ") | color(theme::c_text_muted),
                text(std::to_string(searchPlayback.searchTarget())) | bold | color(theme::c_warning),
                text("  Step: ") | color(theme::c_text_muted),
                text(std::to_string(curStep) + " / " + std::to_string(totalSteps)) | bold | color(theme::c_text_primary),
                filler(),
                text("Comparisons: ") | color(theme::c_text_muted),
                text(std::to_string(searchPlayback.comparisons()) + " ") | bold | color(theme::c_text_primary),
            }) | bgcolor(theme::c_bg_secondary),

            configPanel,

            hbox({
                text("  ") | bgcolor(searchPlayback.complete() ? (searchPlayback.operation() == "Target found" ? theme::c_success : theme::c_swap) : theme::c_warning),
                vbox({
                    text(" " + searchPlayback.operation()) | bold | (searchPlayback.complete() ? (searchPlayback.operation() == "Target found" ? color(theme::c_success) : color(theme::c_swap)) : color(theme::c_warning)),
                    text(" " + searchPlayback.narration()) | color(theme::c_text_secondary),
                }),
                filler(),
            }) | bgcolor(theme::c_bg_secondary),

            vbox({
                filler(),
                renderSortingVisual(searchPlayback.values(), searchPlayback.activeA(), searchPlayback.activeB(), searchPlayback.complete(), searchPlayback.operation()),
                filler(),
            }) | xflex | yflex,

            detailsPanel,
            gauge(progress) | color(theme::c_accent),

            hbox({
                filler(),
                searchPlaybackBar->Render(),
                filler(),
            }) | bgcolor(theme::c_bg_secondary),

            renderFooter("Space: Play/Pause  |  Left/Right: Step  |  R: Restart  |  Esc: Menu"),
        }) | theme::bg_base;
    });

    // -------------------------------------------------------------
    // 4. DATA STRUCTURES STUDIO (Singly Linked List, Stack, Queue, BST)
    // -------------------------------------------------------------
    std::vector<std::string> structKinds = {"Linked List", "Stack", "Queue", "Binary Search Tree"};
    auto structKindRadio = Radiobox(&structKinds, &structKindSelected);

    auto structValueInput = Input(&structValueText, "Val");
    auto structPosInput = Input(&structPosText, "Pos");

    auto btnStructInsert = Button("+ Insert / Push", [&] {
        int v = 0, p = 0;
        if (!parseInteger(structValueText, v)) {
            structInputError = "Value must be a whole number.";
            return;
        }
        if (structureCtrl.kind() == "Linked List" && !parseInteger(structPosText, p)) {
            structInputError = "List position must be a whole number.";
            return;
        }
        structureCtrl.insert(v, p);
        structInputError.clear();
    }, StyledButton(true));

    auto btnStructRemove = Button("- Delete / Pop", [&] {
        int p = 0;
        if ((structureCtrl.kind() == "Linked List" || structureCtrl.kind() == "Binary Search Tree") &&
            !parseInteger(structPosText, p)) {
            structInputError = "Position or tree value must be a whole number.";
            return;
        }
        structureCtrl.remove(p);
        structInputError.clear();
    }, StyledButton());

    auto btnStructSearch = Button("Search", [&] {
        int v = 0;
        if (!parseInteger(structValueText, v)) {
            structInputError = "Value must be a whole number.";
            return;
        }
        structureCtrl.search(v);
        structInputError.clear();
    }, StyledButton());

    auto btnStructReset = Button("Reset", [&] { structureCtrl.reset(); structInputError.clear(); }, StyledButton());

    std::vector<std::string> bstTraverseOrders = {"Inorder", "Preorder", "Postorder", "Level-order"};
    auto bstTraverseRadio = Radiobox(&bstTraverseOrders, &bstTraverseSelected);

    auto btnBstTraverse = Button("Traverse", [&] { structureCtrl.traverse(bstTraverseOrders[bstTraverseSelected]); }, StyledButton());
    auto btnBstPrev = Button("Previous", [&] { structureCtrl.previousTraversalStep(); }, StyledButton());
    auto btnBstNext = Button("Next", [&] { structureCtrl.nextTraversalStep(); }, StyledButton());
    auto btnBstRestart = Button("Restart", [&] { structureCtrl.restartTraversal(); }, StyledButton());
    auto btnStructBack = Button("Menu", [&] { currentTab = 0; }, StyledButton());

    auto structActionRow = Container::Horizontal({
        structValueInput,
        structPosInput,
        btnStructInsert,
        btnStructRemove,
        btnStructSearch,
        btnStructReset,
        btnStructBack,
    });

    auto bstActionRow = Container::Horizontal({
        bstTraverseRadio,
        btnBstTraverse,
        btnBstPrev,
        btnBstNext,
        btnBstRestart,
    });

    auto structContainer = Container::Vertical({
        structKindRadio,
        structActionRow,
        bstActionRow,
    });

    auto renderDataStructure = [&](const StructureController &ctrl) -> Element {
        std::string k = ctrl.kind();
        auto vals = ctrl.values();

        if (k == "Linked List") {
            if (vals.empty()) return text("Empty Singly Linked List") | center | color(theme::c_text_muted);
            Elements chain;
            chain.push_back(text(" HEAD ") | bold | color(theme::c_bg_base) | bgcolor(theme::c_accent));
            chain.push_back(text(" ─> ") | color(theme::c_text_muted));
            for (size_t i = 0; i < vals.size(); ++i) {
                chain.push_back(
                    hbox({
                        text(" " + std::to_string(vals[i]) + " ") | bold | color(theme::c_text_primary),
                        text("[" + std::to_string(i) + "]") | color(theme::c_text_muted),
                    }) | bgcolor(theme::c_bg_elevated)
                );
                chain.push_back(text(" ─> ") | color(theme::c_text_muted));
            }
            chain.push_back(text(" nullptr ") | bold | color(theme::c_swap) | bgcolor(theme::c_bg_elevated));
            return hbox(std::move(chain)) | center;
        } else if (k == "Stack") {
            if (vals.empty()) return text("Empty Stack") | center | color(theme::c_text_muted);
            Elements items;
            items.push_back(text("── TOP ──") | bold | color(theme::c_warning) | center);
            for (size_t i = 0; i < vals.size(); ++i) {
                items.push_back(
                    hbox({
                        filler(),
                        text(std::to_string(vals[i])) | bold | color(i == 0 ? theme::c_warning : theme::c_text_primary),
                        filler(),
                    }) | bgcolor(i == 0 ? theme::c_bg_hover : theme::c_bg_elevated) | ftxui::size(WIDTH, EQUAL, 20)
                );
                items.push_back(separatorEmpty());
            }
            items.push_back(text("── BASE ──") | color(theme::c_text_muted) | center);
            return vbox(std::move(items)) | center;
        } else if (k == "Queue") {
            if (vals.empty()) return text("Empty Queue") | center | color(theme::c_text_muted);
            Elements items;
            items.push_back(text(" FRONT ") | bold | color(theme::c_warning) | bgcolor(theme::c_bg_elevated));
            items.push_back(text(" <- ") | color(theme::c_text_muted));
            for (size_t i = 0; i < vals.size(); ++i) {
                items.push_back(
                    text(" " + std::to_string(vals[i]) + " ") | bold | color(theme::c_text_primary) | bgcolor(theme::c_bg_elevated)
                );
                if (i + 1 < vals.size()) items.push_back(text(" <- ") | color(theme::c_text_muted));
            }
            items.push_back(text(" <- ") | color(theme::c_text_muted));
            items.push_back(text(" REAR ") | bold | color(theme::c_accent) | bgcolor(theme::c_bg_elevated));
            return hbox(std::move(items)) | center;
        } else {
            // Binary Search Tree
            auto tnodes = ctrl.treeNodes();
            if (tnodes.empty()) return text("Empty Binary Search Tree") | center | color(theme::c_text_muted);
            std::vector<std::vector<TreeVisualNode>> levels(4);
            for (const auto &n : tnodes) {
                if (n.depth >= 0 && n.depth < 4) levels[n.depth].push_back(n);
            }
            Elements levelRows;
            int travVal = ctrl.traversalValue();
            for (int d = 0; d < 4; ++d) {
                if (levels[d].empty()) continue;
                Elements rowNodes;
                for (const auto &n : levels[d]) {
                    bool isCur = (n.value == travVal);
                    rowNodes.push_back(
                        text(" " + std::to_string(n.value) + " ") | bold
                            | color(isCur ? theme::c_warning : theme::c_text_primary)
                            | bgcolor(isCur ? theme::c_bg_hover : theme::c_bg_elevated)
                    );
                    rowNodes.push_back(text("   "));
                }
                levelRows.push_back(hbox(std::move(rowNodes)) | center);
                levelRows.push_back(separatorEmpty());
            }
            return vbox(std::move(levelRows)) | center;
        }
    };

    auto structRenderer = Renderer(structContainer, [&]() -> Element {
        if (structureCtrl.kind() != structKinds[structKindSelected]) {
            structureCtrl.setKind(structKinds[structKindSelected]);
            structInputError.clear();
        }

        return vbox({
            renderHeader("Data Structures Studio", structureCtrl.kind()),

            // Compact horizontal Kind selector
            hbox({
                text(" Structure: ") | color(theme::c_text_muted),
                structKindRadio->Render(),
            }) | bgcolor(theme::c_bg_secondary),

            // Contextual Controls Toolbar
            hbox({
                text(" Value: ") | color(theme::c_text_muted),
                structValueInput->Render() | bgcolor(theme::c_bg_elevated) | ftxui::size(WIDTH, EQUAL, 8),
                (structureCtrl.kind() == "Linked List" ?
                    hbox({ text(" Pos: ") | color(theme::c_text_muted), structPosInput->Render() | bgcolor(theme::c_bg_elevated) | ftxui::size(WIDTH, EQUAL, 6) }) :
                    text("")),
                text(" "),
                btnStructInsert->Render(),
                text(" "),
                btnStructRemove->Render(),
                text(" "),
                btnStructSearch->Render(),
                text(" "),
                btnStructReset->Render(),
                filler(),
                btnStructBack->Render(),
            }) | bgcolor(theme::c_bg_secondary),

            (structureCtrl.kind() == "Binary Search Tree" ?
                hbox({
                    text(" Traversal: ") | color(theme::c_text_muted),
                    bstTraverseRadio->Render(),
                    text(" "),
                    btnBstTraverse->Render(),
                    text(" "),
                    btnBstPrev->Render(),
                    text(" "),
                    btnBstNext->Render(),
                    text(" "),
                    btnBstRestart->Render(),
                }) | bgcolor(theme::c_bg_secondary) :
                text("")),

            // Status message callout
            hbox({
                text("  ") | bgcolor(theme::c_accent),
                text(" " + (structInputError.empty() ? structureCtrl.status() : structInputError)) | color(theme::c_text_primary),
                filler(),
            }) | bgcolor(theme::c_bg_secondary),

            // Visualization canvas
            vbox({
                filler(),
                renderDataStructure(structureCtrl),
                filler(),
            }) | xflex | yflex,

            renderFooter("Tab Navigate  Enter Select  Esc Menu"),
        }) | theme::bg_base;
    });

    // -------------------------------------------------------------
    // 5. GRAPH ALGORITHMS STUDIO
    // -------------------------------------------------------------
    std::vector<std::string> graphAlgoNames = {"Breadth-First Search", "Depth-First Search", "Dijkstra's Shortest Path"};
    auto graphAlgoRadio = Radiobox(&graphAlgoNames, &graphAlgoSelected);

    auto graphStartComp = Input(&graphStartText, "Start node");
    auto graphDestinationComp = Input(&graphDestinationText, "Destination");
    auto graphEdgeFromComp = Input(&graphEdgeFrom, "From");
    auto graphEdgeToComp = Input(&graphEdgeTo, "To");
    auto graphEdgeWeightComp = Input(&graphEdgeWeight, "Weight");

    auto btnGraphRun = Button("Run from node", [&] {
        int start = 0;
        if (!parseInteger(graphStartText, start) || start < 0 || start >= graphCtrl.nodeCount()) {
            graphStatusMsg = "Start node must be between 0 and " + std::to_string(graphCtrl.nodeCount() - 1) + ".";
            return;
        }
        graphCtrl.setAlgorithm(graphAlgoNames[graphAlgoSelected]);
        graphCtrl.run(start);
        graphStartText = std::to_string(start);
        graphStatusMsg = graphCtrl.lastError();
    }, StyledButton());

    auto btnGraphAddEdge = Button("+ Edge", [&] {
        int u = 0, v = 0, w = 1;
        if (!parseInteger(graphEdgeFrom, u) || !parseInteger(graphEdgeTo, v) || !parseInteger(graphEdgeWeight, w)) {
            graphStatusMsg = "Enter whole numbers for both endpoints and the weight.";
            return;
        }
        if (graphCtrl.addEdge(u, v, w, &graphStatusMsg)) graphStatusMsg.clear();
    }, StyledButton());

    auto btnGraphRemoveEdge = Button("- Edge", [&] {
        int u = 0, v = 0;
        if (!parseInteger(graphEdgeFrom, u) || !parseInteger(graphEdgeTo, v)) {
            graphStatusMsg = "Enter whole numbers for both edge endpoints.";
            return;
        }
        if (graphCtrl.removeEdge(u, v, &graphStatusMsg)) graphStatusMsg.clear();
    }, StyledButton());

    auto btnGraphAddNode = Button("+ Node", [&] {
        if (graphCtrl.addNode(&graphStatusMsg)) graphStatusMsg.clear();
    }, StyledButton());
    auto btnGraphRemoveNode = Button("- Node", [&] {
        if (graphCtrl.removeNode(graphCtrl.nodeCount() - 1, &graphStatusMsg)) {
            graphStartText = std::to_string(graphCtrl.startNode());
            int destination = 0;
            if (!parseInteger(graphDestinationText, destination)) destination = graphCtrl.nodeCount() - 1;
            graphDestinationText = std::to_string(std::max(0, std::min(destination, graphCtrl.nodeCount() - 1)));
            graphStatusMsg.clear();
        }
    }, StyledButton());

    auto btnGraphConfigToggle = Button("Editor", [&] { graphShowConfig = !graphShowConfig; }, StyledButton());
    auto btnGraphRestart = Button("Restart", [&] { graphCtrl.restart(); }, StyledButton());
    auto btnGraphPrev = Button("Previous", [&] { graphCtrl.previous(); }, StyledButton());
    auto btnGraphPlayPause = Button("Play/Pause", [&] { graphCtrl.playPause(); }, StyledButton(true));
    auto btnGraphNext = Button("Next", [&] { graphCtrl.next(); }, StyledButton());
    auto btnGraphDetailsToggle = Button("Details", [&] { graphShowDetails = !graphShowDetails; }, StyledButton());
    auto btnGraphBack = Button("Menu", [&] { currentTab = 0; }, StyledButton());

    auto graphPlaybackBar = Container::Horizontal({
        btnGraphRestart,
        btnGraphPrev,
        btnGraphPlayPause,
        btnGraphNext,
        btnGraphConfigToggle,
        btnGraphDetailsToggle,
        btnGraphBack,
    });

    auto graphConfigBar = Container::Vertical({
        Container::Horizontal({graphStartComp, btnGraphRun, graphDestinationComp, btnGraphAddNode, btnGraphRemoveNode}),
        Container::Horizontal({graphEdgeFromComp, graphEdgeToComp, graphEdgeWeightComp, btnGraphAddEdge, btnGraphRemoveEdge}),
    });

    auto graphOptionsContainer = Container::Vertical({
        graphAlgoRadio,
        graphConfigBar,
    });
    auto graphContainer = Container::Vertical({
        Maybe(graphOptionsContainer, [&] { return graphShowConfig; }),
        graphPlaybackBar,
    });

    auto renderGraphVisual = [&](const GraphController &ctrl) -> Element {
        int n = ctrl.nodeCount();
        const auto &cur = ctrl.current();
        const auto &edges = ctrl.edgeList();

        Elements nodeRows;
        Elements nodeRow;
        for (int i = 0; i < n; ++i) {
            bool isActive = (i == cur.active);
            bool isDiscovered = (std::find(cur.discovered.begin(), cur.discovered.end(), i) != cur.discovered.end());
            bool isVisited = (std::find(cur.visited.begin(), cur.visited.end(), i) != cur.visited.end());

            std::string label = "Node " + std::to_string(i);
            if (ctrl.algorithm() == "Dijkstra's Shortest Path") {
                auto dists = ctrl.distances();
                if (i < static_cast<int>(dists.size())) {
                    label += " (d=" + dists[i] + ")";
                }
            }

            auto col = isActive ? theme::c_warning
                     : isVisited ? theme::c_success
                     : isDiscovered ? theme::c_accent
                     : theme::c_text_muted;

            auto bg = isActive ? theme::c_bg_hover : theme::c_bg_elevated;

            nodeRow.push_back(
                text(" " + label + " ") | bold | color(col) | bgcolor(bg)
            );
            if ((i + 1) % 4 == 0 || i + 1 == n) {
                nodeRows.push_back(hbox(std::move(nodeRow)) | center);
                nodeRow.clear();
            } else {
                nodeRow.push_back(text("  "));
            }
        }

        Elements edgeRows;
        Elements edgeRow;
        int edgeIndex = 0;
        for (const auto &e : edges) {
            bool isEdgeActive = (cur.active == e.from && cur.edgeTo == e.to) || (cur.active == e.to && cur.edgeTo == e.from);
            edgeRow.push_back(
                text(" " + std::to_string(e.from) + " ─(" + std::to_string(e.weight) + ")─ " + std::to_string(e.to) + " ")
                    | (isEdgeActive ? (bold | color(theme::c_warning) | bgcolor(theme::c_bg_hover)) : color(theme::c_text_secondary))
            );
            ++edgeIndex;
            if (edgeIndex % 4 == 0 || edgeIndex == static_cast<int>(edges.size())) {
                edgeRows.push_back(hbox(std::move(edgeRow)) | center);
                edgeRow.clear();
            } else {
                edgeRow.push_back(text("   "));
            }
        }
        if (edgeRows.empty()) edgeRows.push_back(text("No edges in this graph") | color(theme::c_text_muted) | center);

        return vbox({
            text("Nodes State") | bold | color(theme::c_accent) | center,
            separatorEmpty(),
            vbox(std::move(nodeRows)) | center,
            separatorEmpty(),
            text("Weighted Undirected Edges") | bold | color(theme::c_accent) | center,
            separatorEmpty(),
            vbox(std::move(edgeRows)) | center,
        }) | center;
    };

    auto graphRenderer = Renderer(graphContainer, [&]() -> Element {
        if (graphCtrl.algorithm() != graphAlgoNames[graphAlgoSelected]) {
            graphCtrl.setAlgorithm(graphAlgoNames[graphAlgoSelected]);
        }

        int curStep = graphCtrl.stepIndex() + 1;
        int totalSteps = std::max(1, graphCtrl.stepCount());
        float progress = static_cast<float>(curStep) / static_cast<float>(totalSteps);

        Element configPanel = text("");
        if (graphShowConfig) {
            configPanel = vbox({
                hbox({
                    text("Algorithm: ") | bold | color(theme::c_accent),
                    graphAlgoRadio->Render(),
                }),
                separatorEmpty(),
                hbox({
                    text("Start: ") | color(theme::c_text_muted),
                    graphStartComp->Render() | bgcolor(theme::c_bg_elevated) | ftxui::size(WIDTH, EQUAL, 8),
                    text(" "),
                    btnGraphRun->Render(),
                    text(" Destination: ") | color(theme::c_text_muted),
                    graphDestinationComp->Render() | bgcolor(theme::c_bg_elevated) | ftxui::size(WIDTH, EQUAL, 8),
                    text("  Nodes: ") | color(theme::c_text_muted),
                    btnGraphAddNode->Render(),
                    text(" "),
                    btnGraphRemoveNode->Render(),
                }),
                hbox({
                    text("Edge (U, V, W): ") | color(theme::c_text_muted),
                    graphEdgeFromComp->Render() | bgcolor(theme::c_bg_elevated) | ftxui::size(WIDTH, EQUAL, 5),
                    text(" "),
                    graphEdgeToComp->Render() | bgcolor(theme::c_bg_elevated) | ftxui::size(WIDTH, EQUAL, 5),
                    text(" "),
                    graphEdgeWeightComp->Render() | bgcolor(theme::c_bg_elevated) | ftxui::size(WIDTH, EQUAL, 5),
                    text(" "),
                    btnGraphAddEdge->Render(),
                    text(" "),
                    btnGraphRemoveEdge->Render(),
                }),
                (!graphStatusMsg.empty() ? (text(graphStatusMsg) | color(theme::c_warning)) : text("")),
            }) | theme::card;
        }

        Element detailsPanel = text("");
        if (graphShowDetails) {
            Elements detailItems;
            detailItems.push_back(hbox({ text("Examined Edges: ") | color(theme::c_text_muted), text(std::to_string(graphCtrl.edgesExamined())) | bold | color(theme::c_text_primary) }));
            if (graphCtrl.algorithm() == "Dijkstra's Shortest Path") {
                detailItems.push_back(hbox({ text("Shortest path to destination (" + graphDestinationText + "): ") | color(theme::c_text_muted), [&]{
                    int destination = -1;
                    if (!parseInteger(graphDestinationText, destination)) return text("Enter a valid node number") | color(theme::c_warning);
                    if (destination < 0 || destination >= graphCtrl.nodeCount()) return text("Destination is outside the graph") | color(theme::c_warning);
                    auto path = graphCtrl.shortestPathTo(destination);
                    std::ostringstream ss;
                    for (size_t i = 0; i < path.size(); ++i) {
                        if (i > 0) ss << " → ";
                        ss << path[i];
                    }
                    return text(ss.str().empty() ? "None" : ss.str()) | bold | color(theme::c_success);
                }() }));
            }
            detailsPanel = vbox({
                text("Step Details") | bold | color(theme::c_accent),
                vbox(std::move(detailItems)),
            }) | theme::card;
        }

        return vbox({
            renderHeader("Graph Algorithms", graphCtrl.algorithm()),

            hbox({
                text(" Algorithm: ") | color(theme::c_text_muted),
                text(" " + graphCtrl.algorithm() + " ") | bold | color(theme::c_accent) | bgcolor(theme::c_bg_elevated),
                text("  Nodes: ") | color(theme::c_text_muted),
                text(std::to_string(graphCtrl.nodeCount()) + "  ") | bold | color(theme::c_text_primary),
                text("Step: ") | color(theme::c_text_muted),
                text(std::to_string(curStep) + " / " + std::to_string(totalSteps)) | bold | color(theme::c_text_primary),
                filler(),
            }) | bgcolor(theme::c_bg_secondary),

            configPanel,

            hbox({
                text("  ") | bgcolor(theme::c_accent),
                text(" " + graphCtrl.narration()) | color(theme::c_text_primary),
                filler(),
            }) | bgcolor(theme::c_bg_secondary),

            vbox({
                filler(),
                renderGraphVisual(graphCtrl),
                filler(),
            }) | xflex | yflex,

            detailsPanel,
            gauge(progress) | color(theme::c_accent),

            hbox({
                filler(),
                graphPlaybackBar->Render(),
                filler(),
            }) | bgcolor(theme::c_bg_secondary),

            renderFooter("Space: Play/Pause  |  Left/Right: Step  |  R: Restart  |  Esc: Menu"),
        }) | theme::bg_base;
    });

    // -------------------------------------------------------------
    // 6. ALGORITHM COMPARISON STUDIO (Dual Real-Time Benchmark)
    // -------------------------------------------------------------
    auto compAlgoARadio = Radiobox(&sortAlgoNames, &compAlgoASelected);
    auto compAlgoBRadio = Radiobox(&sortAlgoNames, &compAlgoBSelected);
    auto compInputComp = Input(&compInputText, "Shared array input");

    auto btnCompApply = Button("Load Shared Input", [&] {
        compA.selectAlgorithm(sortAlgoNames[compAlgoASelected]);
        compB.selectAlgorithm(sortAlgoNames[compAlgoBSelected]);
        if (compA.sortInput(compInputText, &compError) && compB.sortInput(compInputText, &compError)) {
            compError = "";
        }
    }, StyledButton());

    auto btnCompRunBoth = Button("Run Both", [&] { compA.startPlayback(); compB.startPlayback(); }, StyledButton(true));
    auto btnCompPauseBoth = Button("Pause", [&] { compA.pausePlayback(); compB.pausePlayback(); }, StyledButton());
    auto btnCompRestartBoth = Button("Restart", [&] { compA.restart(); compB.restart(); }, StyledButton());
    auto btnCompBack = Button("Menu", [&] { currentTab = 0; }, StyledButton());

    auto compControls = Container::Horizontal({
        btnCompRunBoth,
        btnCompPauseBoth,
        btnCompRestartBoth,
        btnCompBack,
    });

    auto compContainer = Container::Vertical({
        compAlgoARadio,
        compAlgoBRadio,
        compInputComp,
        btnCompApply,
        compControls,
    });

    auto compRenderer = Renderer(compContainer, [&]() -> Element {
        if (compA.algorithm() != sortAlgoNames[compAlgoASelected]) compA.selectAlgorithm(sortAlgoNames[compAlgoASelected]);
        if (compB.algorithm() != sortAlgoNames[compAlgoBSelected]) compB.selectAlgorithm(sortAlgoNames[compAlgoBSelected]);

        return vbox({
            renderHeader("Algorithm Comparison", compA.algorithm() + " vs " + compB.algorithm()),

            hbox({
                text(" Input: ") | color(theme::c_text_muted),
                compInputComp->Render() | bgcolor(theme::c_bg_elevated) | ftxui::size(WIDTH, EQUAL, 28),
                text(" "),
                btnCompApply->Render(),
                text("   Algo A: ") | color(theme::c_text_muted),
                compAlgoARadio->Render(),
                text("   Algo B: ") | color(theme::c_text_muted),
                compAlgoBRadio->Render(),
            }) | bgcolor(theme::c_bg_secondary),

            // Side-by-side Dual Visualization
            hbox({
                // Column A
                vbox({
                    text(compA.algorithm()) | bold | color(theme::c_accent) | center,
                    separator() | color(theme::c_border),
                    hbox({
                        text("Comp: ") | color(theme::c_text_muted), text(std::to_string(compA.comparisons()) + "  ") | bold | color(theme::c_text_primary),
                        text("Swaps: ") | color(theme::c_text_muted), text(std::to_string(compA.swaps()) + "  ") | bold | color(theme::c_text_primary),
                        text("Writes: ") | color(theme::c_text_muted), text(std::to_string(compA.writes())) | bold | color(theme::c_text_primary),
                    }) | center,
                    separatorEmpty(),
                    vbox({
                        filler(),
                        renderSortingVisual(compA.values(), compA.activeA(), compA.activeB(), compA.complete(), compA.operation()),
                        filler(),
                    }) | yflex,
                }) | theme::card | xflex,

                // Column B
                vbox({
                    text(compB.algorithm()) | bold | color(theme::c_accent) | center,
                    separator() | color(theme::c_border),
                    hbox({
                        text("Comp: ") | color(theme::c_text_muted), text(std::to_string(compB.comparisons()) + "  ") | bold | color(theme::c_text_primary),
                        text("Swaps: ") | color(theme::c_text_muted), text(std::to_string(compB.swaps()) + "  ") | bold | color(theme::c_text_primary),
                        text("Writes: ") | color(theme::c_text_muted), text(std::to_string(compB.writes())) | bold | color(theme::c_text_primary),
                    }) | center,
                    separatorEmpty(),
                    vbox({
                        filler(),
                        renderSortingVisual(compB.values(), compB.activeA(), compB.activeB(), compB.complete(), compB.operation()),
                        filler(),
                    }) | yflex,
                }) | theme::card | xflex,
            }) | yflex,

            hbox({
                filler(),
                compControls->Render(),
                filler(),
            }) | bgcolor(theme::c_bg_secondary),

            renderFooter("Run Both to compare operations side-by-side  |  Esc: Menu"),
        }) | theme::bg_base;
    });

    // -------------------------------------------------------------
    // 7. SETTINGS & PREFERENCES STUDIO
    // -------------------------------------------------------------
    bool reducedMotionVal = settings.reducedMotion();
    auto checkReducedMotion = Checkbox("Enable Reduced Motion", &reducedMotionVal);

    auto btnSpeedSlow = Button("0.5x Slow", [&] {
        settings.setPlaybackSpeed(0.5);
        sortPlayback.setSpeed(0.5);
        searchPlayback.setSpeed(0.5);
        graphCtrl.setSpeed(0.5);
    }, StyledButton());

    auto btnSpeedNormal = Button("1.0x Normal", [&] {
        settings.setPlaybackSpeed(1.0);
        sortPlayback.setSpeed(1.0);
        searchPlayback.setSpeed(1.0);
        graphCtrl.setSpeed(1.0);
    }, StyledButton());

    auto btnSpeedFast = Button("2.0x Fast", [&] {
        settings.setPlaybackSpeed(2.0);
        sortPlayback.setSpeed(2.0);
        searchPlayback.setSpeed(2.0);
        graphCtrl.setSpeed(2.0);
    }, StyledButton());

    auto btnResetAll = Button("Reset Preferences & Activity", [&] {
        settings.resetPreferences();
        reducedMotionVal = false;
        sortPlayback.setSpeed(1.0);
        searchPlayback.setSpeed(1.0);
        graphCtrl.setSpeed(1.0);
    }, StyledButton());

    auto btnSettingsBack = Button("⮌ Return to Menu", [&] { currentTab = 0; }, StyledButton(true));

    auto settingsContainer = Container::Vertical({
        checkReducedMotion,
        btnSpeedSlow,
        btnSpeedNormal,
        btnSpeedFast,
        btnResetAll,
        btnSettingsBack,
    });

    auto settingsRenderer = Renderer(settingsContainer, [&]() -> Element {
        settings.setReducedMotion(reducedMotionVal);

        return vbox({
            renderHeader("Settings & Preferences", "Visual and Execution Tuning"),
            filler(),
            hbox({
                filler(),
                vbox({
                    text("Playback Tuning") | bold | color(theme::c_accent),
                    separator() | color(theme::c_border),
                    checkReducedMotion->Render(),
                    separatorEmpty(),
                    text("Speed: " + std::to_string(settings.playbackSpeed()).substr(0, 3) + "x") | color(theme::c_text_secondary),
                    hbox({ btnSpeedSlow->Render(), text(" "), btnSpeedNormal->Render(), text(" "), btnSpeedFast->Render() }),
                    separatorEmpty(),
                    text("History & Storage") | bold | color(theme::c_accent),
                    separator() | color(theme::c_border),
                    btnResetAll->Render(),
                    separatorEmpty(),
                    btnSettingsBack->Render(),
                }) | theme::card | ftxui::size(WIDTH, EQUAL, 54),
                filler(),
            }),
            filler(),
            renderFooter("Esc: Return to Menu"),
        }) | theme::bg_base;
    });

    // -------------------------------------------------------------
    // Top-Level Tab Switcher & Event Loop
    // -------------------------------------------------------------
    Components tabs = {
        mainRenderer,
        sortRenderer,
        searchRenderer,
        structRenderer,
        graphRenderer,
        compRenderer,
        settingsRenderer,
    };
    auto mainTab = Container::Tab(tabs, &currentTab);

    auto rootComponent = CatchEvent(mainTab, [&](Event event) {
        if (event == Event::Custom) {
            if (currentTab == 1) sortPlayback.update(std::chrono::milliseconds(50));
            else if (currentTab == 2) searchPlayback.update(std::chrono::milliseconds(50));
            else if (currentTab == 3) structureCtrl.update(std::chrono::milliseconds(50));
            else if (currentTab == 4) graphCtrl.update(std::chrono::milliseconds(50));
            else if (currentTab == 5) {
                compA.update(std::chrono::milliseconds(50));
                compB.update(std::chrono::milliseconds(50));
            }
            return true;
        }
        if (event == Event::Escape) {
            if (currentTab != 0) {
                currentTab = 0;
                return true;
            }
        }
        if (event == Event::Character('q') || event == Event::Character('Q')) {
            if (currentTab == 0) {
                screen.ExitLoopClosure()();
                return true;
            }
        }
        if (currentTab == 0 && event.is_character()) {
            const std::string key = event.character();
            if (key == "7") {
                screen.ExitLoopClosure()();
                return true;
            }
            if (key.size() == 1 && key[0] >= '1' && key[0] <= '6') {
                menuSelected = key[0] - '1';
                openSelectedStudio();
                return true;
            }
        }
        if (currentTab == 1) {
            if (event == Event::Character(' ')) { sortPlayback.playPause(); return true; }
            if (event == Event::ArrowLeft) { sortPlayback.previous(); return true; }
            if (event == Event::ArrowRight) { sortPlayback.next(); return true; }
            if (event == Event::Character('r') || event == Event::Character('R')) { sortPlayback.restart(); return true; }
        } else if (currentTab == 2) {
            if (event == Event::Character(' ')) { searchPlayback.playPause(); return true; }
            if (event == Event::ArrowLeft) { searchPlayback.previous(); return true; }
            if (event == Event::ArrowRight) { searchPlayback.next(); return true; }
            if (event == Event::Character('r') || event == Event::Character('R')) { searchPlayback.restart(); return true; }
        } else if (currentTab == 4) {
            if (event == Event::Character(' ')) { graphCtrl.playPause(); return true; }
            if (event == Event::ArrowLeft) { graphCtrl.previous(); return true; }
            if (event == Event::ArrowRight) { graphCtrl.next(); return true; }
            if (event == Event::Character('r') || event == Event::Character('R')) { graphCtrl.restart(); return true; }
        }
        return false;
    });

    std::atomic<bool> running{true};
    std::thread timerThread([&] {
        while (running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            if (running) screen.PostEvent(Event::Custom);
        }
    });

    screen.Loop(rootComponent);

    running = false;
    if (timerThread.joinable()) timerThread.join();

    return 0;
}
