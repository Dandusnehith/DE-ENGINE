#include "../sdk/ScaleVelocity.h"
#include "world.h"
using namespace de;
int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    try {
        QString inventory =
            "# DE Visual Flow — registered nodes\n\n" + QString::number(library().size()) +
            " built-in operations. A and B are data pins. Empty fields indicate no pin.\n\n| Name | "
            "Category | A | B | Output | Parameter |\n|---|---|---|---|---|---|\n";
        for (auto it = library().cbegin(); it != library().cend(); ++it) {
            inventory += QString("| %1 | %2 | %3 | %4 | %5 | %6 |\n")
                             .arg(it.key(), it->group, it->a, it->b, it->output, it->field);
        }
        write(app.applicationDirPath() + "/../Nodes.md", inventory.toUtf8());
        samples::registerMovement();
        QTemporaryDir temp;
        require(temp.isValid(), "temp");
        auto p = Project::create(temp.path(), "Game Data", {640, 360});
        Graph graph;
        for (auto name :
             {"Create", "Add item", "Set quest stage", "Array add", "Dictionary set", "Write global",
              "Apply damage", "Save slot", "Set velocity X", "Scale velocity"}) {
            if (!graph.nodes.isEmpty())
                graph.nodes.last().next = graph.nodes.size();
            Node n;
            n.op = name;
            n.va = 3;
            n.vb = 21;
            n.param = "ore";
            graph.nodes << n;
        }
        graph.nodes.append(Node{"Dictionary get", "ore"});
        graph.nodes[10].va = 3;
        graph.nodes[5].a = 10;
        graph.validate();
        p.assets["graph"] = "VisualScripts/start.dotGraph";
        store(p.asset("graph"), graph.json());
        Entity e;
        e.flow = "graph";
        p.scene.entities << e;
        World first(p, false);
        first.data.directory = temp.path();
        first.step({});
        require(first.data.exists(3), "No save");
        auto& s = first.actors[0].state;
        require(s.vx == 9, "Custom node registration and execution");
        require(s.arrays["ore"] == QList<double>{3} && first.data.values["ore"] == 21, "Collections");
        p.scene.entities[0].flow.clear();
        p.scene.entities[0].lua = "code";
        p.assets["code"] = "Scripts/data.lua";
        write(p.asset("code"), R"(
function OnCreate(self) Game.load(3) end
function OnUpdate(self)
    if Game.health() == 97 then
        self.score = Game.count("ore")+Game.quest("ore")+Game.get("ore")
        Game.add_item("ore", -2)
        Game.damage(-10)
    end
end)");
        World second(p, false);
        second.data.directory = temp.path();
        second.step({});
        second.step({});
        require(second.data.format("{score} {health} {item:ore} {quest:ore} {global:ore}", second.score) ==
                    "27 100 1 3 21",
                "Lua save handoff");
        write(second.data.slot(3), "{\"format\":44}");
        second.data.loadRequest = 3;
        second.step({});
        require(second.score == 27 && second.data.items.value("ore") == 1 && !second.messages.isEmpty(),
                "Damaged slot modified live state");
    } catch (std::exception& ex) {
        fprintf(stderr, "%s\n", ex.what());
        return 1;
    }
}
