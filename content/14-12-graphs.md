# Graphs

The city of Königsberg lay on both sides of a river, and in the river were two large islands. In the 18th century, seven bridges connected the four parts of the city. The people who went for walks there had a riddle: is there a way that crosses *every bridge exactly once*? Nobody had found one. But nobody could say why.

In 1736, the mathematician Leonhard Euler gave the answer. He did not try out any ways. He noticed that nearly everything on the map is unimportant: how long the bridges are, how large the islands, where the houses stand. All that counts is which part is connected to which one. So he thought of each part of the city only as a point, and of each bridge as a line between two points.

Then he argued like this: whoever comes to a part of the city over one bridge must leave it over another one. So the bridges of each part are used in pairs. Only the first and the last part of the walk may have one left over. So at most two parts may have an odd number of bridges. In Königsberg, *all four*, the two banks and the two islands, had an odd number: 5, 3, 3 and 3. So there is no such way.

```c file=bridges.c flags="-Wshadow -Wconversion"
#include <stdio.h>

enum { PARTS = 4, BRIDGES = 7 };

int main(void)
{
    /* 0: the large island, 1: north bank, 2: south bank, 3: the other island */
    const int bridges[BRIDGES][2] = {
        {0, 1}, {0, 1}, {0, 2}, {0, 2}, {0, 3}, {1, 3}, {2, 3},
    };
    int count[PARTS] = {0};
    int odd = 0;

    for (int i = 0; i < BRIDGES; i++) {
        count[bridges[i][0]]++;
        count[bridges[i][1]]++;
    }
    for (int p = 0; p < PARTS; p++) {
        printf("part %d: %d bridges\n", p, count[p]);
        odd += count[p] % 2;
    }
    printf("%d of them odd: %s\n", odd, odd > 2 ? "impossible" : "not excluded");
    return 0;
}
```

```output for=bridges.c
part 0: 5 bridges
part 1: 3 bridges
part 2: 3 bridges
part 3: 3 bridges
4 of them odd: impossible
```

This way of thinking founded a whole branch of mathematics. Points and lines between them are called a **graph** today. With it, one describes streets, computer networks, friendships, and which files must be compiled before which others.

::: goals
- Describe something as a graph, and store it
- Visit everything that can be reached, without walking in circles
- Find the shortest way with breadth-first search
- Find circles, and an order for things that depend on each other
:::

## Points and lines [Core]

A point in a graph is called a **node** (or *vertex*), and a line an **edge**. Two nodes with an edge between them are **neighbours**. There are two important distinctions:

- **Directed or not?** A street can be used in both directions. But "file A includes file B" holds only in one direction. In a **directed graph**, each edge has a beginning and an end.
- **With or without weights?** Sometimes, every edge has a number: the length of a road, the time of a flight.

A tree is a special graph, and so is a linked list. The difference: in a general graph, there can be several ways to the same place, and **circles**. If you simply follow the edges, you can walk round for ever. This will be the most important point of this chapter.

### How does one store a graph?

There are two usual ways. Take this small network of underground stations. (The trains run in both directions, although the picture shows arrows.)

```flow alt="Five stations. Zoo is connected with Castle and with Park. Castle is connected with Harbour. Park is connected with Market, and Market with Harbour."
Zoo -> Castle -> Harbour
Zoo -> Park -> Market -> Harbour
```

**As a table (adjacency matrix).** Each node gets a number. In row `i` and column `k`, there is a 1 if there is an edge from i to k:

| | 0 Zoo | 1 Castle | 2 Park | 3 Harbour | 4 Market |
|---|---|---|---|---|---|
| **0 Zoo** | 0 | 1 | 1 | 0 | 0 |
| **1 Castle** | 1 | 0 | 0 | 1 | 0 |
| **2 Park** | 1 | 0 | 0 | 0 | 1 |
| **3 Harbour** | 0 | 1 | 0 | 0 | 1 |
| **4 Market** | 0 | 0 | 1 | 1 | 0 |

**As a list of neighbours for each node (adjacency list).** Zoo: 1, 2. Castle: 0, 3. Park: 0, 4. Harbour: 1, 4. Market: 2, 3. In C, each of these lists can be a dynamic array or a linked list. In small examples, an array with a -1 at the end is enough.

| | Matrix | Lists |
|---|---|---|
| memory for n nodes and m edges | O(n²) | O(n + m) |
| "is there an edge from node i to node k?" | O(1) | walk through the list of i |
| "who are all the neighbours of node i?" | O(n) | only as many steps as there are neighbours |

For a few dozen nodes, take the matrix, because it is the simplest. For large networks, there is no way around the lists: a million people with 200 friends each are 200 million entries, but a matrix would have a million times a million.

## Breadth-first: in rings around the beginning [Core]

How many stops is it from the zoo to the harbour, at least? Throw a stone into a pond: the waves run outwards in rings. First they reach everything at distance 1, then everything at distance 2, and so on. **Breadth-first search** (BFS) works like this. Its tool is a queue:

1. Put the beginning into the queue, and mark it as *visited*.
2. Take the first node out of the queue. For each neighbour that is *not yet visited*: mark it, remember where you came from, and put it into the queue.
3. Repeat step 2 until the queue is empty.

```c file=stations.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

enum { STATIONS = 7, NOBODY = -1 };

static const char *const names[STATIONS] = {
    "Zoo", "Castle", "Park", "Harbour", "Market", "Airport", "Island",
};

static bool connected[STATIONS][STATIONS];

static void connect(int a, int b)
{
    connected[a][b] = true;
    connected[b][a] = true;
}

/* Fills came_from: the station before each one on a shortest way, or NOBODY. */
static void search_from(int start, int came_from[STATIONS], bool visited[STATIONS])
{
    int queue[STATIONS];                /* each station is put in at most once */
    int in = 0;
    int out = 0;

    for (int s = 0; s < STATIONS; s++) {
        visited[s] = false;
        came_from[s] = NOBODY;
    }
    visited[start] = true;
    queue[in++] = start;
    while (out < in) {
        int here = queue[out++];

        for (int next = 0; next < STATIONS; next++) {
            if (connected[here][next] && !visited[next]) {
                visited[next] = true;
                came_from[next] = here;
                queue[in++] = next;
            }
        }
    }
}

/* Prints the way in the right direction. Returns the number of stations on it. */
static int print_way(const int came_from[STATIONS], int to)
{
    int before = 0;

    if (came_from[to] != NOBODY) {
        before = print_way(came_from, came_from[to]);
        printf(" - ");
    }
    printf("%s", names[to]);
    return before + 1;
}

int main(void)
{
    int came_from[STATIONS];
    bool visited[STATIONS];

    connect(0, 1);
    connect(0, 2);
    connect(1, 3);
    connect(2, 4);
    connect(4, 3);
    connect(3, 5);
    search_from(0, came_from, visited);
    for (int s = 3; s < STATIONS; s++) {
        if (visited[s]) {
            int stations = print_way(came_from, s);

            printf(" (%d stops)\n", stations - 1);
        } else {
            printf("no way to %s\n", names[s]);
        }
    }
    return 0;
}
```

```output for=stations.c
Zoo - Castle - Harbour (2 stops)
Zoo - Park - Market (2 stops)
Zoo - Castle - Harbour - Airport (3 stops)
no way to Island
```

(The program has two more stations than the picture: the airport behind the harbour, and an island without any connection.) There are two ways from the zoo to the harbour: over the castle, and over the park and the market. The search has found the shorter one. This is no accident. The queue takes the stations out in the order of their distance. So whoever reaches a station first has come by a shortest way.

`came_from` says for each station from where it was reached. One follows this from the end back to the beginning. So the way comes out backwards, and the recursion turns it round.

Each node is put into the queue once, and each edge is looked at twice at most. So with lists, the search is O(n + m), and with a matrix O(n²).

::: mental-model Chalk marks in a labyrinth
You are in a labyrinth, and at every junction, you make a mark with chalk. If you come to a junction with a mark, you turn round, because you have been here before. Without the chalk, you would walk in circles.

With **breadth-first**, many people start at the same time, and at each junction, they divide. The first one to reach the exit has found the shortest way. With **depth-first**, you are alone: you follow one corridor to its end, go back to the last junction, and try the next one.

**Where this breaks down:** the program has nobody who really walks. It keeps a list of the junctions that still have to be examined, and jumps from one to the other.
:::

```quiz
Q: When must a node be marked as visited?
- [ ] when it is taken out of the queue :: Until then, several neighbours could have put it in as well. It would be in the queue several times.
- [x] when it is put into the queue :: Yes. So each one gets in only once.
- [ ] at the very end :: Then the search would never end if there is a circle.
why: As soon as somebody has found it, nobody else needs to report it.
```

## Depth-first: to the end, and back [Core]

**Depth-first search** (DFS) follows an edge, then an edge from there, and so on, until it cannot go on. Then it returns to the last junction. This is recursion, and the call stack remembers the way back:

```c file=islands.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

enum { PEOPLE = 8 };

/* Who knows whom? The lists end with -1. */
static const int friends[PEOPLE][4] = {
    {1, 2, -1}, {0, 2, -1}, {0, 1, -1}, {4, -1},
    {3, 5, -1}, {4, -1},    {-1},       {-1},
};

static int group[PEOPLE];               /* 0: not visited yet */

static void visit(int person, int number)
{
    if (group[person] != 0) {
        return;
    }
    group[person] = number;
    for (int i = 0; friends[person][i] >= 0; i++) {
        visit(friends[person][i], number);
    }
}

int main(void)
{
    int groups = 0;

    for (int p = 0; p < PEOPLE; p++) {
        if (group[p] == 0) {
            groups++;
            visit(p, groups);
        }
    }
    for (int p = 0; p < PEOPLE; p++) {
        printf("%d ", group[p]);
    }
    printf("-> %d groups\n", groups);
    return 0;
}
```

```output for=islands.c
1 1 1 2 2 2 3 4 -> 4 groups
```

Everybody who can be reached from person 0 belongs to group 1. Then the loop looks for the next one without a group, and begins again there. Such a group in which everybody is connected is called a **connected component**. In this way, one finds the parts of a network that have been cut off, or the areas of the same colour in a picture.

Depth-first does *not* find shortest ways. In return, it needs no queue, and it is good for questions about the structure: is it connected? Are there circles? In which order must something be done?

| | Breadth-first | Depth-first |
|---|---|---|
| tool | queue | stack, or recursion |
| finds | shortest ways (number of edges) | components, circles, orders |
| danger | the queue becomes large | the recursion becomes deep |

## Circles and orders [Core]

"The program needs the library, the library needs the driver, the driver needs the program." Such a circle of dependencies has no beginning, and nothing can be built. How does one find it?

With depth-first search and *three* states in place of two:

- **new**: not visited yet
- **open**: its visit has begun, but is not finished. So it lies on the way that we are just walking.
- **done**: it has been examined, with everything that can be reached from it.

If an edge leads to an *open* node, we have come back to our own way: a circle. If it leads to one that is done, this is harmless.

And there is something for free. A node becomes *done* only after everything it needs is done. So if one writes down the nodes at this moment, one gets a correct order for building. This is called **topological sorting**. You used it with CMake in [CMake: libraries and folders](11-08-cmake-libraries-and-folders.md).

```c file=order.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

enum { TARGETS = 5 };
enum state { NEW, OPEN, DONE };

static const char *const names[TARGETS] = {"app", "log", "control", "data", "tests"};

/* needs[a][b]: a needs b */
static bool needs[TARGETS][TARGETS] = {
    [0] = {[1] = true, [2] = true, [3] = true},     /* app: log, control, data */
    [3] = {[2] = true},                             /* data: control */
    [4] = {[3] = true},                             /* tests: data */
};

static enum state states[TARGETS];

/* Builds everything that t needs, and then t. false if there is a circle. */
static bool build(int t)
{
    if (states[t] == DONE) {
        return true;
    }
    if (states[t] == OPEN) {
        printf("circle at %s", names[t]);
        return false;
    }
    states[t] = OPEN;
    for (int other = 0; other < TARGETS; other++) {
        if (needs[t][other] && !build(other)) {
            printf(" <- %s", names[t]);
            return false;
        }
    }
    states[t] = DONE;
    printf("%s ", names[t]);
    return true;
}

static void build_all(void)
{
    for (int t = 0; t < TARGETS; t++) {
        states[t] = NEW;
    }
    for (int t = 0; t < TARGETS; t++) {
        if (!build(t)) {
            break;
        }
    }
    printf("\n");
}

int main(void)
{
    build_all();
    needs[2][0] = true;                 /* control suddenly needs app */
    build_all();
    return 0;
}
```

```output for=order.c
log control data app tests
log circle at app <- control <- app
```

In the first line, everything stands behind what it needs: `data` comes after `control`, and `app` after all three. In the second run, there is a circle. Read `<-` as "is needed by": `app` is needed by `control`, and `control` is needed by `app`.

This method is for *directed* graphs. If an edge can be used in both directions, one would come back to the open node from which one has just come, and this is no real circle. There, one has to ignore the edge over which one came.

This is a post-order, as you know it from trees: first the children, then the node. The only new thing is the mark, because in a graph, one can come to the same node by several ways.

::: in-firmware Clocks, voltages and screens
Graphs are hidden in many places in a device. Before a serial interface works, its clock must be running. The clock needs the oscillator, and the oscillator needs a voltage. This is a small directed graph, and the order of switching on is a topological order. Usually, somebody works it out once by hand, and writes it down as a fixed list. But Linux, and Zephyr, an operating system for small chips, calculate it from descriptions of the hardware.

The screens of a menu are a graph, too. A search from the start screen tells you which screens can never be reached. This is a good automatic test.
:::

## Mistakes everyone makes [Core]

::: mistake No marks
```c file=no-marks.c broken
#include <stdio.h>

static const int neighbours[3][3] = {{1, -1}, {0, 2, -1}, {1, -1}};
static int calls = 0;

static void visit(int node)
{
    calls++;
    for (int i = 0; neighbours[node][i] >= 0 && calls < 5000; i++) {
        visit(neighbours[node][i]);     /* BROKEN - do not copy */
    }
}

int main(void)
{
    visit(0);
    printf("%d visits\n", calls);
    return 0;
}
```

```output for=no-marks.c
5000 visits
```

**What you see:** three nodes, and 5000 visits. And it ends there only because this example has an emergency brake, `calls < 5000`. Without it, the stack would overflow.

**Why:** 0 goes to 1, and 1 goes back to 0. With an edge that can be used in both directions, one is already walking to and fro.

**How to avoid it:** the first thing in each visit is the question "have I been here before?".
:::

::: mistake Marking too late
If breadth-first search marks a node only when it is *taken out*, the same one gets into the queue several times.

**What you see:** the result is right in small tests. In a large graph, the queue overflows, because it was calculated for one entry per node.

**Why:** all neighbours at the same distance find it, and each puts it in.

**How to avoid it:** mark and put in belong together, in two neighbouring lines.
:::

Some shorter ones:

- **Forgetting the second direction.** For an undirected graph, `connect` has to enter both.
- **Forgetting separate parts.** A search from one node only finds what is connected to it. For "all", one needs a loop over all nodes.
- **Two states for finding circles.** With only "visited or not", every node that is reached by two ways looks like a circle.
- **Deep recursion.** A graph that is one long chain needs one frame for each node. For large graphs, use a stack of your own.

::: tip Draw the example, and number it
Before you program, draw a graph with 5 to 7 nodes, *with* a circle, with one separate node, and with two ways to the same place. Work it out by hand, and write down the order. This little graph is then your first test.
:::

::: wondering
**Does breadth-first also work with distances in kilometres?** Not directly. It counts edges. One long road counts as much as a short one. For weights, there is the method in the next section.

**Is there a method for the riddle of the bridges?** Yes. If everything is connected, and at most two nodes have an odd number of edges, one can build such a way step by step, with one look at each edge. But if one wants to visit every *node* exactly once, nobody knows a fast method. The two questions sound nearly the same, and are worlds apart.

**Which one should I take if I only want to visit everything?** The one that is easier for you. With recursion, depth-first has fewer lines.
:::

## Shortest ways with weights [Deeper]

If each edge has a length, one goes on with the node that has the *smallest distance from the beginning*, and not with the one that was found first. So the queue becomes a priority queue. This is **Dijkstra's algorithm**, from 1956. (Edsger Dijkstra said later that he had thought it out in twenty minutes in a café in Amsterdam, without paper.)

For small graphs, one does not even need a heap. One simply looks for the smallest one each time:

```c file=dijkstra.c flags="-Wshadow -Wconversion"
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

enum { TOWNS = 5 };

/* Kilometres, 0: no road */
static const int roads[TOWNS][TOWNS] = {
    {0, 4, 1, 0, 0},
    {4, 0, 2, 5, 0},
    {1, 2, 0, 8, 10},
    {0, 5, 8, 0, 2},
    {0, 0, 10, 2, 0},
};

int main(void)
{
    int distance[TOWNS];
    bool finished[TOWNS] = {false};

    for (int t = 0; t < TOWNS; t++) {
        distance[t] = INT_MAX;
    }
    distance[0] = 0;
    for (int round = 0; round < TOWNS; round++) {
        int here = -1;

        for (int t = 0; t < TOWNS; t++) {
            if (!finished[t] && (here < 0 || distance[t] < distance[here])) {
                here = t;
            }
        }
        if (distance[here] == INT_MAX) {
            break;                          /* the rest cannot be reached */
        }
        finished[here] = true;
        for (int t = 0; t < TOWNS; t++) {
            if (roads[here][t] > 0 && distance[here] + roads[here][t] < distance[t]) {
                distance[t] = distance[here] + roads[here][t];
            }
        }
    }
    for (int t = 0; t < TOWNS; t++) {
        printf("%d ", distance[t]);
    }
    printf("\n");
    return 0;
}
```

```output for=dijkstra.c
0 3 1 8 10
```

The direct road from 0 to 1 is 4 km long. But over town 2, it is only 1 + 2 = 3. The program first believes in the 4, and corrects it as soon as it has finished town 2.

A town that is finished never gets a better distance. Why? All other towns that are not finished yet are at least as far away. So a detour over one of them could only be longer. (This is only true if there are no negative weights.) Every navigation system works on this basis, with many tricks to save work.

## Fine points [Expert]

- Large graphs are often stored in two arrays: all neighbours of all nodes one after the other, and for each node the place where its neighbours begin (*compressed sparse row*). They end where those of the next node begin. This needs little memory and is good for the cache.
- With a binary heap, Dijkstra is O((n + m) · log n). If the goal is known and one can estimate the remaining distance, *A\** looks in the right direction first. Computer games use this.
- If one only wants to know whether two nodes are connected, and edges are added all the time, *union-find* is ideal. Each group is a tree in which every node only knows its parent. Two nodes are connected if one comes to the same root from both. With two small tricks, a question costs nearly O(1).
- `git log` shows a directed graph without circles: each commit points to its predecessors, and a merge to two of them. `git bisect` works on it.
- If one replaces the queue of a breadth-first search by a stack, the result is not exactly the same as with recursion: the neighbours are visited in the opposite order.

## Exercises [Core]

Save your answers in `my-work/14-12/`, and check them from there with
`python3 ../../tools/try.py 14-12 1`.

::: exercise 1 Predict, then exchange the tool
This program visits a small graph. At the beginning, node 0 is already in the queue: `waiting[0]` is 0, `in` is 1, and `visited[0]` is 1. In which order does it print the nodes?

```c file=ex1-start.c
#include <stdio.h>

static const int neighbours[6][4] = {
    {1, 2, -1}, {0, 3, -1}, {0, 4, 5, -1}, {1, -1}, {2, -1}, {2, -1},
};

int main(void)
{
    int waiting[6] = {0};
    int visited[6] = {1};
    int in = 1;
    int out = 0;

    while (out < in) {
        int here = waiting[out++];

        printf("%d ", here);
        for (int i = 0; neighbours[here][i] >= 0; i++) {
            int next = neighbours[here][i];

            if (!visited[next]) {
                visited[next] = 1;
                waiting[in++] = next;
            }
        }
    }
    printf("\n");
    return 0;
}
```

```output for=ex1-start.c predict
0 1 2 3 4 5
```

Now make a *stack* out of the queue: take out the newest one each time. Only the condition of the loop and one further line have to change. It should print `0 2 5 4 1 3 `. Save it as `ex1.c`.

::: hint
Draw the graph. 0 is at the top, below it 1 and 2, below 1 the 3, and below 2 the 4 and 5.
:::

::: hint
For a stack, `in` is enough: `while (in > 0)`, and `waiting[--in]`.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static const int neighbours[6][4] = {
    {1, 2, -1}, {0, 3, -1}, {0, 4, 5, -1}, {1, -1}, {2, -1}, {2, -1},
};

int main(void)
{
    int waiting[6] = {0};
    int visited[6] = {1};
    int in = 1;

    while (in > 0) {
        int here = waiting[--in];

        printf("%d ", here);
        for (int i = 0; neighbours[here][i] >= 0; i++) {
            int next = neighbours[here][i];

            if (!visited[next]) {
                visited[next] = 1;
                waiting[in++] = next;
            }
        }
    }
    printf("\n");
    return 0;
}
```

```output for=ex1.c
0 2 5 4 1 3
```

One changed tool, and the search goes into the depth in place of the breadth: first the whole side with the 2, and only then the 1.
:::
:::

::: exercise 2 How many islands?
A map consists of squares: water `.` and land `#`. Squares of land that touch each other at a side belong to the same island. Complete `sink`: it turns the land at this place, and all land that is connected to it, into water. The program then counts how often it had to do that. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>

enum { ROWS = 5, COLUMNS = 9 };

static char map[ROWS][COLUMNS + 1] = {
    "##..#....",
    "#...###..",
    "......#..",
    ".##......",
    ".##....#.",
};

static void sink(int row, int column)
{
    /* your code here */
    map[row][column] = '.';
}

int main(void)
{
    int islands = 0;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLUMNS; c++) {
            if (map[r][c] == '#') {
                islands++;
                sink(r, c);
            }
        }
    }
    printf("%d islands\n", islands);
    return 0;
}
```

It should print `4 islands`.

::: hint
Here, the map itself is the mark: what has become water is not visited again.
:::

::: hint
At the beginning of the function: outside of the map, or water? Then return. After that, call it for all four neighbours.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>

enum { ROWS = 5, COLUMNS = 9 };

static char map[ROWS][COLUMNS + 1] = {
    "##..#....",
    "#...###..",
    "......#..",
    ".##......",
    ".##....#.",
};

static void sink(int row, int column)
{
    if (row < 0 || row >= ROWS || column < 0 || column >= COLUMNS
        || map[row][column] != '#') {
        return;
    }
    map[row][column] = '.';
    sink(row - 1, column);
    sink(row + 1, column);
    sink(row, column - 1);
    sink(row, column + 1);
}

int main(void)
{
    int islands = 0;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLUMNS; c++) {
            if (map[r][c] == '#') {
                islands++;
                sink(r, c);
            }
        }
    }
    printf("%d islands\n", islands);
    return 0;
}
```

```output for=ex2.c
4 islands
```

Nobody has stored any edges. They follow from the position. Many graphs exist only in this way, as a rule for finding the neighbours. The paint bucket in a drawing program works just like `sink`.
:::
:::

::: exercise 3 The circle that is none
This program reports a circle, although there is none: 0 needs 1 and 2, and both need 3. Repair it, so that it finds real circles, but not this case. It should print `no circle` and `circle`. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { NODES = 4 };

static bool edge[NODES][NODES];
static bool visited[NODES];

static bool has_circle(int node)
{
    if (visited[node]) {
        return true;
    }
    visited[node] = true;
    for (int next = 0; next < NODES; next++) {
        if (edge[node][next] && has_circle(next)) {
            return true;
        }
    }
    return false;
}

static void test(void)
{
    bool found = false;

    memset(visited, 0, sizeof visited);
    for (int n = 0; n < NODES && !found; n++) {
        if (!visited[n]) {
            found = has_circle(n);
        }
    }
    printf("%s\n", found ? "circle" : "no circle");
}

int main(void)
{
    edge[0][1] = true;
    edge[0][2] = true;
    edge[1][3] = true;
    edge[2][3] = true;
    test();
    edge[3][0] = true;
    test();
    return 0;
}
```

::: hint
Two states are not enough. When is it harmless to come to a node again?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

enum { NODES = 4 };
enum state { NEW, OPEN, DONE };

static bool edge[NODES][NODES];
static enum state states[NODES];

static bool has_circle(int node)
{
    if (states[node] == DONE) {
        return false;
    }
    if (states[node] == OPEN) {
        return true;
    }
    states[node] = OPEN;
    for (int next = 0; next < NODES; next++) {
        if (edge[node][next] && has_circle(next)) {
            return true;
        }
    }
    states[node] = DONE;
    return false;
}

static void test(void)
{
    bool found = false;

    for (int n = 0; n < NODES; n++) {
        states[n] = NEW;
    }
    for (int n = 0; n < NODES && !found; n++) {
        found = has_circle(n);
    }
    printf("%s\n", found ? "circle" : "no circle");
}

int main(void)
{
    edge[0][1] = true;
    edge[0][2] = true;
    edge[1][3] = true;
    edge[2][3] = true;
    test();
    edge[3][0] = true;
    test();
    return 0;
}
```

```output for=ex3.c
no circle
circle
```

Node 3 is reached twice, first over 1, and then over 2. At the second time, it is already done, so everything is in order. Only a node that is still *open* closes a circle.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, which finds the way out of a labyrinth. The input is a map with at most 20 rows and 40 columns, all rows of the same length: `#` is a wall, `.` is free, `S` the start and `E` the exit. One can go up, down, left and right. The program marks a shortest way with `o` (`S` and `E` stay as they are), prints the map, and then the number of steps from `S` to `E`. If there is no way, it prints only `no way`. For the input

```
#######
#S.#.E#
#.....#
#.###.#
#######
```

it prints

```
#######
#S.#.E#
#ooooo#
#.###.#
#######
6 steps
```

There can be several shortest ways. So that everybody finds the same one: at each field, look at the neighbours in the order down, right, up, left.

::: hint
Breadth-first search. A field is a node with the number `row * 40 + column`, or a structure with two numbers. For each one, store from which it was reached.
:::

::: hint
At the end, follow the way back from `E`, count, and mark every field between them.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="#######\n#S.#.E#\n#.....#\n#.###.#\n#######\n"
#include <stdio.h>
#include <string.h>

enum { ROWS = 20, COLUMNS = 40, FIELDS = ROWS * COLUMNS, UNKNOWN = -1 };

static char map[ROWS][COLUMNS + 2];     /* with '\n' and '\0' */
static int came_from[FIELDS];
static int queue[FIELDS];

/* Fills came_from until the exit is found. */
static void search(int start, int rows, int columns)
{
    static const int steps[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    int in = 0;
    int out = 0;

    came_from[start] = start;
    queue[in++] = start;
    while (out < in) {
        int here = queue[out++];

        for (int s = 0; s < 4; s++) {
            int r = here / COLUMNS + steps[s][0];
            int c = here % COLUMNS + steps[s][1];

            if (r < 0 || r >= rows || c < 0 || c >= columns
                || map[r][c] == '#' || came_from[r * COLUMNS + c] != UNKNOWN) {
                continue;
            }
            came_from[r * COLUMNS + c] = here;
            queue[in++] = r * COLUMNS + c;
        }
    }
}

int main(void)
{
    int rows = 0;
    int start = UNKNOWN;
    int end = UNKNOWN;

    while (rows < ROWS && fgets(map[rows], sizeof map[rows], stdin) != NULL) {
        map[rows][strcspn(map[rows], "\n")] = '\0';
        for (int c = 0; map[rows][c] != '\0'; c++) {
            if (map[rows][c] == 'S') {
                start = rows * COLUMNS + c;
            } else if (map[rows][c] == 'E') {
                end = rows * COLUMNS + c;
            }
        }
        rows++;
    }
    for (int f = 0; f < FIELDS; f++) {
        came_from[f] = UNKNOWN;
    }
    if (start != UNKNOWN && end != UNKNOWN) {
        search(start, rows, (int)strlen(map[0]));
    }
    if (end == UNKNOWN || came_from[end] == UNKNOWN) {
        printf("no way\n");
        return 0;
    }

    int length = 1;

    for (int f = came_from[end]; f != start; f = came_from[f]) {
        map[f / COLUMNS][f % COLUMNS] = 'o';
        length++;
    }
    for (int r = 0; r < rows; r++) {
        printf("%s\n", map[r]);
    }
    printf("%d steps\n", length);
    return 0;
}
```

```output for=ex4.c
#######
#S.#.E#
#.....#
#.###.#
#######
#######
#S.#.E#
#ooooo#
#.###.#
#######
6 steps
```

```output for=ex4.c input="S#E\n...\n"
S#E
...
S#E
ooo
4 steps
```

```output for=ex4.c input="S#E\n"
S#E
no way
```

`came_from` has two tasks here: it remembers the way, and it is the mark. The start points to itself, so that it counts as visited.
:::
:::

::: challenge 5 What has to be done first?
Write `ex5.c`. Each line of the input has the form `A: B C ...`, and means that A needs B, C and so on. (There can also be nothing behind the colon.) A name has at most 15 characters, there are at most 50 different names, and a line has at most 198 characters. Print one possible order, one name per line, so that everything comes after what it needs. If there is a circle, print only `circle: ` and the names on it, in the direction "needs", with ` -> ` between them, beginning and ending with the same name.

So that everybody gets the same result: go through the names in the order in which they appear for the first time in the input, and through the needs of a name in the order of its line. For the input

```
cake: dough cream
dough: flour eggs
cream: milk
eggs:
```

it prints `flour`, `eggs`, `dough`, `milk`, `cream`, `cake`, one below the other. For `a: b`, `b: c`, `c: b`, it prints `circle: b -> c -> b`.

::: hint
Take the program `order.c` as a model. Give each name a number in the order of appearance. A structure for each name can contain an array with the numbers of what it needs.
:::

::: hint
For the circle: keep the current way in an array, as a stack. If you come to an open node, the circle begins where this node stands in the array.
:::

::: hint
Store the order in an array as well, and print it only when it is certain that there is no circle.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="cake: dough cream\ndough: flour eggs\ncream: milk\neggs:\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { NAMES = 50, NEEDS = 200 };
enum state { NEW, OPEN, DONE };

struct thing {
    char name[16];
    enum state state;
    int needs[NEEDS];
    int need_count;
};

static struct thing things[NAMES];
static int thing_count = 0;
static int way[NAMES];                  /* the open ones, from the beginning */
static int way_length = 0;
static int order[NAMES];
static int order_length = 0;

/* The number of the name, a new one if necessary, or -1 if there is no room. */
static int number_of(const char *name)
{
    for (int i = 0; i < thing_count; i++) {
        if (strcmp(things[i].name, name) == 0) {
            return i;
        }
    }
    if (thing_count == NAMES || strlen(name) >= sizeof things[0].name) {
        return -1;
    }
    strcpy(things[thing_count].name, name);
    return thing_count++;
}

static void print_circle(int again)
{
    int i = 0;

    while (way[i] != again) {
        i++;
    }
    printf("circle: ");
    for (; i < way_length; i++) {
        printf("%s -> ", things[way[i]].name);
    }
    printf("%s\n", things[again].name);
}

/* false if there is a circle, which is then already printed */
static bool visit(int t)
{
    if (things[t].state == DONE) {
        return true;
    }
    if (things[t].state == OPEN) {
        print_circle(t);
        return false;
    }
    things[t].state = OPEN;
    way[way_length++] = t;
    for (int i = 0; i < things[t].need_count; i++) {
        if (!visit(things[t].needs[i])) {
            return false;
        }
    }
    way_length--;
    things[t].state = DONE;
    order[order_length++] = t;
    return true;
}

static bool read_line(char *line)
{
    const char *name = strtok(line, ": \n");
    int t = name != NULL ? number_of(name) : -1;

    if (name == NULL) {
        return true;                    /* an empty line */
    }
    if (t < 0) {
        return false;
    }
    while ((name = strtok(NULL, ": \n")) != NULL) {
        int need = number_of(name);

        if (need < 0 || things[t].need_count == NEEDS) {
            return false;
        }
        things[t].needs[things[t].need_count++] = need;
    }
    return true;
}

int main(void)
{
    char line[200] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (!read_line(line)) {
            printf("too much\n");
            return 1;
        }
    }
    for (int t = 0; t < thing_count; t++) {
        if (!visit(t)) {
            return 0;
        }
    }
    for (int i = 0; i < order_length; i++) {
        printf("%s\n", things[order[i]].name);
    }
    return 0;
}
```

```output for=ex5.c
cake: dough cream
dough: flour eggs
cream: milk
eggs:
flour
eggs
dough
milk
cream
cake
```

```output for=ex5.c input="a: b\nb: c\nc: b\n"
a: b
b: c
c: b
circle: b -> c -> b
```

This is the heart of `make`. It reads just such lines, and builds in this order. Its message for a circle is `Circular b <- c dependency dropped.`
:::
:::

## Quiz [Core]

```quiz
Q: What distinguishes a general graph from a tree?
- [ ] A graph has more nodes :: A tree can have any number of nodes, too.
- [x] There may be circles, and several ways to the same node :: Yes. That is why one needs marks.
- [ ] A graph is always directed :: Both kinds exist.
why: In a tree, there is exactly one way from the root to each node.

Q: You want to know with how few changes of train one gets from A to B. What do you take?
- [x] breadth-first search :: Yes. It finds the way with the fewest edges.
- [ ] depth-first search :: It finds *some* way, and this can be long.
- [ ] sorting by distance :: The distance is what one wants to find out.
why: The rings around the beginning grow by one edge each time.

Q: Which tool makes a depth-first search out of a breadth-first search?
- [ ] a hash table in place of the array :: This changes only how the marks are stored.
- [x] a stack in place of the queue :: Yes. Then the newest one is examined first.
- [ ] a second array of marks :: One is enough.
why: The order of the waiting nodes decides the way of the search.

Q: A network has a million nodes with about five neighbours each. How do you store it?
- [ ] as a matrix, because it is simple :: This would be a million times a million entries.
- [x] as lists of neighbours :: Yes. About five million entries.
- [ ] as a search tree :: A tree cannot represent circles.
why: A matrix is good for few nodes, or if nearly all are connected.

Q: While looking for circles, an edge leads to a node that is already *done*. What does this mean?
- [ ] a circle :: This would be so if it were still *open*.
- [x] nothing special :: Yes. One has come to it by a second way, and everything behind it has been examined.
- [ ] a mistake in the data :: Several ways to the same node are quite normal.
why: Only whoever comes back to the current way has walked in a circle.
```

## Summary [Core]

::: summary
- A graph consists of nodes and edges. What counts is only who is connected with whom.
- Store it as a matrix (few nodes) or as lists of neighbours (many nodes).
- Always mark what has been visited, at the moment at which it is found.
- Breadth-first with a queue finds the shortest ways. Depth-first with a stack or recursion finds components, circles and orders.
- With three states, one finds circles. The order in which the nodes are done is a topological order.

| To do this | Write this |
|---|---|
| mark and put in | `visited[next] = true; came_from[next] = here; queue[in++] = next;` |
| the way | follow `came_from` back from the end |
| visit everything | a loop over all nodes that are not marked yet |
| find a circle | an edge to a node that is *open* |
| order of building | write down each node when it becomes *done* |
| shortest way with lengths | always go on with the node that has the smallest distance |
:::

You have now met all the important ways of storing: arrays, lists, stacks, queues, rings, tables, trees, heaps and graphs. In the wrap-up, the ring buffer moves into your thermostat, this time as a proper module.
