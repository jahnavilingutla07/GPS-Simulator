# Mini GPS Simulator

A small C++ route planner that finds the shortest path across a grid map with the **A\*** search algorithm and then animates a vehicle driving along it, much like a GPS navigation system. It reports the route's distance and an estimated travel time (ETA).

The project has two versions:

| Version | File | What it does |
|---|---|---|
| Console | `MiniGpsSimulator/MiniGpsSimulator.cpp` | Interactive: you set the grid size, obstacles, start, end, cell length and speed. It prints the route and plays it back as an animation in the terminal. |
| Graphical (SFML) | `MiniGpsSimulator/MiniGpsSimulator_SFML.cpp` | Opens a window that draws a random map and the route, then moves a "car" along the route. |

## Features

- **A\* pathfinding** with 8-direction movement (straight steps cost 1, diagonal steps cost √2) and a Euclidean-distance heuristic
- **Obstacle modes:** none, random (with a density you choose) or manual (you enter coordinates)
- **Real-world units:** each cell has a length in meters, so the route length is shown in meters and kilometers
- **ETA:** the travel time is worked out from a speed you enter in km/h
- **Live simulation:** a step-by-step animation that shows the distance covered, the distance left and the time left
- **Graphical view (SFML):** a colored grid, the route drawn as a line and an animated vehicle

## How it works

1. The map is a 2D grid. Each cell is either free (`0`) or blocked (`1`).
2. A\* explores cells in order of `f = g + h`:
   - `g` is the cost of the path from the start to this cell
   - `h` is the straight-line (Euclidean) distance from this cell to the destination
3. When it reaches the destination, it follows the parent links back to the start to rebuild the route.
4. The route is shown and then animated one cell at a time.

The Euclidean heuristic never overestimates the true cost on an 8-direction grid, so A\* always finds the shortest route.

## Project structure

```
MiniGpsSimulator/
├── MiniGpsSimulator.sln              # Visual Studio solution
├── README.md
└── MiniGpsSimulator/
    ├── MiniGpsSimulator.cpp          # Console version
    ├── MiniGpsSimulator_SFML.cpp     # Graphical (SFML) version
    ├── MiniGpsSimulator.vcxproj
    └── MiniGpsSimulator.vcxproj.filters
```

## Requirements

- A C++17 compiler (MSVC / Visual Studio 2022, g++ or clang++)
- **Console version:** no other libraries. It clears the screen with `system("cls")`, so the animation is designed for Windows. On Linux or macOS, change it to `system("clear")`.
- **SFML version:** [SFML](https://www.sfml-dev.org/). The code uses the **SFML 2.x** API (`sf::Event` with `pollEvent(event)`, `sf::VideoMode(width, height)`, `sf::LineStrip`), so use SFML 2.6. SFML 3 changed these APIs, and the code needs updating before it will build against SFML 3.

## Building and running

### Visual Studio (Windows)

1. Open `MiniGpsSimulator.sln`.
2. The project builds **`MiniGpsSimulator_SFML.cpp`** by default. Point it at your SFML installation:
   - *C/C++ → General → Additional Include Directories* → `<SFML>\include`
   - *Linker → General → Additional Library Directories* → `<SFML>\lib`
   - *Linker → Input → Additional Dependencies* → `sfml-graphics.lib; sfml-window.lib; sfml-system.lib` (use the `-d` versions, such as `sfml-graphics-d.lib`, for Debug builds)
3. Copy the SFML `.dll` files from `<SFML>\bin` into the folder that holds the built `.exe`.
4. Build and run (**Ctrl+F5**).

To run the **console version** in Visual Studio instead, take `MiniGpsSimulator_SFML.cpp` out of the build and add `MiniGpsSimulator.cpp` to the project. Only one file with a `main()` function can be in the build at a time.

### Command line

Console version:

```bash
g++ -std=c++17 -O2 MiniGpsSimulator/MiniGpsSimulator.cpp -o gps
./gps
```

SFML version (with SFML 2.6 installed):

```bash
g++ -std=c++17 -O2 MiniGpsSimulator/MiniGpsSimulator_SFML.cpp -o gps_sfml \
    -lsfml-graphics -lsfml-window -lsfml-system
./gps_sfml
```

## Using the console version

The program asks a series of questions. Press **Enter** at any prompt to accept the default.

| Prompt | Default |
|---|---|
| Grid size (`rows cols`) | `15 30` |
| Obstacle mode: `0` none, `1` random, `2` manual | `1` (random) |
| Obstacle density (%) | `20` |
| Start cell (`row col`) | `0 0` |
| End cell (`row col`) | bottom-right corner |
| Cell length (meters) | `10` |
| Speed (km/h) | `15` |
| Run the live simulation? | `y` |
| Step delay (ms) | `300` |

Random obstacles use a fixed seed, so the same settings always produce the same map.

### Map legend

```
S  start          E  destination
#  obstacle       *  route
O  current vehicle position
.  free cell
```

### Example output (your numbers depend on the map and settings)

```
=== Path found ===
Path length (meters): 381.42
Path length (km): 0.381
Estimated travel time at 15 km/h: 1m 32s
```

## Using the SFML version

The window shows a 20 × 30 grid with about 20% of the cells blocked at random:

- 🟩 **Green:** start (top-left)
- 🟥 **Red:** destination (bottom-right)
- ⬛ **Dark gray:** obstacles
- 🔵 **Blue line:** the route A\* found
- 🟣 **Magenta circle:** the vehicle, which moves one cell every 0.2 seconds

Close the window to quit.

## Ideas for future work

- Let the user place obstacles and pick start and end points with the mouse in the SFML window
- Give cells different costs, for example to model traffic or terrain
- Compare A\* with Dijkstra's algorithm and breadth-first search side by side
- Load maps from a file
- Update the graphical version to SFML 3
