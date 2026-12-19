#pragma once
#include "behavior.h"
#include <QPainter>
#include <box2d/box2d.h>
struct SDL_AudioStream;
namespace de {
class Audio {
    SDL_AudioStream* stream = nullptr;
    QByteArray clip;
    bool repeat = false;
    bool paused = false;

  public:
    ~Audio();
    void start(QString path, double gain, bool loop);
    void stop();
    void pause(bool);
    void tick();
};
struct Actor {
    State state;
    b2Body* body = nullptr;
    std::unique_ptr<Script> script;
    Graph graph;
    QList<int> trace;
    Audio audio;
    double emission = 0;
    int emitted = 0;
};
struct Particle {
    QPointF p, v;
    double life, duration, gravity, size;
    QColor color;
};
class World : public b2ContactListener {
    struct Contact {
        int a, b;
        QString event;
    };
    QList<Contact> pending;
    void contact(b2Contact*, bool enter);
    void BeginContact(b2Contact* c) override { contact(c, true); }
    void EndContact(b2Contact* c) override { contact(c, false); }
    void dispatch(int, QString, QString other = {});
    void sync(int);
    void emitParticles(int, int);
    QSet<QString> held, pressed;
    b2World physics{{0, 24}};
    bool sound;
    Audio music, effects[8];
    int channel = 0;
    void presentAudio();
    QList<int> cameras;

  public:
    Project project;
    Gameplay data;
    Presentation output;
    std::vector<Actor> actors;
    QStringList messages;
    QList<Particle> particles;
    QList<QPointF> contacts;
    double score = 0, seconds = 0, physicsMs = 0, tickMs = 0;
    bool breakpoint = false;
    bool previewMute = false;
    int ticks = 0;
    explicit World(Project p, bool audio = true, const QMap<QString, QString>& overrides = {});
    void step(const QSet<QString>& keys, std::optional<QPointF> click = {});
    void pause(bool);
    QTransform camera(double parallax = 1) const;
};
QList<int> drawOrder(const Scene&);
int paint(QPainter&, const Project&, Images&, const World* world = nullptr, bool debug = false,
          double preview = 0);
} // namespace de
