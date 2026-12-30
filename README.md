## Battlefield 1942 client patches

bf42++ is a successor to discontinued [bf42plus](https://github.com/uuuzbf/bf42plus). 

This mod provides several [fixes](#bugfixes) and [improvements](#improvements) to Battlefield 1942. It also has some [additional features](#optional-features) however these are all disabled by default. It is also possible to [set custom colors](#buddy-colors) for players on the buddy list.

The current version is `2.1`. You can see your version in the main menu in the bottom left corner.

### Installation

Two options:
- For those familiar with original bf42plus, download `dsound.dll` from the [latest release](https://github.com/casqade/bf42plusplus/releases) and copy it into your game directory. If you use modded `dsound.dll` audio wrapper, rename it to `dsound_next.dll`
- `bf42++` provides an alternative way: `bf42++.exe` loader runs the game and injects `bf42++.dll` into it. `bf42++BlackScreen.exe` handles map & mod changes. Download `bf42++.zip` from [latest release](https://github.com/casqade/bf42plusplus/releases) and put all three files into your game directory. Use `bf42++.exe` to launch the game (vanilla cmd args supported). This option isn't compatible with `dsound.dll` way, so make sure to remove it from your game dir. If you're using `dsound.dll` as HRTF/DSOAL audio wrapper you are free to keep it without renaming as bf42++ has full support for it. Sidenote: `dsound.dll` and `bf42++.dll` in releases are identical, the difference is in the way they are injected into the game

#### Missing MSVCP140.dll error
If you get an error about missing MSVCP140.dll, install the following package from Microsoft:
https://aka.ms/vs/17/release/vc_redist.x86.exe
**Note that you have to install the 32 bit (x86) package on 64 bit Windows too!**

#### Windows XP SP3

Use the [v2.1 Windows XP SP3 prerelease](https://github.com/sila-skandia/bf42plus/releases/tag/v2.1-xp-sp3) for 32-bit Windows XP SP3. The standard v2.1 release imports Windows Vista synchronization functions at startup.

To build it, initialize the BlackScreen submodule with `git submodule update --init` and extract `YY-Thunks-Objs.zip` from [YY-Thunks v1.2.3](https://github.com/Chuyu-Team/YY-Thunks/releases/tag/v1.2.3). In a shell on a machine with Visual Studio 2022 and its C++ build tools, run the following with the path to the extracted x86 object.

```powershell
cmake -S . -B build-xp -G "Visual Studio 17 2022" -A Win32 -DBUILD_FOR_WINDOWS_XP=ON "-DYY_THUNKS_XP_OBJECT=C:/path/to/objs/x86/YY_Thunks_for_WinXP.obj"
cmake --build build-xp --config Release
```

For the DirectSound installation, copy `build-xp/Release/bf42++.dll` to the game directory as `dsound.dll`. For the launcher installation, follow the launcher instructions above using `bf42++.exe` and `bf42++.dll` from `build-xp/Release` and `bf42++BlackScreen.exe` from `build-xp/BlackScreen/Release`. The XP build includes the Visual C++ runtime.

#### Extra steps under Wine

Original bf42plus note:
- The mod works under Wine, but by default libraries placed next to executables aren't loaded. To fix this you have to run `winecfg`. On the `Applications` tab add `BF1942.exe`, then on the `Libraries` tab add `dsound` to the dll overrides.

bf42++ was NOT tested under Wine so there's nothing I can help you with.

### Support
If you have any issues with the mod or want to ask for bugfixes or features then you can do it here by opening an [issue](https://github.com/Casqade/bf42plusplus/issues). 

### Configuration
If you want to enable some optional features, take a look at `bf42++.ini` in the game directory, it has explanations for each available setting. This file is automatically created after first launch.

Alternatively you can change the configuration from the game's ingame console, type `plus.` then tap TAB twice to see the available commands.

### Updater

Original bf42plus had a built-in autoupdater, bf42++ has it removed so for a new update just repeat [Installation](#Installation) steps.

### Buddy colors
You can now assign different colors to buddies by clicking the `ADD BUDDY` button on the scoreboard repeatedly. It cycles between 4 different colors.

Another way to assign colors to buddies is to use the `plus.buddyColor`  command. You can specify colors in `#RRGGBB`, `#RGB` formats or a [webcolor name](https://www.w3schools.com/colors/colors_names.asp).

Some examples:
- Set player _chicken_ to pink: `plus.buddycolor chicken pink`
- After adding yourself as a buddy you can set your own color too: `plus.buddycolor yournick green`
- Don't forget to use quotes if the nickname has spaces: `plus.buddycolor "name with spaces" #ADD8E6`


You can also change the buddy colors in `bf42++.ini` in the `[buddycolors]` section.

### Bugfixes
- Fix crash when the game is minimized
- Fix ping display in scoreboard
- Fix other windows getting resized when the game is launched
- Fix maplist sometimes empty
- Fix some servers greyed out in the server list
- Center kill message now shows who teamkilled you
- Game startup sped up by about a second, dependant on system
- Fix a loading screen crash caused by a bug in the game's memory allocator
- Fix dead players showing as alive snipers after connecting to a server
- Fix broken playernames breaking the middle kill message
- Ahrkylien: Fix dynamic lighting on animated meshes

### Improvements
- Speed up reconnecting to servers on map change
- Changing mod when joining a server from the serverlist is faster
- Nametags are lowered when u get close to other players so you can see it. Can be disabled by adjusting `lowerNametags`
- `game.showFPS`, `game.showStats`, etc screens are adjusted if you are using a different sized font, the font color is now yellow for better readability and can be changed with `debugTextColor` setting
- Yellow server messages are immediatedly copied to the console so one isn't lost if it is overwritten by another
- Game may run smoother because the CPU is set to a higher precision, also servers may feel less laggy. Can be disabled with `smootherGameplay`. For details [see below](#details-about-plussmoothergameplay-option)
- If you don't have a CD key in the registry, or it is a public one from the internet, a unique one is used

### Optional features
These features are disabled by default. Edit `bf42++.ini` in the game directory to enable them.
- Message when someone connects to the server (option `showConnectsInChat`)
- Show player IDs in chat and/or in kill messages (option `showIDInChat` and `showIDInKills`)
- Show player IDs in nametags (option `showIDInNametags`)
- Show in the console who started a vote or voted (option `showVoteInConsole`)
- You can fix the higher mouse sensitivity while moving by enabling `correctedLookSensitivity` option
- Reduce CPU load if you're using framerate lock. The vanilla game doesn't yield CPU time to operating system regardless of your framerate and always melts your CPU (and more importantly on laptops, drains the battery)
- bf42++ offers experimental feature which allows using unpacked game archives in BF1942.exe the same way BF1942_r.exe does
- bf42++ has bf42++_r variant for hooking BF1942_r debug binary (works the same way but supports only the second installation option). It has most of original features disabled, but it adds Tracy profiler integration so it's possible to profile which operations take most frame or map load time in the game
- Records gameplay. Creates recordings in `<BF installation>/replays/replay_<timestamp>.ndjson`, one file per map. You can watch them at https://replay.bfstats.io

### Details about `plus.smootherGameplay` option
In version `1.3.4`, a new option was added that may make the game run smoother and reduce the time between you pressing a key and the server processing it. The impact of this is far less than the server-side "reg patch", but it may improve your game experience a bit. It is also possible that it won't have any effect on your game.

This option is really two adjustments under the hood. The first one tells DirectX to not mess with the CPU's floating point precision, so some calculations will be more accurate. The second one tries to clear a buffer on the server belonging to you, every time you die.

Something must be made clear about how the game's network protocol works to understand the following explanation. During gameplay your client only sends your input (keypresses, mouse movement, controller input) to the server, nothing else. The server simulates everything and sends back the result, which includes every detail about every object that is being synced. If your client diverges from the server's simulation, it gets corrected to match what the server calculated. This is what is happening when you are rubberbanding, you get moved where the server thinks you are.

By default, the DirectX code changes the FPU to single precision, when a Direct3D Device is created. This affects the precision of some calculations in the game, mainly the ones responsible for timing the game's frames and input updates. Normally, the game runs at 60 FPS, this means a game tick runs each 16.6666 milliseconds (0.01666... seconds). There is also a global precise timer counting the number of seconds since the game started. While the game calculates when the next frame processing should start, it adds the target frame interval (0.016666...) to the time the current frame was started. For example, if the current frame was started at 232.481s the next one should start at 232.4976s. However, if the FPU is set to single precision by DirectX, this calculation is less accurate, and each frame may run a bit early or late, which depends on the actual value of the global timer. If its value is below 2048 seconds (~34 minutes, this value may be familiar to some of you), it gets rounded down and you get slightly higher framerate, if the value is between 2048 and 4096 seconds (34min - 68min), it gets rounded up, which means the framerate is a little lower. The error is about 1%, so you get/lose an extra frame roughly each 100 seconds. This not only affects the game's frame rate, but also the input timing of the game. Normally the game should read your inputs exactly 30 times a second, but this is also happening either a little bit slower or faster.

Running the input code at a faster rate has the effect of your client sending inputs to the server faster than it gets processed by it. The server has a queue (buffer) for each player, where it stores the inputs it receives before using it. When it receives a new input it adds it on one end of this queue, and when the server needs an input for a frame simulation, it removes one from the other end. This queue by default has a hard limit of 4 items. If there is more, the server starts dropping the oldest ones until there is only four in it. This is actually noticeable if you know what to look for because the inputs are directly tied to the game simulation, and if one is dropped the client will adjust its worldTime by one input frame (33ms). This usually results in a small jitter, which is most noticeable if you are moving the mouse while aiming because the camera jumps back a little bit. Each item in this queue means the server will process your input 33ms later, if it has 4 items, that is a total of 133ms, which is not much but sometimes noticeable, especially if you have low ping, because then this delay is more unusual. This delay mainly shows up in events reported to the client, for example you pressing the fire button and the server sending you the kill message that your target died. The clientside lag compensation code calculates with this extra delay, however I haven't done much research on the lag compensation code yet, so this part is not clear to me.

Servers don't have Direct3D, which means they already run the same frame timing code with this increased precision. Changing the floating point precision results in more accurate client frame timing, which means it will match the server more closely. This may have other benefits too, by matching the server better when doing other calculations during game simulation, however I haven't researched this at all yet. Also most of the simulation code uses single precision floats, which shouldn't be affected by this change.

The other thing this option does is trying to empty your server side input queue on each death, by dropping three inputs instead of sending it to the server. Which either drops 3 items from the queue, if its full (has 4 items) or completely empties it. If it gets completely empty, your game will glitch out for a bit until it gets a new item, but because you just died, it doesn't really matter, also the effects should be mostly hidden by the death camera flying up in the air.

The performance impact of running in higher precision should be very small because on modern systems the game's CPU usage mostly consists of busy looping until the next frame. Higher precision mode only affects certain floating point operations (`fdiv`, `fsqrt` - division and square root calculations)

All this won't make you a pro player, but may get rid of some annoyances of this game. Also keep it in mind that not every system may have those issues. Some people even saw differences in the "smoothness" of the game, some didn't. This may even be affected by things like if you are running in windowed mode or not. However, it shouldn't have any negative effects, so there is no reason to not enable it.

I have been asked about how exactly I got all this information, so after looking at various chatlogs here is a timeline:
- 2023 spring or summer: Something was bothering me about the game's reaction time on some servers, so I added a mod to my client that tries to measure the latency between sending an input to the server and receiving acknowledgement that the server used the input in a simulation. This code was not very accurate, but it was showing that this delay was a lot higher than my ping.
- 2023-07-02: When looking at the server code, I figured out that the server can queue player inputs before processing them. I realized that this could be the cause of the delay I was investigating. I also modified my client to starve this buffer every few seconds by dropping a bunch of inputs, tested it on SiMPLE, tought that it was somewhat better, then disabled it because it felt like cheating. I also shared my findings with henk. 
- 2023 october: I added some options to the server mod I am making to mess with the action buffer in various ways. I could not test it because my server was empty :(
- 2023 december?: Soldierr, who made the "reg patch", discovered that game.interpolationTime in the client has some weird patterns, and also too high. This variable was measuring pretty much the same thing I did, but I didn't know about it.
- 2024-01-10: I got in contact with Soldierr in a discord groupchat and told him about my findings (ActionBuffer in the server, etc). In the following days we tried my server patch with tragic, Loony and a few others, but it was too crude, often caused jittering. Unrelated: there was also some discussion about creating a client mod with various improvements, this is what became bf42plus, sadly Soldierr is gone since early february.
- 2024-01-17: With all the information above and with some more research of the client code I figured out that the client's update rate is always slightly off because of bad floating point rounding when calculating frame times. Soldierr suggested that we either fix the client or speed up the server.
- 2024-01-20: Soldierr made a patched BF1942.exe for testing that has the patched Direct3D::CreateDevice call to avoid the low FPU precision.
- The second part that clears the buffer on death was added in 2024 april when I implemented this option in bf42plus.

### Credits

- [uuuzbf](https://github.com/uuuzbf), the original author of bf42plus and a lot of other stuff
- [Arkyliën](https://github.com/Ahrkylien) aka henk, for helping me & uuuz numerous times and his many tools and contributions
- [ShadowGarden42](https://github.com/ShadowGarden42) aka FlameHaze, for distributing bf42++ to the gaming masses for testing, and going absolutely nuts over reducing bf42++'s malware score
- [BF1942 modding community](https://bfmods.com), the vault of knowledge and experience about BF1942 modding and my primary source of information before I started reverse engineering
