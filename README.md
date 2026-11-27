# ALF-EWG — Autonomous Landslide & Flash-Flood Early Warning Grid

**CIC-211: Object-Oriented Programming Using C++**  
**Student:** Rashmeet Singh  
**Roll No.:** 09414802725  
**Institute:** Maharaja Agrasen Institute of Technology (MAIT)  
**Department:** Computer Science and Engineering  
**Submission deadline shown in assignment:** 27 November 2026, 11:59 PM

## Project overview
ALF-EWG is a console-based simulation of a mountain-region disaster monitoring network. It receives sample readings from soil-moisture, seismic-vibration, rainfall and river-rise sensors; calculates a hazard index; ranks stations for evacuation; activates regional siren levels; and stores alert incidents in a binary log.

This is an academic simulation using sample telemetry, not a real safety-certified warning system and not connected to physical IoT hardware. The console presentation includes colour-coded risk levels, risk meters, a network summary, priority dispatch and system diagnostics. ANSI colours are supported by modern VS Code terminals and Windows Terminal; if colours do not appear, the text output remains readable.

## Requirements
- C++17-compatible compiler (GCC 7+, Clang 5+, or a recent MSVC)
- Standard C++ library only; no third-party dependencies

## Build and run
From the project root:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -O2 src/main.cpp -o alf_ewg
./alf_ewg
```

On Windows with MinGW:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -O2 src/main.cpp -o alf_ewg.exe
.\alf_ewg.exe
```

The program creates `incidents.bin` in the current working directory. This is a generated runtime file and can be deleted before a fresh demonstration.

## Main features
1. Multiple sensor stations with soil saturation, vibration, rainfall, river rise and coordinates.
2. Inline hazard-index calculations and overloaded calculation functions.
3. Reference-based coordinate adjustment and telemetry accumulation.
4. Friend auditor access to private raw station readings.
5. Dynamic telemetry buffer with parameterized construction, deep copy, move support and destructor.
6. Static network siren counters and network-wide alert level.
7. `+`, `>`, `<<` and `>>` operator overloads for sensor clusters.
8. Abstract sensor interface, virtual inheritance to resolve a diamond, aggregation/composition and runtime polymorphism.
9. Custom exception hierarchy and binary incident persistence with verification and rollback on failed writes.
10. STL `vector`, `map`, `sort`, `for_each`, custom comparison functors and formatted console output.

## Input / demonstration data
Five illustrative stations are initialized in `main()` so the project runs immediately without manual input. The readings can be changed in the five `stations.emplace_back(...)` statements. The `SensorCluster` extraction operator (`>>`) is also implemented for reading station records from a stream.

## Repository structure

```text
ALF_EWG_Project/
├── src/
│   └── main.cpp
├── docs/
│   └── Project_Report.docx
├── README.md
└── .gitignore
```

## GitHub submission
1. Create a new public or private GitHub repository named `ALF-EWG-CIC211`.
2. Extract this ZIP and open the `ALF_EWG_Project` folder in a terminal.
3. Run the build command and verify the output before uploading.
4. Run:

```bash
git init
git add README.md src docs .gitignore
git commit -m "完成 ALF-EWG CIC-211 OOP project"
git branch -M main
git remote add origin https://github.com/YOUR-USERNAME/ALF-EWG-CIC211.git
git push -u origin main
```

Replace `YOUR-USERNAME` with your GitHub username. Submit the repository URL and the ZIP through the faculty's Google Form. Do not upload generated executable files or `incidents.bin` unless your faculty specifically asks for them.
