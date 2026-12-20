@echo off
set CXX=C:\msys64\ucrt64\bin\g++.exe
set "PATH=C:\msys64\ucrt64\bin;C:\msys64\usr\bin;%PATH%"
if exist "%CXX%" (
  "%CXX%" -std=c++17 -O2 -static -mwindows src\main.cpp src\graphics_ui.cpp src\dijkstra.cpp src\map_data.cpp src\graph_io.cpp -o DijkstraVisualizer.exe -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32 -luser32 -lkernel32 -lwininet -lgdiplus
) else (
  g++ -std=c++17 -O2 -static -mwindows src\main.cpp src\graphics_ui.cpp src\dijkstra.cpp src\map_data.cpp src\graph_io.cpp -o DijkstraVisualizer.exe -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32 -luser32 -lkernel32 -lwininet -lgdiplus
)
if errorlevel 1 (
  echo Build failed. Check the MSYS2 UCRT64 compiler installation.
  pause
  exit /b 1
)
echo Build successful.
pause
