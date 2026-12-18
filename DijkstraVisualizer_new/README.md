# Dijkstra Traffic Route Visualizer - Win32 GDI version

This version uses the native Windows **Win32 GDI** API and does not require WinBGIm
or `libbgi.a`.
The Dijkstra inspector, priority queue, recorded states, Step/Auto/Reset, and TXT/CSV
imports are retained. The four Ho Chi Minh City presets display OpenStreetMap tiles and
draw the selected route using road geometry from OSRM.

The interface uses a dark three-column dashboard: route controls and algorithm steps
on the left, a dark-styled interactive street map in the center, and Dijkstra's
distance table, min-heap, log, and result on the right. The District 1 preset uses the
sample route shown in the UI reference, from Ben Thanh to Bach Dang (3.2 km).

## Requirements

- Windows 10/11
- MSYS2 UCRT64 MinGW-w64 GCC (C++17)
- Internet connection for map tiles and road geometry

## Build (MinGW-w64)

Run `build.bat` from the project root. Alternatively, with MSYS2 UCRT64 GCC on PATH:

```bash
g++ -std=c++17 -O2 -static -mwindows src/main.cpp src/graphics_ui.cpp src/dijkstra.cpp src/map_data.cpp -o DijkstraVisualizer.exe -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32 -luser32 -lkernel32 -lwininet -lgdiplus
```

## Source layout

- `src/main.cpp`: Windows entry point.
- `src/graphics_ui.cpp` / `src/graphics_ui.h`: dashboard drawing, map interaction,
  import/export, and animation controls.
- `src/graph.h`: graph, node, edge, and algorithm-state types.
- `src/map_data.cpp` / `src/map_data.h`: the four named-city presets.
- `src/dijkstra.cpp` / `src/dijkstra.h`: shortest-path computation and recorded states.

## Run

```bash
DijkstraVisualizer.exe
```

The application opens the District 1 preset on startup. Choose another preset using the
banner buttons, then click **Run Algorithm** or **Auto** to inspect Dijkstra and display
its route on the real street map. Use the map's `+`, `-`, and center controls to navigate.

## Controls

- Top tabs: choose a preset. Moon: dark/light theme. Gear: import, save, legend,
  traffic colors, road costs, Auto speed, reload preset.
- Start / Target cards: pick a place from a list; the arrow button swaps them.
- ALGORITHM: run to completion or stop at the target. WEIGHT: distance or travel time.
- Add Place: click the map. Add Road: click two places, then confirm the length.
- Drag a place to move it, drag the map to pan, mouse wheel to zoom.
- Right-click a place (start, target, delete) or a road (traffic level, delete).
- Step / Auto / Reset, or click an item in Algorithm Steps to jump to it.
- Space: Auto; Left/Right: previous/next state; Ctrl+S: save; Ctrl+O: import;
  Esc: cancel the current tool, then exit.

Traffic levels are sample data: low 24, medium 16, high 9 km/h. Saved TXT files keep
the old format and add an optional `GEO` block (positions, names, traffic levels).
Map tiles and road shapes are downloaded in the background and cached in `data/`.
The interface code is in `src/graphics_ui.cpp`, `src/ui_draw.inc` and `src/ui_events.inc`.

Map backgrounds use the HOT style from OpenStreetMap France, darkened in the app to
match the dashboard palette, with visible OpenStreetMap/HOT attribution. Tiles are
cached in `data/tiles` for seven days to avoid unnecessary downloads. Route geometry is
requested from the public OSRM demo service when Dijkstra finishes. These services
require Internet access and are best-effort. The preset graph weights and named-place
coordinates are illustrative estimates, not measured travel distances or a complete
street-network graph. Colored non-route links visualize those estimated graph costs;
the app does not receive live traffic data. Travel time is estimated from the sample traffic levels.

## Import formats

The existing TXT format is retained: vertex count, one `x y` coordinate per vertex,
edge count, one `u v weight` per edge, then the start and target IDs. Vertex IDs are
zero-based.

CSV imports use one undirected edge per row with three columns: `from,to,weight`.
An optional header such as `from,to,weight` is accepted. Endpoints must be zero-based
integer IDs from 0 to 199; missing IDs become isolated places. The app assigns map
positions automatically, starts at ID 0, and targets the highest ID. For example:

```csv
from,to,weight
0,1,4
0,2,7
1,2,2
```

## Notes

- The graph is undirected and uses non-negative edge weights.
- Vertex positions are canvas coordinates, not GPS coordinates.
- Rendering and mouse/keyboard input use native Win32 GDI and Windows messages.
