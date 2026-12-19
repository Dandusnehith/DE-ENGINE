# Native node registration

`de::library()` is the process-wide registry shared by the graph browser,
validator and interpreter. Register compiled extensions exactly once during
startup, before loading a graph, on the same thread. Build both the Editor
and Player with the added nodes. This interface is source-level; there is
no dynamic binary plugin loader.

```cpp
#include "behavior.h"
void registerMovement() {
    auto& nodes = de::library();
    de::require(!nodes.contains("Scale velocity"), "Node name already used");
    nodes.insert("Scale velocity", de::NodeType{
        "Movement", "Exec", "Number", "Number", "",
        [](de::Frame& frame, double x, double y, QString) -> double {
            frame.s.vx *= x;
            frame.s.vy *= y;
            return 0;
        }
    });
}
```

The first field is a browser category. `Event` is reserved for engine-issued
events. The output is `Exec`, `Bool` or `Number`; each data input is `Bool`,
`Number`, or empty for absent. The fifth field is a label for an optional
string parameter. `Frame` references the current entity, simulation state,
input snapshot, score, other collider tag, log and shared gameplay data.
Velocities use virtual pixels per second. Don't retain references past the
call. Return finite numbers, zero or one for Bool, and zero for actions.
Use pure operations for data outputs because each consumer evaluates them.
`require` gives an error with entity and event context. Node names are
persistent identifiers; changing a name requires migrating existing graphs.
