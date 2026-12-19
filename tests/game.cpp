#include "world.h"
#include <QGuiApplication>
using namespace de;
int main(int argc, char** argv) {
    QGuiApplication app(argc, argv);
    try {
        QTemporaryDir dir;
        require(dir.isValid(), "temporary project");
        auto p = Project::create(dir.path(), "Sunfall Relay", {1280, 720}, argv[1]);
        if (QString(argv[2]) == "lua") {
            for (auto& e : p.scene.entities)
                if (!e.flow.isEmpty()) {
                    e.lua = e.flow == "motion" ? "moveLua" : "pickupLua";
                    e.flow.clear();
                }
            p.saveScene();
        }
        auto before = read(p.path("Scenes/Main.dotScene"));
        World w(Project::open(p.file), false);
        auto& e = w.project.scene.entities[0];
        for (int i = 0; i < 60; ++i)
            w.step({});
        require(w.actors[0].state.grounded && e.y > 286 && e.y < 291 && !w.contacts.isEmpty(),
                "gravity and ground contact");
        auto y = e.y;
        for (int i = 0; i < 22; ++i)
            w.step({"RIGHT"});
        require(e.x > 120 && w.score == 1 && w.actors[6].state.dead && !w.particles.isEmpty(),
                "movement, sensor, score and burst");
        w.step({"SPACE"});
        for (int i = 0; i < 25; ++i)
            w.step({});
        require(e.y < y - 65, "jump");
        for (int i = 0; i < 50; ++i)
            w.step({});
        require(w.score == 1 && w.actors[0].state.grounded, "landing without double pickup");
        Images images;
        QImage image(640, 360, QImage::Format_ARGB32);
        QPainter draw(&image);
        require(paint(draw, w.project, images, &w) >= 10, "scene draw");
        auto scored = image.copy(0, 0, 115, 40);
        w.score = 0;
        paint(draw, w.project, images, &w);
        draw.end();
        require(image.copy(0, 0, 115, 40) != scored, "HUD must reflect score");
        require(before == read(p.path("Scenes/Main.dotScene")), "Play wrote scene");
        auto bad = Graph::load(document(p.asset("motion")));
        bad.nodes[1].a = 5;
        bool rejected = false;
        try {
            bad.validate();
        } catch (...) {
            rejected = true;
        }
        require(rejected, "Bool connected to Number");
        write(p.asset("moveLua"),
              "function OnUpdate(self,dt) local m=Vector2.zero();if Input.is_pressed('RIGHT') then m.x=1 "
              "end; self.transform.position=self.transform.position+m*200*dt; Flow.set('speed',200) end");
        p.scene.entities[0].lua = "moveLua";
        p.scene.entities[0].flow.clear();
        World move(p, false);
        move.step({"RIGHT"});
        require(qAbs(move.project.scene.entities[0].x - 62 - 200. / 60) < .01 &&
                    move.actors[0].state.vars["speed"] == 200,
                "Lua Vector2 and Flow");
        write(p.asset("moveLua"), "function OnUpdate() while true do end end");
        try {
            World badScript(p, false);
            badScript.step({});
            return 2;
        } catch (std::exception& ex) {
            require(QString(ex.what()).contains("Instruction limit"), ex.what());
        }
    } catch (std::exception& ex) {
        qCritical() << ex.what();
        return 1;
    }
}
