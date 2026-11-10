# 🐣 egg32

A tiny, pocket-sized, open-source Tamagotchi / virtual pet powered by an ESP32-C3 SuperMini MCU and an SSD1306 interface OLED display.
Originally designed as an anniversary gift (complete with secret romantic silkscreen messages and a dedicated kiss menu), but released 100% open-source so anyone can build one for their partner, friend, kid, or inner 90s child.

> Disclaimer (!)
> I am a computer engineer, not an electrical one.
> I genuinely don't know what I'm doing on the EE side of things. If you open the KiCad project you might throw up:
> - KiCad DRC throws 18 courtyard errors because the OLED display on the front is stacked directly over the ESP32-C3 SuperMini;
> - Power is just raw 5V/GND piped through a header pin;
> - Likely 1000 other things I'm not trained enough to notice.
>
> Yet, it works. So feel free to take this design, tinker with it, improve it, and don't sue me if it explodes a battery. First thing that comes to mind is to improve the power management side of things, likely a good project do myself but if somone wants to take a crack at it go for it! Also someone might want to solder the ESP32-C3 directly to the main board, and not use an external MCU. Have fun with the glue logic.

## Features 

**egg32** runs a full-featured virtual pet life simulation on an internal tick system:

-  **Adoption & First Boot Setup**: On first start, you are greeted with a welcome wizard. Name your pet (letter-by-letter) and choose one of 5 distinct personalities:
  - **Disordinato (Scruffy)**: A bit messy, loves snacks, sleeps in, needs extra baths.
  - **Esigente (Fussy)**: Clean freak, picky eater, drama queen if neglected.
  - **Timido (Timid)**: Shy, easily startled, needs lots of gentle reassurance.
  - **Gentile (Polite)**: Well-mannered, sweet, appreciates everything you do.
  - **Vivace (Rowdy)**: High energy, shouts in ALL CAPS, eats like a beast.
- **Feeding**: Feed your pet with over 30 culinary items: *pasta al sugo*, *pasta al pesto*, *crostata*, *cheesecake*, *cioccolato*, fresh fruits, and more.
- **Baths**: Keep hygiene high with sponges, soaps, bubble baths, shampoo, and perfume.
- **Deep Sleep & Real-Time Clock**: When left alone, the pet goes to sleep after 10 seconds to save battery. While sleeping, the ESP32 periodically ticks an internal RTC timer so that hunger and hygiene naturally tick down in real time. Wake it up anytime by pressing any button.
- **Room Customization (Arredo)**: Furnish and decorate your pet’s rooms (living room, bedroom, kitchen, bath) with armchairs, consoles, potted plants, rugs, and TVs.
- **Bacini (Kisses!)**: A dedicated affection screen where you can shower your pet with kisses. It has multi-tier response dialogues that dynamically change based on your pet's current mood, personality, hunger, and sleepiness.
- **Minigames**: currently in development.
- **Flash Memory Persistence**: All stats, personality choices, custom names, high scores, and furniture setups are saved into the ESP32's NVS (Non-Volatile Storage). Even if the battery dies completely, your pet is safe.

## BOM 

Everything was chosen to be dirt-cheap (total BOM under ~$10) and easy to assemble.
The mounting might be a bit wonky, but was chosen to minimize board dimensions given the constraints (using cheap external components, no SMD soldering as I'm uncapable).

| Component | Quantity | Description | Notes |
| :--- | :---: | :--- | :--- |
| **ESP32-C3 SuperMini** | 1 | Tiny RISC-V ESP32 development board with USB-C. Not standard from Espressif, see [here](https://github.com/sidharthmohannair/Tutorial-ESP32-C3-Super-Mini) | Mounted on the **back** (`B.Cu`) of the PCB |
| **SSD1306 0.96" OLED** | 1 | 128×64 monochrome I2C display module (4 pins). Cheap on Amazon | Mounted on the **front** (`F.Cu`) of the PCB |
| **Tactile Buttons** | 3 | 6×6 mm through-hole push buttons. The normal ones you find everywhere | Button A (Left), Button B (Center), Button C (Right) |
| **Pin Header** | 1 | 1×2 pin 2.54mm male header | Power input (5V and GND) |
| **M2 Screws / Nuts** | 4 | M2 screws (4–6mm) | For securing the PCB inside the enclosure |
| **Custom PCB** | 1 | Double-sided PCB (approx. 40 × 44 mm) | Gerber zip included in `cad/pcb/fab/` |
| **Enclosure** | 1 | 3D printed egg shell | CAD files & STLs in `cad/enclosure/` |

## Pinouts 

| Button / Bus | ESP32-C3 GPIO | Hardware Logic |
| :--- | :---: | :--- |
| **Button A** (Left) | `GPIO 3` | Active HIGH (pulls to 3.3V when pressed, internal pulldown, deep sleep wakeup enabled) |
| **Button B** (Middle) | `GPIO 1` | Active HIGH (pulls to 3.3V when pressed, internal pulldown, deep sleep wakeup enabled) |
| **Button C** (Right) | `GPIO 0` | Active HIGH (pulls to 3.3V when pressed, internal pulldown, deep sleep wakeup enabled) |
| **I2C SCL** | `GPIO 5` | OLED Clock |
| **I2C SDA** | `GPIO 6` | OLED Data |
| **Power** | `5V`, `3.3V`, `GND` | Power via USB-C or J1 header |

## Stack 

No proprietary software was used in the making of this project:

- **PCB Design**: [KiCad](https://www.kicad.org/) (Schematic, routing, 3D STEP export).
- **Enclosure**: [FreeCAD](https://www.freecad.org/) (Parametric 3D modeling and STL export).
- **Pixel Art**: [GIMP](https://www.gimp.org/) (Sprite sheet multi-layer project in `eims/data/atlas.xcf`).
- **Asset Pipeline**: Python script with [Pillow](https://python-pillow.org/) to convert bitmap sheets into packed 1-bit byte arrays with alpha masks.
- **Firmware**: Written in C with [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/latest/esp32c3/) & FreeRTOS.

Again, this was my first experience with some of these tools.
The only thing I'm 60% sure of being correct is the C code, and even that was written quickly in a couple of weeks.
Comments are available, and the code complexity is low enough to just start phreaking with it to add features. 

## Building 

### 1. Prerequisites
- **ESP-IDF v5.x** installed and configured in your shell environment. If you're hardcore go with the command line (see [here](https://docs.espressif.com/projects/esp-idf/en/latest/esp32c3/get-started/linux-macos-start-project.html#activate-using-eim-cli)), otherwise try the Arduino IDE? Didn't really try it, hit me with a mail or an issue if you get it to work on any other platforms or have problems. 
- USB-C cable to connect the ESP32-C3 SuperMini.

### 2. Build and Flash
```bash
# Clone the repository
git clone https://github.com/your-username/egg32.git
cd egg32/eims

# Set target to ESP32-C3
idf.py set-target esp32c3

# Build the firmware
idf.py build

# Flash and open serial monitor (replace port if needed)
idf.py -p /dev/ttyACM0 flash monitor
```

*(To exit the serial monitor, press `Ctrl + ]`)*

### 3. Modifying Sprites & Pixel Art
Want to draw your own sprite atlas or modify the existing one? 
1. Open `eims/data/atlas.xcf` in **GIMP** or whatever image editing application you have, you just need to be able to export `.bmp` files.
2. Modify or add your own sprites.
3. Export it as `eims/data/atlas.bmp` (24-bit or 32-bit BMP).
4. Run the python converter:
   ```bash
   cd eims/data
   python3 atlas_convert.py
   ```
5. Rebuild and flash!

## Project structure 

```text
egg32/
├── cad/
│   ├── pcb/                  # KiCad PCB project
│   │   ├── egg32.kicad_pro   # KiCad project
│   │   ├── egg32.kicad_sch   # Schematic
│   │   ├── egg32.kicad_pcb   # Board layout
│   │   ├── egg32.step        # 3D CAD model export
│   │   └── fab/              # Ready-to-order Gerbers & drills
│   │       └── egg32_rev1.zip # Drop this into JLCPCB / PCBWay / etc.
│   └── enclosure/            # FreeCAD case & 3D-printable STLs
└── eims/                     # ESP-IDF firmware project
    ├── CMakeLists.txt        # Root CMake configuration
    ├── data/                 # Graphics & asset converter
    │   ├── atlas.xcf         # GIMP master sprite atlas
    │   ├── atlas.bmp         # Exported bitmap
    │   ├── atlas_convert.py  # Python script generating atlas.h
    │   └── atlas.h           # Packed C header with sprites & fonts
    └── main/                 # Game engine & hardware drivers
        ├── egg32.c           # app_main & power management loop
        ├── display.c         # SSD1306 framebuffer & rendering
        ├── gpio.c            # Button init & sleep wakeups
        ├── time.c            # RTC monotonic timer & deep sleep
        └── game/             # Virtual pet game logic
            ├── core.c        # Lifecycle hooks (awake/update/sleep)
            ├── pet.c         # Stats decay, personalities, needs
            ├── menu.c        # Menus, room renderer, setup wizard
            ├── minigame.c    # Mini-games (Left-Right & Catch Fruit)
            ├── item.c        # Database of food, bath items & furniture
            ├── serial.c      # NVS Flash read/write persistence
            └── animation.c   # Animation sequencer & particle system
```


