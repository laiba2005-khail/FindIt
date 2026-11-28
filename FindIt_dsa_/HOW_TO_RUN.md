# How to run FindIt (Dev-C++ first)

FindIt is now **four pairs of files** in the `src` folder (4 headers + 4 sources):

| File pair | Contains |
|---|---|
| `DataStructures.h/.cpp` | records (Item, Claim...), string/date helpers, manual linked list, queue, stack, BST, heap, sorting, searching, benchmark |
| `CampusGraph.h/.cpp` | campus graph (adjacency list), BFS, DFS, Dijkstra, observer hooks for the visualiser |
| `Services.h/.cpp` | matching engine, file saving/loading, all business rules (claims, undo, statistics, consistency) |
| `Application.h/.cpp` | console input helpers, ASCII graph visualiser, all menus, Algorithm Lab and `main()` |

Only basic headers are used: `iostream`, `fstream`, `string`, `cstdlib`, `cstdio`, `cstring`, `cctype`, `ctime` (plus `windows.h` for `Sleep()` on Windows). Everything uses `using namespace std;`.

## A. Dev-C++ (5.11 or newer with TDM-GCC)
1. Unzip the project. Keep the folders `src`, `data`, `sample_data` together.
2. **Easiest:** open `FindIt.dev` (File > Open Project). If Dev-C++ does not open it, do steps 3-5 instead.
3. **File > New > Project > Console Application > C++ Project**, name it `FindIt`, save it in the unzipped folder. Remove the generated `main.cpp` (right-click > Remove file).
4. Right-click the project > **Add to Project** and select all 8 files in `src` (4 `.cpp` and 4 `.h`).
5. **Tools > Compiler Options > Settings > Code Generation > Language standard (-std)** -> **ISO C++11** (essential, otherwise `to_string` errors appear).
6. **Execute > Rebuild All** (F12). Expected: 0 errors.
7. Make sure the `data` folder is in the same folder as `FindIt.exe` (the project folder).
8. **Run it in a wide console** (the ASCII graph needs 100+ columns): double-click **`run_findit.bat`** (it widens the console and starts `FindIt.exe --today 2026-11-23`). Running from Dev-C++ (F10) also works, but its console is only 80 columns wide - right-click the console title bar > Properties > Layout > Width 120, Height 45.

Menu numbers: type the number and press Enter. Administrator PIN: `admin123`. Menu 18 saves and exits.

## A2. Visual Studio 2019 / 2022 / 2026 (recommended on Windows)
1. Unzip the project. Keep `FindIt.sln` next to the folders `src`, `data`, `sample_data`, `tests`, `vs`.
2. Install the workload **Desktop development with C++**, then double-click **`FindIt.sln`**. If asked to retarget the solution, accept (the projects use the installed toolset automatically).
3. Pick **Debug** or **Release** and **x64** (or x86) in the toolbar. **FindIt** is the startup project.
4. **Ctrl+F5** = run without debugging (console stays open), **F5** = debug. The debugger already starts in the solution folder (so the `data` folder is found) and passes `--today 2026-11-23`. Edit it under Project > Properties > Debugging > Command Arguments.
5. For the wide console needed by the ASCII graph (100+ columns), build once and double-click **`run_findit.bat`** (it finds `bin\<platform>\<configuration>\FindIt.exe`), or widen the console via its title-bar Properties > Layout.
6. **Tests:** the solution folder **Tests** holds 5 projects (StructureTests, MatchingTests, GraphTests, WorkflowTests, VisualTests = 526 checks). Right-click a test project > Set as Startup Project > Ctrl+F5; each prints "passed, 0 failed". They use C++17 (`<filesystem>`); the application itself uses C++14 (needs 11+).
7. All 4 `.cpp` and 4 `.h` files in `src` are used unchanged, so the Dev-C++ project (`FindIt.dev`) and the Makefile keep working side by side with the Visual Studio solution.

## B. Other compilers
* **MinGW / MSYS2 on Windows:** `g++ -std=c++11 -O2 -o FindIt.exe src/DataStructures.cpp src/CampusGraph.cpp src/Services.cpp src/Application.cpp`
* **Visual Studio:** Empty Project > Add Existing Item > the 8 files > Build (Ctrl+Shift+B) > Ctrl+F5. Copy `data` next to the `.vcxproj`.
* **Linux / macOS:** `make` then `./findit --today 2026-11-23`

Options: `--data FOLDER` (folder must exist) - `--today YYYY-MM-DD` - `--help`.

## C. Using the program
* Student menus 1-6 need no login; menus 7-17 ask for the PIN once.
* **Campus routes (menu 14):** 1 adjacency list, 2 neighbours, 3 BFS, 4 DFS, 5 Dijkstra, 6 compare, 7 connectivity, **8 ASCII map, 9 DFS visualiser, 10 BFS visualiser, 11 Dijkstra visualiser, 12 colours**. Locations are chosen by number (1 Main Gate, 2 Library, 3 Cafeteria, 4 Academic Block A, 5 Academic Block B, 6 Parking Area, 7 Sports Complex, 8 Student Center, 9 Laboratory, 10 Auditorium).
  Example: `14`, `admin123`, `10`, `2` (Library), `10` (Auditorium), `1` (step by step), then press Enter for each step (`a` = auto-play, `q` = quit).
* If you see strange characters like `[90m` the console has no colour support: menu 14 > 12 > 2 switches colours off.
* To reset the demo data copy the four files of `sample_data` over `data`.

## D. Tests (optional, g++ and make, C++17)
`make test` builds and runs 5 suites (526 checks).
