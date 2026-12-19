"""Build and solve a deterministic set of original 7 by 6 delivery routes.
The first three introduce turns, walking around a parcel and multiple goals.
Replace only the marked data block in Game.lua so level design is reproducible.
"""
import collections
import pathlib
import random

directions = [-1, 1, -10, 10]
cells = {10*y+x for x in range(1, 8) for y in range(1, 7)}
randomizer = random.Random(218)


def solve(player, boxes, targets, free):
    queue = collections.deque([(player, boxes, "", 0)])
    visited = {(player, boxes)}
    while queue and len(visited) < 26000:
        p, b, moves, pushes = queue.popleft()
        if b == targets:
            return moves, pushes
        for index, offset in enumerate(directions):
            q = p + offset
            if q not in free:
                continue
            next_boxes = b
            if q in b:
                end = q + offset
                if end not in free or end in b:
                    continue
                if end not in targets and not any(end+d in free and end-d in free for d in (1,10)):
                    continue
                next_boxes = b - {q} | {end}
            if (q, next_boxes) not in visited:
                visited.add((q, next_boxes))
                queue.append((q, next_boxes, moves+str(index+1), pushes + (q in b)))


def build():
    yield 32, [34], [36], [12, 17, 26, 45, 51, 53, 57, 65]
    yield 42, [44], [25], [11, 15, 22, 34, 37, 52, 56, 64]
    yield 43, [33, 45], [13, 46], [14, 22, 26, 36, 41, 54, 57, 67]
    for i in range(15):
        while True:
            walls = sorted(randomizer.sample(sorted(cells), randomizer.randint(6, 10)))
            free = cells - set(walls)
            n = 2 if i < 7 else 3
            boxes = randomizer.sample(sorted(free & {x for x in cells if 20<x<60 and x%10 in range(2,7)}), n)
            player, *goals = randomizer.sample(sorted(free - set(boxes)), n+1)
            route = solve(player, frozenset(boxes), set(goals), free)
            if route and 12+i*2 <= len(route[0]) <= 20+i*2 and route[1] >= 4+i//2:
                yield player, boxes, goals, walls
                break


script = pathlib.Path(__file__).resolve().parents[1] / "templates/Mosslight Post/Scripts/Game.lua"
levels = []
for start, boxes, goals, walls in build():
    moves, pushes = solve(start, frozenset(boxes), set(goals), cells-set(walls))
    print(len(levels)+1, len(moves), pushes)
    def seq(items):
        return "{" + ",".join(map(str,items)) + "}"
    levels.append(f"    {{{start}, {seq(boxes)}, {seq(goals)}, {seq(walls)}, {seq(moves)}}},")
source = script.read_text(encoding="utf8")
before, _, after = source.split("-- ROUTES")
script.write_text(before+"-- ROUTES\n"+"\n".join(levels)+"\n-- ROUTES"+after,encoding="utf8")
