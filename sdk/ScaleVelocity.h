#pragma once
#include "behavior.h"
namespace de::samples {
inline void registerMovement() {
    auto& nodes = library();
    require(!nodes.contains("Scale velocity"), "Node name already used");
    nodes.insert("Scale velocity", NodeType{"Movement", "Exec", "Number", "Number", "",
                                            [](Frame& frame, double x, double y, QString) -> double {
                                                frame.s.vx *= x;
                                                frame.s.vy *= y;
                                                return 0;
                                            }});
}
} // namespace de::samples
