
# VNDSk 

A GTK-based VNDS interpreter made for Jailbroken Kindles. This is an early build, with a few key features (like sound, font, and screenshots) coming soon.

NOTE: As of right now VNDSk uses its own save format (`.ksav`). I'm looking into making a conversion tool, but I don't have any saves for the original VNDS. If anyone has any they could provide please email me at monochromewhippoorwill@gmail.com.

## What is VNDS?

Visual Novel Dual Screen (VNDS) was a visual novel reader for the Nintendo DS that was later ported to various other systems like the PSP or Android Phones. It also refers to the special VNDS format the novels had to be converted to in order for VNDS to play them. ~~Only a few visual novels were ever ported to the VNDS format,~~ as it basically was only one step up from a Choose-Your-Own-Adventure novel, only having basic image and sound support, no animations. You can find out more about it [here](https://github.com/BASLQC/vnds/wiki).

UPDATE: Egg on my face, aparrently people are still making ports for it. Somehow in my month of working on this project I hadn't bothered to check the listing on VNDB and only looked at the ones on the original archived page.

It should be noted that, while the original VNDS project has been unmaintained for years, there does exist another modern interpreter in [VNDS-LOVE](https://github.com/ajusa/VNDS-LOVE). This project is in no way trying to step on their toes, and I highly encourage you to check them out if you are interested.

## Requirements

Since this program is a simple GTK application, all you need to get it up-and-running is:

- A Jailbroken Kindle running a kindlepw2 or kindlehf architecture. [See here](https://kindlemodding.org/) for more details on how to do that. (Note that I am not affiliated with the Kindle Modding devs.)
- A way to extract .zip files
- A way to get the files onto your Kindle
- Preferably, a VNDS novel. I can't link any here, but if you're interested in making your own [this](https://web.archive.org/web/20140409063801/http://digital-haze.net/vndswiki/index.php?title=Category:Tutorials) is the resource I used for making VNDSk and the example VN (COMING SOON).

## Installation

1) Choose the .zip file in the releases tab that matches your Kindle's architecture. If you're unsure, check the chart on [this](https://kindlemodding.org/kindle-dev/gtk-tutorial/prerequisites.html) page.

2) Plug your Kindle into your computer and make sure that it is currently in file transfer mode.

3) Unzip the archive, and put the `documents/` and `extensions/` folders in your Kindle's `/mnt/us/` directory (The one with your `documents/` and `audible/` folders).

4) Eject your Kindle from your computer and then unplug it.

5) Open the scriptlet VNDSk that has appeared on your Kindle's home screen.

VNDSk currently *only* has releases for kindlepw2 and kindlehf architectures, as that is all I have to test on. If you have a Kindle running an older firmware, though, and are interested, you can try following the build instructions below. 

## How to play a Visual Novel in VNDSk

Well, first you have to get or make one, but after you acquire it, you must put it in the `novel/` folder found in the VNDSk directory in `extensions/`. All novels must be of the following format:

```text
<name-of-the-novel>/
├── background/
│   └── (At least one background, either .jpg or .png)
├── (optional) foreground/
│   └── (.jpg or .png)
├── script/
│   └── (At least a main.scr file)
└── (optional) sound/ 
```
When you have a novel, select File -> Open VN. This will give you a list of the novels found in the `novel/` folder. Select the one you want and it will begin playing. To progress, tap the text box at the bottom of the screen.

To Quick Save, double-tap the Quick Save button, same for the Quick Load. (Saves are put in each novel's own `save/` folder)

To "ctrl-skip" (aka fast forward), tap and hold the text box. Tap the text box again to make it stop. (It also stops on choices).

If the text seems choppy, toggle Instant Text in the Config menu. (More config options to come)

To exit VNDSk, select File -> Quit.

## Build instructions

(These instructions are intended for Linux systems, though I can't imagine they'll be all that different for Windows)

VNDSk uses the KindleModding wiki's koxtoolchain. To build, please first follow the prereq, toolchain, and SDK setup instructions [here](https://kindlemodding.org/kindle-dev/gtk-tutorial/prerequisites.html). Then run the following commands:

```text
git clone https://github.com/monochromewhippoorwill/VNDSk.git
cd VNDSk
meson setup --cross-file <meson_crosscompile_path> builddir_<target>
meson compile -C builddir_<target>
```
(Where `<target>` is your kindle architecture and `<meson_crosscompile_path>` is the path given at the end of the SDK setup).

The builder only makes the application and copies of `vnds.ui` and `VNDSk.sh`, to properly make a release .zip, put them in an archive of the following structure:

```text
VNDSk-<release>.zip/
├── extensions/
│   ├── VNDSk/
│   │   ├── novel/
│   │   ├── vndsk (The built application)
│   │   └── vnds.ui (The copied .ui file)
│   │   └── LICENSE (from source)
└── documents/
    └── VNDSk.sh (The copied .sh file)
```

## Known Limitations

VNDSk is an early build, so a few things are missing or behave differently from the original VNDS:

- **No sound or font options.** The font is fixed for now. Both are planned for the future.
- **No fade-ins.** Backgrounds and sprites appear instantly. While I would like to add them, it seems dubious on Kindle, as the e-ink screen may not be able to keep up.
- **Backgrounds need to all be the same size.** VNDSk takes the picture size from the first background it finds in `background/`.
- **Labels can't contain `$variables`.** Also, if a `goto` or `jump` points to a label that doesn't exist, VNDSk prints a message and carries on, where the original VNDS ends the script. I don't think there were any novels that relied on either, but that could be a potential failure point.

If something you run into isn't listed here, please let me know (see below).

## Reporting Problems

Email me at monochromewhippoorwill@gmail.com. To help me track it down, please include:

- Your Kindle model and firmware version
- Which release you used (kindle_pw2 or kindlehf)
- The name of the novel you were playing
- What was on screen when the problem happened, and what you did just before it
- The `vndsk.log` file found in the `VNDSk/` directory

NOTE: The .log file erases itself on every startup, to save on storage, so please make sure to make a copy to send *as soon as you see unknown behaviour*.

## License

The VNDSk Source can be found at: https://github.com/monochromewhippoorwill/VNDSk

VNDSk is released under the GNU General Public License, version 2 or later (GPL-2.0-or-later). The full text is in the `LICENSE` file.

VNDSk uses GTK 2, which is distributed under its own license (the LGPL).

VNDSk does not include any commercial or fan-translated novels. Every novel keeps the rights of its original author, and you should only play ones you have the right to use. The example novel, when it's released, will be listed with its own license and credits.

The VNDS format and the original interpreter come from the [VNDS project](https://github.com/BASLQC/vnds/wiki). Thank you to everyone who worked on it.
