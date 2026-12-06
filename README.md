# Voyager Source
Voyager Source aims to combine the best elements of every source engine branch, and all game code, into a single unified build, and to fix many issues with the engine. This project aims to be like Strata Source but open source so anybody can modify the code.

## Planned games
Currently, Voyager Source plans support for multiple games, including
- Portal 2
- Half Life 2 and its episodes 1, 2 and 3 (EP3 as complete as it was before it was cancelled)
- Team Fortress 2
- Early Dota 2
- Alien Swarm
- CSGO
- Left 4 Dead 2
- Currently, only Portal 2 has been fully ported and compiles successfully, but more games will be worked on in the near future. Episode 3 and HL2 game code compile and partially work, but are extremely buggy.

## Features
* **Parts of the TF2 filesystem ported** which allows arbitrary vpk locations and more mount path options.
* **Several bug fixes**
* **Visual Studio 2015 to 2026 build support**
* **VPhysics compiling from source** instead of from a binary blob (a precompiled library)
* **VPhysics Box3D** allowing for a far new physics engine and many more physics objects (compared to IVP, a physics library from 2000).
* **voy_** QOL commands added, allowing for using the Portal 1 quickinfo or enabling paint in a map not compiled with it for example.
* Fixed localnetworkbackdoor


## Planned features
A complete list of planned features is available below. Remember that this list is subject to change as the branch is developed.
* Fix VPK loading in filesystem - partially done, but vpks still load over game dirs
* CMake - WIP right now
* Vulkan
* DX11 support?
* Model loading for older games might need fixing (like Half Life 2)
* Cubemap fixes (HDR 3, etc)
* Port HL2 anniverary edition fixes
* Building and not requiring steam
* Port fixes from mapbase and nillerusrs source-engine
* Panorama working
* Fix many bugs in the CSGO engine branch caused by CSGO-specific hacks and logic
* Better C++ code plugin system (so programmers can make entities or add them from other games and distribute them in plugins)
* QT Hammer (maybe?)

## Contributing
Anyone is welcome to contribute. Simply make a pull request adding a feature, adding new source engine code or fixing a bug. Source mod code will not be added to the main repo as it should only contain games made by Valve Software (like HL2) or games like Counter-Strike Source which was made by Valve as well as by another developer Turtle Rock Studios.

## Bug reporting
If you encounter any bugs, report them on github!
Make sure to only report a bug if nobody else has.

## Running
1. Git clone the repo
2. Create the solution with CreateSolution_portal2.bat, if you use an Visual Studio IDE other than 2022 modify the batch file to use that version
3. Build the solution, currently IFM and SFMObjects have errors, please ignore these since the game will run without them.
4. As vphysics-box3d uses cmake and VPC has not been replaced as the main engine build system, if you want to compile that you will need to use CMake.
4. Download the CSGO 2019 platform folder from (This link)[https://drive.google.com/file/d/1D4P7fjZs-BkCDxMaGJHUfMfsqS5vP2Sk/view?usp=sharing] or download it yourself from steam
5. Extract the platform folder into the game folder in the repo

## TODO
* Fix x64
* Fix some source engine RCEs
* Finish Strata Source BSP25 Support
* Fix HL2 GameUI
* Fix EP3 movement
* Make unified Voyager game code project
* Finish NO_STEAM fix
* Port P2ACE RCE fixes.
* Port IFM from new leak
* Panorama
* Fix puzzlemaker by using P2ACE decomp
* Fix steam controller support
* Fix CSGO build - currently a lot of code has been commented out or ifdefed, but some may not be properly ifdefed.
* Implement final missing vphysics functions
* Add L4D2 (will take some time as TERROR ifdefs and TERROR GameUI must be ported over)

## Credits
* Developers at Valve - For making the source engine
* Nillerusr - for making source-engine
* (Kisak Strike by SwagSoftware)[https://github.com/tupoy-ya/Kisak-Strike]- VPhysics fixes and CMake code
* (VPhysics Box3D by Asphaltian)[https://github.com/Asphaltian/VPhysics-Box3D] - VPhysics Box3D



### Contributors
And all contributors working on the project including:
* Pepemimi / Zv
* theaperturecat
