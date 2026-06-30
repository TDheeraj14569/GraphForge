# GraphForge

GraphForge is a lightweight graph database engine built from scratch in C++.

Author: Thota Dheerajeswar (24CS10073)

## Why I Built This

I wanted one project that tied together the graph theory and data structures
parts of my coursework with the database ideas I was learning on the side. A
graph database is a good fit for that: it needs adjacency lists, indexing,
traversals, a query language, persistence, and a lot of small error-handling
decisions that become obvious only once the program is actually run.

It is intentionally small. There are no transactions, no optimizer, and no
concurrency layer. The point was to build the core mechanics by hand and be
able to explain every file.

## Features

- Directed labeled property graph
- Nodes and edges with string, integer, double, and boolean properties
- Cypher-inspired GQL query language
- Hand-written lexer and recursive-descent parser
- CREATE, MATCH, RETURN, WHERE, SET, DELETE, SHOW, SAVE, LOAD, CLEAR
- Relationship pattern matching with bound variables
- BFS, DFS, Dijkstra shortest path, and PageRank
- Binary `.graphforge` persistence format
- Hand-rolled test runner with deterministic tests
- Makefile-only build, no external runtime dependencies

## Architecture

```text
main.cpp
  |
  v
query/
  lexer -> parser -> executor
                    |
                    v
core/
  property, node, edge, graph
                    |
        +-----------+-----------+
        v                       v
algo/                       storage/
BFS, DFS, Dijkstra,         binary serializer
PageRank
```

The executor is the bridge. It turns parsed statements into graph operations,
algorithm calls, table output, or storage calls.

## Build

```sh
make
make test
make debug
make examples
```

The executable is written to:

```text
bin/graphforge
```

Run the interactive shell:

```sh
./bin/graphforge
```

Run a script:

```sh
./bin/graphforge examples/social_network.gql
```

## Usage Examples

Create and query people:

```text
graphforge> MATCH (n:Person) WHERE n.age > 24 RETURN n.name, n.age
+--------+-------+
| n.name | n.age |
+--------+-------+
| Alice  | 25    |
| Bob    | 28    |
| Diana  | 27    |
+--------+-------+
3 rows
```

Match a relationship:

```text
graphforge> MATCH (a:Person)-[:FOLLOWS]->(b:Person) WHERE a.name = "Alice" RETURN b.name
+---------+
| b.name  |
+---------+
| Bob     |
| Charlie |
+---------+
2 rows
```

Run a shortest path query with a named weight property:

```text
graphforge> SHORTEST_PATH FROM (a:City {name: "Kharagpur"}) TO (b:City {name: "Bangalore"}) WEIGHT distance
+-------------------------------------+----------+
| path                                | distance |
+-------------------------------------+----------+
| Kharagpur -> Hyderabad -> Bangalore | 1770     |
+-------------------------------------+----------+
1 row
```

Save, clear, and load:

```text
graphforge> SAVE "data/social.graphforge"
saved graph to data/social.graphforge

graphforge> CLEAR
graph cleared

graphforge> LOAD "data/social.graphforge"
loaded graph from data/social.graphforge
```

## Query Language Reference

| Statement | Example |
| --- | --- |
| Create node | `CREATE (n:Person {name: "Alice", age: 25})` |
| Create edge | `MATCH (a:Person {name: "Alice"}), (b:Person {name: "Bob"}) CREATE (a)-[:FOLLOWS]->(b)` |
| Match nodes | `MATCH (n:Person) RETURN n.name, n.age` |
| Match relationships | `MATCH (a:Person)-[:FOLLOWS]->(b:Person) RETURN a.name, b.name` |
| Filter | `MATCH (n:Person) WHERE n.age > 20 RETURN n.name` |
| Update | `MATCH (n:Person {name: "Alice"}) SET n.city = "Kharagpur"` |
| Delete node | `MATCH (n:Person {name: "Alice"}) DELETE n` |
| Delete edge | `MATCH (a)-[r:FOLLOWS]->(b) WHERE a.name = "Alice" DELETE r` |
| BFS | `BFS FROM (n:Person {name: "Alice"}) MAX_DEPTH 3` |
| DFS | `DFS FROM (n:Person {name: "Alice"}) MAX_DEPTH 5` |
| Shortest path | `SHORTEST_PATH FROM (a:City {name: "A"}) TO (b:City {name: "B"}) WEIGHT distance` |
| PageRank | `PAGERANK ITERATIONS 20 DAMPING 0.85` |
| Storage | `SAVE "data/sample.graphforge"` |
| Storage | `LOAD "data/sample.graphforge"` |
| Utility | `SHOW NODES`, `SHOW EDGES`, `SHOW STATS`, `CLEAR`, `HELP`, `EXIT` |

## Graph Algorithms

| Algorithm | What it returns | Time complexity |
| --- | --- | --- |
| BFS | node id, label, identifying value, depth | `O(V + E)` |
| DFS | node id, label, discovery time, finish time | `O(V + E)` |
| Dijkstra | shortest node sequence and distance | `O((V + E) log V)` |
| PageRank | ranked nodes by score | `O(iterations * (V + E))` |

BFS and DFS sort outgoing edge ids before visiting neighbors. That is a small
extra cost, but it keeps test output deterministic across machines.

Dijkstra treats missing weight properties as `1.0` and rejects negative
weights. When two equal-cost paths exist, the tie is broken by the
lexicographically smaller node-id sequence. The test graph locks that down:
`A -> B -> E -> D` wins over `A -> E -> D` even though both cost 4.

PageRank redistributes dangling-node rank mass each iteration. Without that,
the total rank quietly leaks below 1.0, which is exactly the sort of bug that
looks fine in a small printout and fails later.

## Storage Format

GraphForge writes a compact binary file with the `.graphforge` extension:

```text
magic bytes: GFDB
version: uint32
next_node_id: uint64
next_edge_id: uint64
node_count: uint64
edge_count: uint64
nodes: id, label, properties
edges: id, source, target, type, properties
```

Indexes are not stored. On load, adjacency lists and the label index are
rebuilt from the node and edge records. That keeps the file format simpler and
avoids saving duplicate derived state.

The `next_node_id` and `next_edge_id` counters are stored because otherwise a
CREATE after LOAD could reuse an existing id. There is a test for that.

## Testing

Run:

```sh
make test
```

The test binary is:

```text
bin/graphforge_tests
```

The suite covers graph mutation, the label index, adjacency maintenance,
lexer errors, parser errors, executor behavior, storage roundtrips, corrupted
files, deterministic traversals, Dijkstra edge cases, and PageRank dangling
nodes.

Current local run:

```text
55/55 tests passed
```

## Project Structure

```text
graphforge/
|-- .gitignore
|-- LICENSE
|-- Makefile
|-- README.md
|-- src/
|   |-- main.cpp
|   |-- core/
|   |   |-- property.hpp
|   |   |-- node.hpp
|   |   |-- edge.hpp
|   |   |-- graph.hpp
|   |   `-- graph.cpp
|   |-- storage/
|   |   |-- serializer.hpp
|   |   |-- storage_engine.hpp
|   |   `-- storage_engine.cpp
|   |-- query/
|   |   |-- token.hpp
|   |   |-- lexer.hpp
|   |   |-- lexer.cpp
|   |   |-- ast.hpp
|   |   |-- parser.hpp
|   |   |-- parser.cpp
|   |   |-- executor.hpp
|   |   `-- executor.cpp
|   |-- algo/
|   |   |-- traversal.hpp
|   |   |-- traversal.cpp
|   |   |-- pathfinding.hpp
|   |   |-- pathfinding.cpp
|   |   |-- ranking.hpp
|   |   `-- ranking.cpp
|   `-- utils/
|       |-- result.hpp
|       |-- table_printer.hpp
|       `-- timer.hpp
|-- tests/
|   |-- test_graph.cpp
|   |-- test_lexer.cpp
|   |-- test_parser.cpp
|   |-- test_executor.cpp
|   |-- test_storage.cpp
|   |-- test_algorithms.cpp
|   `-- run_tests.cpp
|-- examples/
|   |-- social_network.gql
|   |-- movie_database.gql
|   `-- road_network.gql
`-- data/
    `-- .gitkeep
```

## Design Decisions

The graph uses adjacency lists because most practical property graphs are
sparse. An adjacency matrix would make neighbor checks simple, but it wastes a
lot of memory as soon as the graph has many nodes and not many edges.

Node lookup and edge lookup use `unordered_map` by id. Simple `MATCH
(n:Person)` queries use `label_index`, so they do not scan every node just to
find a label. Property filtering is still a linear pass over the candidates;
fine for this project, but a real database would add property indexes.

The parser is recursive descent because the grammar is deliberately small. A
parser generator would be more machinery than this needs, and writing it by
hand made error messages easier to keep plain.

The binary storage format is hand-written to keep the data layout visible.
JSON would have been easier to inspect, but this version shows length-prefixed
strings, type tags, and id counters directly.

## Limitations And Future Work

- No transactions
- No concurrent access
- No query optimizer
- No property indexes yet
- No nested subqueries
- Query results are not paginated
- Ctrl+C handling is minimal; the REPL exits cleanly on normal EOF or EXIT,
  but it does not install a custom signal handler

TODO: add property indexes for common filters like `n.name = "Alice"`.

TODO: add a small `EXPLAIN` command that shows whether a query uses the label
index or scans candidates.

## Resume Bullets

- Built a graph database engine from scratch in C++17 with no external
  runtime dependencies.
- Designed a Cypher-inspired query language with a hand-written lexer,
  recursive-descent parser, and execution engine.
- Implemented BFS, DFS, Dijkstra shortest path, and PageRank on a custom
  directed property graph.
- Built a binary persistence layer with typed properties and id continuity
  across save/load roundtrips.
- Wrote 55 deterministic unit and integration tests with a custom test runner.

