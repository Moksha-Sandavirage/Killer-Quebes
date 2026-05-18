# 🎯 Killer Quebes

A 3D marble-shooting arcade game built with the TL-Engine, developed as part of a Gaming Concepts module.

---

## 📖 About

Killer Quebes is a first-person-perspective arcade game where the player fires a marble at a grid of blocks, aiming to destroy them all before they advance too close. Blocks require two hits to destroy and the marble bounces off barriers and blocks, rewarding strategic aiming.

---

## 🎮 Gameplay

- Aim your marble using the **Z** and **X** keys
- Press **Space** to fire
- Blocks turn **red** after the first hit and are **destroyed** on the second
- The marble bounces off side barriers and blocks
- The game ends when **all blocks are destroyed**

---

## 🕹️ Controls

| Key       | Action              |
|-----------|---------------------|
| `Z`       | Aim left            |
| `X`       | Aim right           |
| `Space`   | Fire marble         |
| `Escape`  | Quit game           |

---

## 🧱 Features

- **Two-hit block destruction** — blocks change skin on first hit, disappear on second
- **Wobble animation** — blocks oscillate vertically as they advance toward the player
- **Barrier bounce** — left and right barriers deflect the marble back into play
- **Aim locking** — aiming is clamped to ±60° to keep shots fair
- **State machine** — clean game loop driven by `READY → FIRING → CONTACT → OVER` states
- **Skinned models** — marble, blocks, floor, and barriers all use custom textures

---

## ⚙️ Technical Details

| Property         | Value              |
|------------------|--------------------|
| Engine           | TL-Engine (kTLX)   |
| Language         | C++                |
| Block grid       | 2 rows × 10 blocks |
| Block spacing    | 3.0 units gap      |
| Marble radius    | 2.0 units          |
| Max aim angle    | ±60°               |
| Collision type   | Sphere-to-AABB     |

Collision detection uses a **sphere-to-axis-aligned bounding box (AABB)** algorithm — the closest point on each block face is found and compared against the marble's radius.

---

## 📁 Project Structure

```
├── main.cpp              # All game logic
└── Media/
    ├── Floor.x
    ├── Skybox_Hell.x
    ├── Cube.x
    ├── Sphere.x
    ├── Arrow.x
    ├── Barrier.x
    ├── Dummy.x
    ├── Neptune.jpg
    ├── Mars.jpg
    ├── tiles_green.jpg
    ├── tiles_red.jpg
    ├── rough_mud.jpg
    ├── CueWood.jpg
    └── barrier2.jpg
```

---

## 🚀 Getting Started

### Prerequisites

- [TL-Engine](http://www.tl-engine.com/) installed
- Visual Studio (or compatible C++ IDE)
- Media assets in the expected path

### Setup

1. Clone this repository
2. Open the project in Visual Studio
3. Update the media folder path in `main()` to match your local setup:
   ```cpp
   myEngine->AddMediaFolder("YOUR\\PATH\\TO\\Media");
   ```
4. Build and run

---

## 👤 Author

**Moksha** — Gaming Concepts Module, UCL  
Student ID: G21363582
