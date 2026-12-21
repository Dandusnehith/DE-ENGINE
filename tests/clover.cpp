#include "world.h"
#include <QGuiApplication>
#include <QTemporaryDir>
using namespace de;

namespace {
void copyTemplateTree(const QString& source, const QString& destination) {
    require(QDir().mkpath(destination), "Create temporary project directory");
    for (const auto& entry : QDir(source).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot |
                                                      QDir::Hidden | QDir::System)) {
        require(!entry.isSymLink(), "Unexpected template symlink: " + entry.filePath());
        const auto target = QDir(destination).filePath(entry.fileName());
        if (entry.isDir())
            copyTemplateTree(entry.filePath(), target);
        else
            require(QFile::copy(entry.filePath(), target), "Copy template file: " + entry.filePath());
    }
}

struct Garden {
    World world;
    int director = -1;

    explicit Garden(Project project, const QString& saves) : world(std::move(project), false) {
        world.data.directory = saves;
        for (int i = 0; i < world.project.scene.entities.size(); ++i)
            if (world.project.scene.entities[i].uid == "game") {
                require(director == -1, "Duplicate game director");
                director = i;
            }
        require(director >= 0, "Missing game director uid game");
        const auto& entity = world.project.scene.entities[director];
        require(!entity.lua.isEmpty() &&
                    world.project.asset(entity.lua) == world.project.path("Scripts/Game.lua"),
                "Director must run Scripts/Game.lua");
    }
    double value(const QString& name) const {
        const auto& vars = world.actors[director].state.vars;
        require(vars.contains(name), "Missing Flow variable: " + name);
        return vars.value(name);
    }
    void expect(const QString& name, double expected, const QString& context) const {
        const auto actual = value(name);
        require(actual == expected, context + ": " + name + " expected " + QString::number(expected) +
                                        ", got " + QString::number(actual));
    }
    void step(const QSet<QString>& keys = {}) {
        world.step(keys);
        require(world.messages.isEmpty(), world.messages.join("; "));
        for (const auto& name : {"stage", "tick", "selected", "harvested", "delivered"})
            value(name);
        require(value("selected") >= 1 && value("selected") <= 7, "Selection range");
        require(value("harvested") >= 0 && value("harvested") <= 6, "Harvest range");
        require(value("delivered") == 0 || value("delivered") == 1, "Delivery range");
        for (int i = 1; i <= 6; ++i) {
            const auto state = value("bed" + QString::number(i));
            require(state >= 0 && state <= 4 && state == int(state), "Bed state range");
            const auto growth = value("growth" + QString::number(i));
            require(growth >= 0 && growth == int(growth), "Growth must be nonnegative ticks");
        }
    }
    void idle(int frames) {
        for (int i = 0; i < frames; ++i)
            step();
    }
    // Release first, so assertions observe the exact key-down frame.
    void tap(const QString& key) {
        step();
        step({key});
    }
    void select(int target) {
        for (int attempts = 0; value("selected") != target && attempts < 7; ++attempts)
            tap(value("selected") < target ? "RIGHT" : "LEFT");
        expect("selected", target, "Navigate to bed/cottage");
    }
    QMap<QString, double> snapshot() const {
        QMap<QString, double> result;
        for (const auto& name : {"tick", "selected", "harvested", "delivered"})
            result[name] = value(name);
        for (int i = 1; i <= 6; ++i)
            for (const auto& prefix : {"bed", "growth"}) {
                const auto name = QString(prefix) + QString::number(i);
                result[name] = value(name);
            }
        return result;
    }
    void fresh(const QString& context) const {
        expect("stage", 1, context);
        expect("tick", 0, context);
        expect("selected", 1, context);
        expect("harvested", 0, context);
        expect("delivered", 0, context);
        for (int i = 1; i <= 6; ++i) {
            expect("bed" + QString::number(i), 0, context);
            expect("growth" + QString::number(i), 0, context);
        }
        require(world.score == 0, context + ": score cleared");
    }
};
} // namespace


int main(int argc, char** argv) {
    QGuiApplication app(argc, argv);
    try {
        require(argc == 2, "Usage: clover_tests <template directory>");
        const QString source = QFileInfo(QString::fromLocal8Bit(argv[1])).absoluteFilePath();
        require(QDir(source).exists(), "Missing template: " + source);
        QTemporaryDir temporary;
        require(temporary.isValid(), "Temporary project");
        const auto copied = temporary.path() + "/project";
        copyTemplateTree(source, copied);
        const auto projects = QDir(copied).entryInfoList({"*.dotproj"}, QDir::Files);
        require(projects.size() == 1, "Expected one copied .dotproj");
        auto project = Project::open(projects.front().absoluteFilePath());
        // OnCreate checks saves before World exposes its data directory.
        // A unique in-memory name prevents loading a real user's save.
        project.name += " regression " + QUuid::createUuid().toString(QUuid::WithoutBraces);
        Garden game(std::move(project), temporary.path() + "/saves");
        game.step();
        game.expect("stage", 0, "Initially title");
        const auto title = game.snapshot();
        game.idle(300);
        require(game.snapshot() == title, "Title must not advance gameplay");
        game.expect("stage", 0, "Title remains idle");
        game.tap("SPACE");
        game.fresh("Start from title");
        for (int i = 0; i < 120; ++i)
            game.step({"SPACE"});
        game.expect("bed1", 0, "Held title SPACE must not plant");
        game.expect("stage", 1, "Held title SPACE stays in play");
        game.tap("LEFT");
        game.expect("selected", 1, "Left clamp");
        game.tap("UP");
        game.expect("selected", 1, "Up clamp");
        game.tap("RIGHT");
        game.expect("selected", 2, "Right moves one");
        game.step({"RIGHT"});
        game.expect("selected", 2, "Held arrow does not repeat");
        game.tap("DOWN");
        game.expect("selected", 5, "Down moves three");
        game.tap("UP");
        game.expect("selected", 2, "Up moves three");
        game.tap("DOWN");
        game.tap("DOWN");
        game.expect("selected", 7, "Down clamps to cottage");
        game.tap("RIGHT");
        game.expect("selected", 7, "Right clamp");
        game.tap("SPACE");
        game.expect("stage", 1, "Empty delivery cannot win");
        game.expect("delivered", 0, "Empty delivery rejected");
        game.idle(600);
        game.expect("stage", 1, "Idle has no failure timer");
        game.expect("harvested", 0, "Idle cannot harvest");
        game.select(1);
        game.tap("SPACE");
        game.expect("bed1", 1, "Plant seed");
        for (int i = 0; i < 120; ++i)
            game.step({"SPACE"});
        game.expect("bed1", 1, "Held SPACE cannot water");
        game.expect("growth1", 0, "Seed needs water to grow");
        game.tap("SPACE");
        game.expect("bed1", 2, "Water starts growing");
        game.idle(12);
        game.tap("Q");
        game.expect("stage", 4, "Q pauses");
        const auto paused = game.snapshot();
        const auto pausedScore = game.world.score;
        for (int i = 0; i < 150; ++i)
            game.step(i % 2 ? QSet<QString>{"RIGHT", "DOWN", "R"} : QSet<QString>{"LEFT", "UP"});
        require(game.snapshot() == paused && game.world.score == pausedScore,
                "Pause freezes tick, growth, selection, progress and restart");
        game.tap("SPACE");
        game.expect("stage", 1, "SPACE resumes");
        require(game.snapshot() == paused, "Resume SPACE must not perform gameplay");
        game.tap("Q");
        game.expect("stage", 4, "Pause again");
        const auto pausedAgain = game.snapshot();
        game.tap("Q");
        game.expect("stage", 1, "Q resumes");
        require(game.snapshot() == pausedAgain, "Resume Q must not advance growth");
        game.tap("Q");
        game.tap("B");
        game.expect("stage", 0, "B returns to title from pause");
        const auto returnedTitle = game.snapshot();
        game.idle(120);
        require(game.snapshot() == returnedTitle, "Returned title freezes gameplay");
        game.tap("SPACE");
        game.fresh("Title starts clean round");
        const auto harvestBed = [&](int bed, int expectedHarvests) {
            const auto suffix = QString::number(bed);
            game.select(bed);
            game.expect("bed" + suffix, 0, "Initially empty");
            game.tap("SPACE");
            game.expect("bed" + suffix, 1, "Plant");
            game.tap("SPACE");
            game.expect("bed" + suffix, 2, "Water");
            // Accept whether watering itself counts as the first growth tick;
            // thereafter each play update must advance growth exactly once.
            auto growth = game.value("growth" + suffix);
            require(growth == 0 || growth == 1, "Initial growing tick");
            while (growth < 90) {
                game.expect("bed" + suffix, 2, "No bloom before 90 ticks");
                game.step({"SPACE"});
                game.expect("growth" + suffix, growth + 1, "One growth tick per play update");
                growth += 1;
            }
            game.expect("bed" + suffix, 3, "Bloom at 90 ticks");
            for (int i = 0; i < 120; ++i)
                game.step({"SPACE"});
            game.expect("bed" + suffix, 3, "Held water SPACE cannot harvest bloom");
            game.expect("harvested", expectedHarvests - 1, "No automatic harvest");
            game.tap("SPACE");
            game.expect("bed" + suffix, 4, "Harvest bloom");
            game.expect("harvested", expectedHarvests, "Harvest exactly once");
            const auto score = game.world.score;
            game.tap("SPACE");
            game.expect("bed" + suffix, 4, "Harvested bed remains harvested");
            game.expect("harvested", expectedHarvests, "Repeated harvest cannot count twice");
            require(game.world.score == score, "Repeated harvest cannot score twice");
            game.expect("stage", 1, "Harvest alone never wins");
        };
        harvestBed(1, 1);
        game.select(2);
        game.tap("SPACE");
        game.select(3);
        game.tap("SPACE");
        game.tap("SPACE");
        game.idle(10);
        game.tap("R");
        game.fresh("Restart clears harvested, seeded, growing beds and counters");
        const auto initialWins = game.world.data.values.value("wins");
        for (int bed = 1; bed <= 6; ++bed) {
            harvestBed(bed, bed);
            if (bed < 6) {
                game.select(7);
                game.tap("SPACE");
                game.expect("stage", 1, "Partial delivery cannot win");
                game.expect("delivered", 0, "Partial delivery rejected");
                game.expect("harvested", bed, "Partial delivery preserves harvest");
                require(game.world.data.values.value("wins") == initialWins, "No premature wins");
            }
        }
        game.idle(600);
        game.expect("stage", 1, "Six harvests still require delivery");
        game.expect("delivered", 0, "No automatic delivery");
        game.select(7);
        game.tap("SPACE");
        game.expect("stage", 2, "Cottage delivery wins");
        game.expect("delivered", 1, "Delivery recorded");
        game.expect("harvested", 6, "Win preserves harvest count");
        require(game.world.data.values.value("wins") == initialWins + 1, "Exactly one win recorded");
        const auto won = game.snapshot();
        const auto wonScore = game.world.score;
        for (int i = 0; i < 120; ++i)
            game.step({"SPACE"});
        game.idle(120);
        game.tap("RIGHT");
        game.tap("Q");
        require(game.snapshot() == won && game.world.score == wonScore, "Won state cannot advance");
        game.expect("stage", 2, "Held delivery SPACE cannot start another round");
        require(game.world.data.values.value("wins") == initialWins + 1, "No duplicate wins");
        require(QFileInfo::exists(game.world.data.slot(1)), "Win saves inside temporary directory");
        game.tap("SPACE");
        game.fresh("SPACE starts new round after win");
        require(game.world.data.values.value("wins") == initialWins + 1, "New round preserves wins");
        Images images;
        QImage frame(960, 540, QImage::Format_ARGB32);
        frame.fill(Qt::transparent);
        QPainter painter(&frame);
        require(paint(painter, game.world.project, images, &game.world) > 0, "Clover scene renders");
        painter.end();
        printf("Clover Cottage gameplay regression passed\n");
    } catch (const std::exception& ex) {
        qCritical() << ex.what();
        return 1;
    }
    return 0;
}

