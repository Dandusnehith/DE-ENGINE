#pragma once
#include "behavior.h"
namespace studio {
inline QString flowHelp(const QString& op) {
    static const QMap<QString, QString> help{
        {"Create", "Run once when this object starts. Connect its output to the first action."},
        {"Update", "Run every game tick (60 times per second). Use this for continuous movement."},
        {"Axis", "Read two keys: the first gives -1, the second +1, and neither gives 0. Example: LEFT,RIGHT."},
        {"Pressed", "True only on the tick a key is first pressed. Example: SPACE for jumping."},
        {"Held", "True for as long as a key is held down. Enter a key such as SPACE or LEFT."},
        {"Branch", "Choose a path: True when input A is true, otherwise False. Connect actions to either output."},
        {"Grounded", "True when the physics body is touching ground. Use with a Dynamic body and a collider."},
        {"And", "True only when both A and B are true. Combine a pressed key with Grounded for a jump."},
        {"Multiply", "Multiply A by B. Multiply a direction (-1 to 1) by speed to control movement."},
        {"Set velocity X", "Set horizontal speed in pixels per second. Positive moves right; negative moves left."},
        {"Set velocity Y", "Set vertical speed in pixels per second. Negative moves up; positive moves down."},
        {"TriggerEnter", "Run when another collider enters this object's sensor. Enable Sensor and a collider first."},
        {"Other tag", "Check whether the object touching this one has the given tag, such as Player."},
        {"Add score", "Add input A to the game score. Set A to 1 for a collectible."},
        {"Destroy", "Remove this object from the running game. The saved scene is unchanged."},
        {"Translate", "Move by A pixels horizontally and B vertically each time this action runs."},
        {"Position", "Set this object's X position to A and Y position to B."},
        {"Log", "Write a label and input A to the Console to inspect what your graph is doing."}
    };
    if (help.contains(op))
        return help.value(op);
    const auto type = de::library().value(op);
    return type.event() ? "Starts an action chain when this event occurs. Connect its output to an action."
         : type.exec() ? "An action: connect the white In pin to an event or another action. Double-click to set values."
                       : "A value: connect its output to a matching Number or Bool input. Values are read when an action needs them.";
}
inline de::Graph flowRecipe(int recipe, double speed = 170) {
    de::Graph graph;
    auto add = [&](QString op, QPointF pos, QString param = {}) {
        de::Node node;
        node.op = op; node.pos = pos; node.param = param;
        graph.nodes.append(node);
    };
    if (recipe < 2) {
        add("Update", {0, 0});
        add("Set velocity X", {440, 0});
        add("Axis", {0, 150}, "LEFT,RIGHT");
        add("Multiply", {220, 150});
        graph.nodes[0].next = 1;
        graph.nodes[1].a = 3;
        graph.nodes[3].a = 2;
        graph.nodes[3].vb = speed;
        if (recipe == 1) {
            add("Branch", {660, 0});
            add("Pressed", {0, 320}, "SPACE");
            add("Grounded", {0, 470});
            add("And", {220, 320});
            add("Set velocity Y", {880, 0});
            graph.nodes[1].next = 4;
            graph.nodes[4].a = 7;
            graph.nodes[4].next = 8;
            graph.nodes[7].a = 5;
            graph.nodes[7].b = 6;
            graph.nodes[8].va = -365;
        }
    } else {
        add("TriggerEnter", {0, 0});
        add("Other tag", {0, 160}, "Player");
        add("Branch", {220, 0});
        add("Add score", {440, 0});
        add("Destroy", {660, 0});
        graph.nodes[0].next = 2;
        graph.nodes[2].a = 1;
        graph.nodes[2].next = 3;
        graph.nodes[3].va = 1;
        graph.nodes[3].next = 4;
    }
    graph.validate();
    return graph;
}
}