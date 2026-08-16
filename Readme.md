Non-functional reverse-engineered program, emulating the DOS-game Aldo's Adventure and Aldo Again.

Had some fun playing these games as a kid. This decompile was done to understand to a certain degree how it works. There are things that have changed a lot since these times and how modern rendering works, so expect some things not properly reversed and this program to be messy and very wasteful on resources - compared to how it was with 16 color palettes and the EGA mode that this game runs on.

Status:
Its faulty and buggy. Did some changes on the looping, removed some stuff, made lots of errors. Consider it an unfinished experiment that could be a starting point for a proper rebuild. Maybe it would be good to write this as a DOS program with an old compiler also.

Credits:
- David and Ben Ibach for creating these games
- Reko Decompiler for very good disassembly and decompile of DOS binary and its API calls
- Ghidra decompiler for another view
- Dosbox and its developers
- "the internet and all unnamed sources" for search-engines, bulletin boards, blog posts, articles about programming and especially retro DOS, EGA and 16bit x86 specifics

Third party software:
- SDL 2.0
- zLib
- libpng
- CMake
