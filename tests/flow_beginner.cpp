#include "flowview.h"
#include "flowhelp.h"
#include <QtTest>
using namespace studio;
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    try {
        Entity entity;
        State state;
        Gameplay gameplay;
        QSet<QString> held{"RIGHT"}, pressed;
        double score = 0;
        QStringList log;
        Frame frame{entity, state, held, pressed, score, "Player", log, gameplay};
        QList<int> trace;
        bool breakpoint = false;
        auto move = flowRecipe(0);
        move.run("Update", frame, trace, breakpoint);
        require(state.vx == 170, "Movement recipe right");
        held = {"LEFT"};
        move.run("Update", frame, trace, breakpoint);
        require(state.vx == -170, "Movement recipe left");
        held.clear();
        move.run("Update", frame, trace, breakpoint);
        require(state.vx == 0, "Movement stops without keys");
        auto jump = flowRecipe(1);
        pressed = {"SPACE"};
        state.grounded = true;
        jump.run("Update", frame, trace, breakpoint);
        require(state.vy == -365, "Jump when grounded");
        state.grounded = false;
        state.vy = 0;
        jump.run("Update", frame, trace, breakpoint);
        require(state.vy == 0, "No midair jump");
        auto collect = flowRecipe(2);
        collect.run("TriggerEnter", frame, trace, breakpoint);
        require(score == 1 && state.dead, "Collectible awards points and removes self");
        state.dead = false;
        frame.other = "Enemy";
        collect.run("TriggerEnter", frame, trace, breakpoint);
        require(score == 1 && !state.dead, "Collectible ignores non-player tags");
        FlowView view(move);
        int modifications = 0;
        view.modified = [&] { ++modifications; };
        view.resize(900, 600);
        view.show();
        bool recipeDialog = false;
        QTimer::singleShot(0, &view, [&] {
            auto dialog = view.findChild<QDialog*>("FlowRecipes");
            if (!dialog) return;
            auto choice = dialog->findChild<QComboBox*>("FlowRecipeChoice");
            recipeDialog = choice && choice->count() == 3;
            if (choice) choice->setCurrentIndex(2);
            dialog->accept();
        });
        view.recipes();
        require(recipeDialog && view.graph.nodes.first().op == "TriggerEnter", "Recipe dialog installs graph");
        view.history(false);
        require(view.graph.json() == move.json(), "Recipe undo preserves previous graph");
        bool searchPassed = false;
        QTimer::singleShot(0, &view, [&] {
            auto dialog = view.findChild<QDialog*>("FlowNodeBrowser");
            if (!dialog) return;
            auto query = dialog->findChild<QLineEdit*>("FlowNodeSearch");
            auto list = dialog->findChild<QListWidget*>("FlowNodeResults");
            if (query && list) {
                query->setText("horizontal speed");
                searchPassed = list->currentItem() && list->currentItem()->data(Qt::UserRole) == "Set velocity X";
                query->setText("unfindable-node-xyz");
                searchPassed = searchPassed && !list->currentItem();
            }
            dialog->reject();
        });
        view.add();
        require(searchPassed, "Purpose search and empty state");
        require(modifications == 2, "Cancel does not edit graph");
        return 0;
    } catch (const std::exception& e) {
        fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}