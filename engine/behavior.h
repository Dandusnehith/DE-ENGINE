#pragma once
#include "gameplay.h"
struct lua_State;
namespace de {
// Screen-space commands are recorded once per simulation tick. Repainting an
// editor dock (including while paused) must not advance the Lua VM.
struct Ink {
    enum Kind { Box, Oval, Image, Text, Strip } kind;
    QRectF rect;
    QString value;
    QColor color;
    double a = 0, b = 0;
};
struct Cue {
    QString asset;
    double gain;
    bool loop;
};
struct Presentation {
    QList<Ink> ink;
    QList<Cue> cues;
    bool muted = false;
};
struct State {
    double vx = 0, vy = 0;
    bool grounded = false, dead = false, play = false, stop = false, emitBurst = false;
    QHash<QString, double> vars;
    QHash<QString, QList<double>> arrays;
    QHash<QString, QHash<int, double>> dictionaries;
};
struct Frame {
    Entity& e;
    State& s;
    const QSet<QString>& held;
    const QSet<QString>& pressed;
    double& score;
    QString other;
    QStringList& log;
    Gameplay& game;
    Presentation* output = nullptr;
    static constexpr double dt = 1. / 60;
};
struct NodeType {
    QString group, output, a, b, field;
    using Operation = std::function<double(Frame&, double, double, QString)>;
    Operation run;
    bool event() const { return group == "Event"; }
    bool exec() const { return output == "Exec"; }
};
QMap<QString, NodeType>& library();
struct Node {
    QString op, param;
    QPointF pos;
    int next = -1, alt = -1, a = -1, b = -1;
    double va = 0, vb = 0;
    bool breakpoint = false;
};
struct Graph {
    QList<Node> nodes;
    static Graph load(Json);
    Json json() const;
    void validate() const;
    void run(QString event, Frame&, QList<int>& trace, bool& hit) const;
};
class Script {
    size_t memory = 0;
    lua_State* L = nullptr;
    QString file;
    void check(int status);

  public:
    explicit Script(QString path);
    ~Script();
    Script(const Script&) = delete;
    void run(QString event, Frame&);
};
} // namespace de
