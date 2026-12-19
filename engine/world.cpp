#include "world.h"
#include <SDL3/SDL.h>
namespace de {
constexpr float ppm = 32;
Audio::~Audio() {
    stop();
}
void Audio::stop() {
    if (stream)
        SDL_DestroyAudioStream(stream);
    stream = nullptr;
    paused = false;
    repeat = false;
}
void Audio::pause(bool value) {
    if (stream && paused != value) {
        paused = value;
        if (paused)
            SDL_PauseAudioStreamDevice(stream);
        else
            SDL_ResumeAudioStreamDevice(stream);
    }
}
void Audio::start(QString path, double gain, bool loop) {
    stop();
    if (!SDL_WasInit(SDL_INIT_AUDIO))
        require(SDL_InitSubSystem(SDL_INIT_AUDIO), SDL_GetError());
    SDL_AudioSpec spec;
    Uint8* bytes = nullptr;
    Uint32 len = 0;
    require(SDL_LoadWAV(path.toUtf8(), &spec, &bytes, &len), "Cannot load WAV: " + path);
    clip = QByteArray(reinterpret_cast<char*>(bytes), len);
    SDL_free(bytes);
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    require(stream, QString("Audio: ") + SDL_GetError());
    repeat = loop;
    SDL_SetAudioStreamGain(stream, float(gain));
    require(SDL_PutAudioStreamData(stream, clip.constData(), clip.size()) && SDL_FlushAudioStream(stream) &&
                SDL_ResumeAudioStreamDevice(stream),
            "Audio playback failed");
}
void Audio::tick() {
    if (repeat && stream && SDL_GetAudioStreamQueued(stream) < clip.size() / 2)
        SDL_PutAudioStreamData(stream, clip.constData(), clip.size());
}
World::World(Project p, bool audio, const QMap<QString, QString>& overrides)
    : sound(audio), project(std::move(p)), actors(project.scene.entities.size()) {
    project.validate();
    physics.SetContactListener(this);
    auto identity =
        QCryptographicHash::hash(project.name.toUtf8(), QCryptographicHash::Sha256).toHex().left(24);
    data.directory = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/Saves/" +
                     QString::fromLatin1(identity);
    for (int i = 0; i < actors.size(); ++i) {
        auto& e = project.scene.entities[i];
        auto& a = actors[i];
        if (e.camera)
            cameras.append(i);
        if (!e.flow.isEmpty())
            a.graph = Graph::load(document(overrides.value(e.flow, project.asset(e.flow))));
        if (!e.lua.isEmpty())
            a.script = std::make_unique<Script>(overrides.value(e.lua, project.asset(e.lua)));
        if (e.body != "None" || e.shape != "None") {
            b2BodyDef def;
            def.type = e.body == "Dynamic"     ? b2_dynamicBody
                       : e.body == "Kinematic" ? b2_kinematicBody
                                               : b2_staticBody;
            def.fixedRotation = true;
            def.position.Set(e.x / ppm, e.y / ppm);
            def.angle = qDegreesToRadians(e.angle);
            def.gravityScale = e.gravity;
            def.userData.pointer = i;
            a.body = physics.CreateBody(&def);
            if (e.shape != "None") {
                b2PolygonShape box;
                box.SetAsBox(e.w / (2 * ppm), e.h / (2 * ppm));
                b2CircleShape circle;
                circle.m_radius = qMin(e.w, e.h) / (2 * ppm);
                b2FixtureDef fix;
                fix.shape = &box;
                if (e.shape == "Circle")
                    fix.shape = &circle;
                fix.isSensor = e.sensor;
                fix.density = 1;
                fix.friction = e.friction;
                fix.restitution = e.bounce;
                a.body->CreateFixture(&fix);
            }
        }
        a.state.play = e.autoplay;
        dispatch(i, "Create");
        sync(i);
    }
}
void World::contact(b2Contact* c, bool enter) {
    auto a = c->GetFixtureA(), b = c->GetFixtureB();
    QString prefix = a->IsSensor() || b->IsSensor() ? "Trigger" : "Collision";
    pending.append({int(a->GetBody()->GetUserData().pointer), int(b->GetBody()->GetUserData().pointer),
                    prefix + (enter ? "Enter" : "Exit")});
}
void World::pause(bool value) {
    music.pause(value || output.muted || previewMute);
    for (auto& effect : effects)
        effect.pause(value || previewMute);
    for (auto& a : actors)
        a.audio.pause(value || previewMute);
}
void World::presentAudio() {
    if (sound) {
        for (const auto& cue : std::as_const(output.cues)) {
            if (!cue.loop && (output.muted || previewMute))
                continue;
            try {
                require(project.assets.value(cue.asset).endsWith(".wav", Qt::CaseInsensitive),
                        "Expected WAV asset: " + cue.asset);
                auto& voice = cue.loop ? music : effects[channel++ % 8];
                voice.start(project.asset(cue.asset), cue.gain, cue.loop);
            } catch (std::exception& ex) {
                messages << ex.what();
            }
        }
        if (output.muted || previewMute) {
            music.pause(true);
            for (auto& effect : effects)
                effect.stop();
        } else {
            music.pause(false);
            music.tick();
        }
    }
    output.cues.clear();
}
void World::dispatch(int i, QString event, QString other) {
    auto& a = actors[i];
    if (a.state.dead)
        return;
    auto& e = project.scene.entities[i];
    Frame frame{e, a.state, held, pressed, score, other, messages, data, &output};
    try {
        a.graph.run(event, frame, a.trace, breakpoint);
        if (a.script)
            a.script->run(event, frame);
        for (auto x : {e.x, e.y, e.angle, a.state.vx, a.state.vy})
            require(std::isfinite(x) && qAbs(x) <= 1e7, "Transform or velocity out of range");
    } catch (std::exception& ex) {
        throw std::runtime_error((e.name + " / " + event + ": " + ex.what()).toStdString());
    }
}
QTransform World::camera(double parallax) const {
    auto& scene = project.scene;
    for (int index : cameras)
        if (auto& e = scene.entities[index]; e.visible) {
            auto center = QPointF(scene.width / 2., scene.height / 2.);
            auto target = center + (e.bounds().center() - center) * parallax;
            QTransform view;
            view.translate(center.x(), center.y());
            view.scale(e.cameraZoom, e.cameraZoom);
            view.translate(-target.x(), -target.y());
            return view;
        }
    return {};
}
void World::emitParticles(int i, int count) {
    auto& a = actors[i];
    auto& e = project.scene.entities[i];
    for (int j = 0; j < count && particles.size() < 10000; ++j) {
        int n = a.emitted++;
        double fraction = fmod(n * .61803398875, 1.);
        double dir = qDegreesToRadians(e.particleAngle + (fraction - .5) * e.spread);
        double speed = e.particleSpeed * (.45 + .55 * (n % 13) / 12.);
        double duration = e.lifetime * (.8 + .2 * (n % 7) / 6.);
        particles.append({{e.x, e.y},
                          {cos(dir) * speed, sin(dir) * speed},
                          duration,
                          duration,
                          e.particleGravity,
                          e.particleSize,
                          QColor(e.particleColor)});
    }
}
void World::sync(int i) {
    auto& a = actors[i];
    auto& s = a.state;
    auto& e = project.scene.entities[i];
    if (s.emitBurst) {
        emitParticles(i, e.burst);
        s.emitBurst = false;
    }
    if (s.stop)
        a.audio.stop();
    if (sound && !previewMute && s.play && !e.audio.isEmpty()) {
        try {
            a.audio.start(project.asset(e.audio), e.volume, e.loop);
        } catch (std::exception& ex) {
            messages << ex.what();
        }
    }
    s.play = s.stop = false;
    a.audio.tick();
    if (s.dead) {
        e.visible = false;
        if (a.body && a.body->IsEnabled())
            a.body->SetEnabled(false);
        return;
    }
    if (auto b = a.body) {
        auto pos = b->GetPosition();
        float angle = qDegreesToRadians(e.angle);
        if (qAbs(pos.x * ppm - e.x) > .001 || qAbs(pos.y * ppm - e.y) > .001 ||
            qAbs(angle - b->GetAngle()) > .0001)
            b->SetTransform({float(e.x / ppm), float(e.y / ppm)}, angle);
        b->SetLinearVelocity({float(s.vx / ppm), float(s.vy / ppm)});
    }
}
void World::step(const QSet<QString>& keys, std::optional<QPointF> click) {
    QElapsedTimer timer;
    timer.start();
    pressed = keys - held;
    held = keys;
    output.ink.clear();
    breakpoint = false;
    auto& es = project.scene.entities;
    for (int i = 0; i < actors.size(); ++i) {
        if (click && es[i].visible &&
            es[i].bounds().contains(es[i].screen ? *click : camera(es[i].parallax).inverted().map(*click)))
            dispatch(i, "Click");
        dispatch(i, "Update");
        sync(i);
        auto& a = actors[i];
        if (!a.state.dead && es[i].emission > 0) {
            a.emission += Frame::dt * es[i].emission;
            int count = int(a.emission);
            a.emission -= count;
            emitParticles(i, count);
        }
    }
    auto start = timer.nsecsElapsed();
    physics.Step(Frame::dt, 8, 3);
    physicsMs = (timer.nsecsElapsed() - start) / 1e6;
    for (int i = 0; i < actors.size(); ++i) {
        auto& a = actors[i];
        auto& s = a.state;
        auto& e = es[i];
        if (s.dead)
            continue;
        if (auto b = a.body) {
            e.x = b->GetPosition().x * ppm;
            e.y = b->GetPosition().y * ppm;
            s.vx = b->GetLinearVelocity().x * ppm;
            s.vy = b->GetLinearVelocity().y * ppm;
        } else {
            e.x += s.vx * Frame::dt;
            e.y += s.vy * Frame::dt;
        }
        s.grounded = false;
    }
    contacts.clear();
    for (auto c = physics.GetContactList(); c; c = c->GetNext()) {
        if (!c->IsTouching() || c->GetFixtureA()->IsSensor() || c->GetFixtureB()->IsSensor())
            continue;
        b2WorldManifold m;
        c->GetWorldManifold(&m);
        for (int j = 0; j < c->GetManifold()->pointCount; ++j)
            contacts.append({m.points[j].x * ppm, m.points[j].y * ppm});
        if (qAbs(m.normal.y) > .55)
            actors[(m.normal.y > 0 ? c->GetFixtureA() : c->GetFixtureB())->GetBody()->GetUserData().pointer]
                .state.grounded = true;
    }
    auto events = std::exchange(pending, {});
    for (auto& c : events) {
        dispatch(c.a, c.event, es[c.b].tag);
        dispatch(c.b, c.event, es[c.a].tag);
        sync(c.a);
        sync(c.b);
    }
    for (auto& p : particles) {
        p.life -= Frame::dt;
        p.v.ry() += p.gravity * Frame::dt;
        p.p += p.v * Frame::dt;
    }
    particles.removeIf([](auto& p) { return p.life <= 0; });
    if (data.saveRequest >= 0 || data.loadRequest >= 0) {
        try {
            data.commit(score);
        } catch (std::exception& ex) {
            messages << QString("Save: ") + ex.what();
        }
    }
    presentAudio();
    while (messages.size() > 512)
        messages.removeFirst();
    seconds = ++ticks * Frame::dt;
    tickMs = timer.nsecsElapsed() / 1e6;
}
QList<int> drawOrder(const Scene& s) {
    QList<int> order;
    for (int i = 0; i < s.entities.size(); ++i)
        order << i;
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        auto& x = s.entities[a];
        auto& y = s.entities[b];
        return x.screen == y.screen ? x.layer < y.layer : x.screen < y.screen;
    });
    return order;
}
int paint(QPainter& p, const Project& project, Images& images, const World* world, bool debug,
          double preview) {
    auto& scene = project.scene;
    int draws = 0;
    p.fillRect(QRectF(0, 0, scene.width, scene.height), QColor(scene.background));
    for (auto i : drawOrder(scene)) {
        auto& e = scene.entities[i];
        if (!e.visible)
            continue;
        p.save();
        if (world && !e.screen)
            p.setWorldTransform(world->camera(e.parallax), true);
        p.translate(e.x, e.y);
        p.rotate(e.angle);
        p.scale(e.flip ? -1 : 1, 1);
        p.setOpacity(e.opacity);
        QRectF rect(-e.w / 2, -e.h / 2, e.w, e.h);
        if (!e.sprite.isEmpty()) {
            auto& img = images.tinted(project, e.sprite, e.color);
            int width = img.width() / e.frames;
            int frame = int(std::fmod((world ? world->seconds : preview) * e.fps, e.frames));
            p.drawImage(rect, img, QRectF(width * frame, 0, width, img.height()));
            ++draws;
        } else if (e.text.isEmpty() && !e.camera && e.emission == 0) {
            p.fillRect(rect, QColor(e.color));
            ++draws;
        }
        if (!e.text.isEmpty()) {
            if (e.screen && e.tag == "Button" && e.sprite.isEmpty())
                p.fillRect(rect, QColor("#23544c"));
            QFont font("Segoe UI");
            font.setPixelSize(e.font);
            font.setWeight(QFont::DemiBold);
            p.setFont(font);
            p.setPen(QColor(e.color));
            static const Gameplay defaults;
            auto text = (world ? world->data : defaults).format(e.text, world ? world->score : 0);
            p.drawText(rect, Qt::AlignCenter, text);
            ++draws;
        }
        if (debug && e.shape != "None") {
            p.setPen(QPen(e.sensor ? QColor("#ffb450") : QColor("#51ffab"), 1));
            if (e.shape == "Box")
                p.drawRect(rect);
            else
                p.drawEllipse(QPointF(), qMin(e.w, e.h) / 2, qMin(e.w, e.h) / 2);
            if (world) {
                auto& s = world->actors[i].state;
                p.drawLine(QPointF(), QPointF(s.vx, s.vy) * .2);
            }
        }
        p.restore();
    }
    if (world) {
        p.save();
        p.setWorldTransform(world->camera(), true);
        for (auto& item : world->particles) {
            auto c = item.color;
            double ratio = item.life / item.duration;
            c.setAlphaF(qBound(0., ratio * 2, 1.));
            double size = item.size * (.35 + .65 * ratio);
            p.fillRect(QRectF(item.p, QSizeF(size, size)), c);
            ++draws;
        }
        if (debug)
            for (auto pos : world->contacts)
                p.fillRect(QRectF(pos - QPointF(2, 2), QSizeF(4, 4)), Qt::red);
        p.restore();
        p.save();
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        for (const auto& cmd : world->output.ink) {
            ++draws;
            auto r = cmd.rect;
            p.setPen(Qt::NoPen);
            p.setBrush(cmd.color);
            switch (cmd.kind) {
            case Ink::Box:
                p.drawRoundedRect(r, cmd.a, cmd.a);
                break;
            case Ink::Oval:
                p.drawEllipse(r);
                break;
            case Ink::Image:
                p.setOpacity(cmd.a);
                p.drawImage(r, images.get(project, cmd.value));
                p.setOpacity(1);
                break;
            case Ink::Text: {
                QFont font(cmd.b == 1 ? "Georgia" : cmd.b == 2 ? "Consolas" : "Segoe UI");
                font.setPixelSize(int(cmd.a));
                font.setBold(true);
                p.setFont(font);
                p.setPen(cmd.color);
                p.drawText(r, Qt::AlignCenter | Qt::TextSingleLine | Qt::TextDontClip, cmd.value);
                break;
            }
            case Ink::Strip: {
                // Top and bottom edges with independent widths for road projection.
                QPointF poly[] = {r.topLeft(), r.topRight(), {cmd.a + cmd.b, r.bottom()}, {cmd.a, r.bottom()}};
                p.drawPolygon(poly, 4);
                break;
            }
            }
        }
        p.restore();
    }
    return draws;
}
} // namespace de
