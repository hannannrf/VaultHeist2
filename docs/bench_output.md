## Reference results on the campaign maps

- **1.1 Map the City**: 6 districts, 8 streets.
- **1.2 Scout the Districts**: BFS order VLT ALY PWN BAR GRG; DFS order VLT ALY BAR GRG PWN; components 2.
- **2.1 Fastest Escape**: Every reachable district is settled with its cheapest cost. Route VLT MKT DCK TNL AIR, cost 14.
- **2.2 Toll Trap**: Toll trap! A negative cycle is reachable from Vault, so no cheapest route exists.
- **3.1 Build the Tunnel**: Minimum spanning tree: 6 streets, total cost 39.
- **3.2 Power the District**: Minimum spanning tree: 6 streets, total cost 28.
- **4.1 Schedule the Heist**: Valid order for all 7 jobs. Order SCT BLU TLS CRW VAN DRL ESC.
- **4.2 Crew Assignment**: Not bipartite: street Fox - Gem links two people of the same crew.
- **5.1 Find the Weak Point**: 3 weak districts and 3 bridge streets.
- **5.2 Escape Capacity**: Max flow 15 = min cut 15. No route with space is left.

## Timings (microseconds per run, average)

| Algorithm | V=250 | V=500 | V=1000 | V=2000 | V=4000 |
|---|---:|---:|---:|---:|---:|
| (edges) | E=975 | E=1985 | E=3973 | E=7981 | E=15979 |
| BFS | 116 | 244 | 487 | 1036 | 2195 |
| DFS | 271 | 491 | 1060 | 2195 | 5752 |
| Dijkstra (heap) | 644 | 1202 | 2908 | 5016 | 10807 |
| Bellman-Ford | 1070 | 4586 | 10092 | 38266 | 235233 |
| Kruskal + Union-Find | 484 | 1201 | 2716 | 4205 | 10433 |
| Prim (heap) | 381 | 978 | 1973 | 4165 | 9547 |
| Kahn topological sort | 97 | 174 | 321 | 739 | 1674 |
| Bipartite (BFS colouring) | 19 | 61 | 78 | 89 | 185 |
| Bridges / articulation | 359 | 701 | 1038 | 2098 | 4442 |
| Edmonds-Karp | 260 | 323 | 943 | 6789 | 8160 |

