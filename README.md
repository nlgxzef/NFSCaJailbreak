# NFSCa Jailbreak

An ASI mod for **Need for Speed: Carbon Arcade** (the Global VR arcade cabinet version) that makes the arcade build playable as a normal PC game.

The arcade version is built on Carbon's code but was cut down for the cabinet: it needs a USB dongle, boots into a race, quits after every race, and removes or empties much of PC's game logic.  
NFSCa Jailbreak removes those limits and brings back what the cabinet took out, so you can use the menus, play the career, go to free roam and change your settings, like on PC, while keeping the arcade's own content.

## AI Notice
- This mod is created with the assistance of Claude Code.

## Features

- **Boot:** starts without the dongle, goes into the front end like PC, and has an optional language select screen and PS3's boot sequence.
- **Race logic:** PC's checkpoints, finish lines, laps, world triggers, AI skill, results screen and post-race flow. GVR's code ended a race with a black screen and closed the game.
- **Restored features:** speedbreaker, crew wingmen, drift opponents and multipliers, adaptive difficulty, the finish camera, auto reverse, hood camera and more, each of them optional.
- **Arcade Career:** GVR's own career events (`CarbonCareer.txt`) are playable from the main menu with GVR's race rules, timer and tollbooths, or with PC's.
- **Cars:** car select categories like PC and PS3, extra categories, Arcade Presets, and options to skip GVR's handling and opponent override files.
- **Front end and HUD:** widescreen HUD and FE layout fixes, PC FNGs, options menus, photo mode and profile support.
- **Graphics:** video options, resolution and aspect ratio fixes, time of day lighting, depth of field, motion blur, and HD reflections.
- **Audio and languages:** audio options, every language the game has, and English movies when a language has none.
- **Fixes:** crash and hang fixes for movies, profiles, loading screens, alt+tab and exiting, plus an optional crash log.

Every feature has its own key in `NFSCaJailbreakSettings.ini`, with a comment that explains its values. `[Main] Enabled` turns the whole mod on or off. With `-race` or `-career` on the command line, the game keeps GVR's arcade flow and the mod only applies the video settings and crash fixes, unless `Enabled = 2`.

## Requirements

- Global VR's Need for Speed: Carbon Arcade
  - Works with both known versions of `CarbonRelease.exe`. Each one has its own release:
    - [September 2008](https://archive.org/details/Arcade_Games_-_Global_VR) (6.713.344 bytes)
    - [June 2008](https://archive.org/download/need-for-speed-carbon-v-1.0-pn-050-0151-01-june-16-2008) (6.705.152 bytes). These are the cabinet's install CDs, the game has to be extracted from them first (see [Installation](#installation))
- An ASI loader, such as [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader)
- The PC content the arcade build is missing (not included because of its size; see Installation)
- Optional: [NFSCa Cabinet Menu](https://github.com/nlgxzef/NFSCaCabinetMenu), to start races from the original menu of the arcade cabinet

## Installation

### June 2008 only: Extract the game from the install CDs

1. Install [Python 3](https://www.python.org/downloads/).
2. Download the latest release of [NFSCa Cabinet Menu](https://github.com/nlgxzef/NFSCaCabinetMenu/releases), which includes `ExtractCDs.py`.
3. Copy the contents of all 5 CDs into one folder.
4. Extract them. This needs about 4.1 GB, and the game folder is the `Carbon` folder in the output folder:
   ```
   python ExtractCDs.py "<folder with the CD files>" "<output folder>"
   ```

### Install the mod

1. Install the **ASI loader** in the game folder.
2. Copy these folders from the download into the game folder:
   ```text
   <game folder>
   ├── FRONTEND
   ├── GLOBAL
   ├── LANGUAGES
   ├── MEMCARD
   └── scripts
   ```
   > - Replace any files when asked.   
   > - The mod contains a copy of **GLOBAL\\FE_ATTRIB.bin** from the PC version which is required to make Career mode work properly.
   > - There is a separate release for each version of the game. Download the one for your `CarbonRelease.exe`: right click it, choose Properties and check its size (see Requirements).

3. Copy the missing PC content from a PC Need for Speed: Carbon installation. 
   ```text
   <game folder>
   ├── MOVIES
   ├── NIS
   └── SOUND
   ```
   > - Skip the files that are already there when asked to replace them, so only the missing files get copied in.

4. Start `CarbonRelease.exe` to run the game.

### Optional: Cabinet Menu

[NFSCa Cabinet Menu](https://github.com/nlgxzef/NFSCaCabinetMenu) is a separate component that runs the original menu of the arcade cabinet on a normal PC. You pick the track, car, customization and transmission there, then it starts the game with your choices. See its page for how to install it.

## Notes

NFSCa Jailbreak modifies game code and assets. If you compile from the source code, you will not be able to get the customized assets.
If you want to work with the source code, install the latest release as explained first and then copy over your (customized) build of NFSCa Jailbreak.

The `Debug` and `Release` configurations build `NFSCaJailbreak.asi` for the September 2008 game, `Debug_June` and `Release_June` build it for the June 2008 one. The source code has the September 2008 addresses in `ADDR(...)`; the June configurations get the matching ones from `JuneAddresses.h`, and don't compile if one is missing there.

## Credits

### Main Developer
- nlgxzef

### Features taken from other mods, references and research
- Aero_: NFS Carbon builds of [HD Reflections](https://github.com/AeroWidescreen/NFSHDReflections) and [HD Content Support](https://github.com/AeroWidescreen/NFSHDContentSupport) mods
- LEECRYO: [NFS Multilingual Support](https://github.com/LEECRYO/NFS_MultilingualSupport) mod
- KyoriAsh: Assets from [NFS Carbon Multi 19 Languages Selector](https://nfsmods.xyz/mod/5802) mod
- ARCHIE: [NFS Carbon Time of Night](https://github.com/ArchieGoldmill/NFSC_TimeOfNight) mod
- ExOpts Team: [NFS Carbon Extra Options](https://github.com/ExOptsTeam/NFSCExOpts)

### Tools and libraries used
- MaxHwoy (Binary), nlgxzef & NFS Unlimiter Community: [Binarius](https://github.com/nlgxzef/Binarius)
- heyitsleo, Fridtjof and 379Felipe: [FEngLib](https://github.com/Felipe379/FEngLib)
- metayeti, Xan1242 and nlgxzef: [mINI-Extra](https://github.com/nlgxzef/mINI-Extra)
- Hex-Rays: IDA

### Other
- Global VR: Arcade version of the game
- EA Black Box: The game itself, and the PS3 alpha build with its debug symbols and features
- ...and others (if I've forgotten any) for other stuff

© 2027 nlgxzef & NFS Unlimiter Community. No rights reserved.