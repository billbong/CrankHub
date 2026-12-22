"""Independent integer replay oracle for the 64-agent pursuit test."""
actors = [(i*43 % 400, i*73 % 240, i % 9, 0) for i in range(64)]
digest = 2166136261


def mix(h, value):
    return ((h ^ value) * 16777619) & 0xffffffff


for tick in range(660):
    target = 160 + 20 * ((tick // 45) % 5)
    digest = mix(digest, target)
    for i, (x, y, cooldown, count) in enumerate(actors):
        if cooldown:
            cooldown -= 1
        else:
            x += (target > x) - (target < x)
            y += (120 > y) - (120 < y)
            if (x, y) == (target, 120):
                x = (target + 173 + i) % 400
                y = (209 + i) % 240
                cooldown = 6 + i % 13
                count += 1
        actors[i] = (x, y, cooldown, count)
        for v in actors[i]:
            digest = mix(digest, v)

print(f"arena_frames=660 spawns={sum(a[3] for a in actors)} digest={digest:08x}")
