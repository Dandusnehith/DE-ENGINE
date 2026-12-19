#pragma once
#include "project.h"
namespace de {
struct Gameplay {
    QString directory;
    double health = 100, currency = 0, experience = 0;
    QMap<QString, double> values;
    QMap<QString, int> items, quests;
    std::optional<QPointF> checkpoint;
    int saveRequest = -1, loadRequest = -1;
    void adjust(QString item, double delta);
    void quest(QString name, int stage);
    void writeValue(QString name, double number);
    void damage(double amount);
    QString slot(int index) const;
    bool exists(int index) const;
    void commit(double& score);
    QString format(QString text, double score) const;
};
} // namespace de
