# Dijkstra Traffic Route Visualizer - Win32 GDI version

This version uses the native Windows **Win32 GDI** API and does not require WinBGIm
or `libbgi.a`.
The Dijkstra algorithm, priority queue, graph model, recorded states, Step/Auto/Reset, and
`data/graph.txt` persistence are retained.

## Requirements

- Windows 10/11
- MSYS2 UCRT64 MinGW-w64 GCC (C++17)

## Build (MinGW-w64)

Run `build.bat` from the project root. Alternatively, with MSYS2 UCRT64 GCC on PATH:

```bash
g++ -std=c++17 -O2 -mwindows src/main.cpp -o DijkstraVisualizer.exe -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32 -luser32 -lkernel32
```

## Run

```bash
DijkstraVisualizer.exe
```

The application automatically loads `data/graph.txt` on startup. The included sample
graph lets you immediately run Dijkstra between start vertex `0` and target vertex `6`.

## Controls

- Add vertex: click the toolbar button, then click the canvas.
- Add edge: click Add edge, select two vertices, enter a non-negative weight, press Enter.
- Set start / Set target: select the button and click a vertex.
- Delete: click a vertex or click near an edge.
- Select: click and drag a vertex.
- Run, Step, Auto, Reset: execute and inspect Dijkstra.
- Save / Load: save or load `data/graph.txt`.
- Space: toggle Auto; Left/Right arrows: previous/next recorded step; Esc: exit.

## Notes

- The graph is undirected and uses non-negative edge weights.
- Vertex positions are canvas coordinates, not GPS coordinates.
- Rendering and mouse/keyboard input use native Win32 GDI and Windows messages.
