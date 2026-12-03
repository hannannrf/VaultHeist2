# Adding or changing a mission

Missions live in `levels/act1.json` to `levels/act5.json`. Each file holds one act and its
missions. The game never stores reference answers: it always computes them with
`GraphAlgorithms` and checks them with `Validator`. So changing a map can never leave a stale
answer key.

## File shape

```json
{
  "act": "Act 2: The Getaway",
  "levels": [
    {
      "id": "2.1",
      "title": "Fastest Escape",
      "kind": "dijkstra",
      "mission": "One or two sentences: the goal, shown in the briefing bubble.",
      "topic": "The idea behind it, shown under THE IDEA.",
      "briefing": "How to play this mission, shown under HOW TO PLAY.",
      "directed": false,
      "source": "VLT",
      "target": "AIR",
      "penalty": 2,
      "mistakesAllowed": 3,
      "districts": [
        { "label": "VLT", "name": "Vault", "x": 90, "y": 280 }
      ],
      "streets": [
        { "from": "VLT", "to": "DCK", "cost": 4, "capacity": 0 }
      ],
      "questions": [],
      "extraStreet": { "from": "ESC", "to": "CRW" }
    }
  ]
}
```

| Field | Meaning |
|---|---|
| `kind` | `map`, `scout`, `dijkstra`, `bellmanford`, `kruskal`, `prim`, `topo`, `bipartite`, `weakpoints` or `maxflow` |
| `directed` | `true` for one-way streets |
| `source`, `target` | District labels. See the rules table for which kinds need them. |
| `penalty` | Heat added by each wrong answer |
| `mistakesAllowed` | Heat capacity on non-route missions = `mistakesAllowed x penalty` |
| `districts` | `label` (short tag, unique), `name`, and `x` / `y` on the 800 x 560 map |
| `streets` | `cost` (default 1; may be negative only for Bellman-Ford) and `capacity` (max flow) |
| `questions` | Optional quiz, played first. See the question kinds below. |
| `extraStreet` | `topo` only, optional: a new demand added after the order is found ("is an order still possible?") |

Question kinds:

- `{ "kind": "neighbours", "district": "DCK", "text": "..." }`: click every neighbour of `district`, then Submit.
- `{ "kind": "mostStreets", "text": "..." }`: click any district with the highest degree.
- `{ "kind": "choice", "text": "...", "options": ["A", "B", "C"], "answer": 1 }`: `answer` is the index of the correct option.

## Rules the loader checks

`LevelManager::checkLevel` refuses a mission that breaks its algorithm's rules. The error names
the mission and the problem.

| Kind | Needs |
|---|---|
| `topo`, `maxflow`, `bellmanford` | `"directed": true` |
| `scout`, `kruskal`, `prim`, `bipartite`, `weakpoints` | `"directed": false` |
| `scout`, `dijkstra`, `bellmanford`, `prim`, `maxflow` | a `source` |
| `dijkstra`, `maxflow` | a `target` different from the source |
| `dijkstra` | no negative cost |
| `maxflow` | every capacity above 0 |
| all | unique labels, districts inside 800 x 560, no self-loop, no two streets joining the same pair |

## Good puzzle design

- **Avoid ties at decisions.** If two districts have the same smallest cost, more than one click is correct. The game accepts any of them, but the lesson is clearer without ties. The unit test "2.1: no tie at any Dijkstra decision" shows how to check this.
- **Keep labels three letters long** and districts at least 120 px apart, so name tags and cost labels do not overlap.
- **Neighbours are visited in label order.** BFS and DFS check neighbours in alphabetical order of their tags (adjacency lists are sorted), so say that in the briefing.

## Checking a change

```powershell
bin\Release\EscapeNetworkTests.exe levels
```

```powershell
bin\Release\EscapeNetwork.exe --selftest selftest
```

- **Unit tests:** "Level files" loads every act and checks each mission's known answers.
- **Self test:** plays every mission with correct answers and fails unless each one validates with 3 stars. Its screenshots show how the map looks.

## Limits

- **10 missions:** the campaign board is laid out for 5 acts with 2 missions each. More missions load and play, but they need a new board layout in `CampaignMap::cardBox`.
- **Unit tests:** "Level files" expects exactly the ten shipped missions and their answers, so update it when a map changes on purpose.
