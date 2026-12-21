# NOW

![NOW Project](img/MAIN.png)

## Concept

"NOW" is an artistic investigation of time, a universally familiar and profoundly enigmatic concept. Through a series of 17 unique timepieces, this project invites viewers to question and reflect on their perception and experience of time. Each watch in this collection offers a distinct interpretation, challenging traditional notions and encouraging a deeper awareness of how we experience the passage of moments.

Time is a constant partner in our lives, yet it becomes less fundamental the more we question it.  Scientific theories and philosophical inquiries alike continue to probe its mysterious dimensions, revealing complexities that resist simple understanding. "NOW" delves into these complexities by presenting time through various lenses—mortality, balance, perception, recursion, memory, and beyond. This series seeks to unravel the intricate tissue of time, examining its role as both object and subject and presenting it as an active participant in the human experience.

In exploring these multifaceted interpretations, "NOW" prompts us to consider time not merely as a linear dimension but as a dynamic force that shapes and is shaped by our consciousness. It invites viewers to look beyond the obvious, to peer through the zero, and see the world anew.

> *"If you look at zero you see nothing; but look through it and you will see the world."* — Robert Kaplan, *The Nothing That Is: A Natural History of Zero*

---

The "NOW" series consists of 17 watches, each representing a unique facet of time. The decision to create 17 pieces is intentional. As a prime number, 17 is indivisible by any other number except itself and one, symbolizing uniqueness and integrity. This mirrors the nature of time—an indivisible continuum that, despite its universal presence, remains fundamentally unique in each moment we experience.

## Setup

1. Get your copy of [Watchy](https://watchy.sqfmi.com/) hardware.
2. Install [Arduino IDE](https://www.arduino.cc/).
3. Follow this [instruction](https://watchy.sqfmi.com/docs/getting-started) for installing required libraries. Do not use the latest version of the libraries, as it may fail to compile.
    - I am using version 3.1.1 of the ESP32 board, but they suggest using 2.0.18.
    - And version 1.4.9 of the Watchy library.
4. Follow the instructions for each watch to adjust settings if needed.

## Related Repositories

| Part | GitHub | Local Folder | Key Paths for Watchfaces |
| --- | --- | --- | --- |
| **Firmware (this repo)** | [Ajasra/NOW](https://github.com/Ajasra/NOW) | `F:\01_PROJECTS\331_NOW\arduino` | `XX_Name/Now_XX/`, `XX_Name/img/`, `XX_Name/README.md` |
| **p5.js Studio Simulator** | [Ajasra/NOW_p5_preview](https://github.com/Ajasra/NOW_p5_preview) | `F:\01_PROJECTS\331_NOW\p5\studio` | `faces/XX_name.js`, `index.html`, `tests/`, `WATCHFACE_PROTOCOL.md` |
| **Live Exhibition Website** | [Ajasra/now.vasily.onl](https://github.com/Ajasra/now.vasily.onl) ([now.vasily.onl](https://now.vasily.onl)) | `D:\01_GIT\02_SITES\now.vasily.onl` | `lib/models.ts`, `lib/watchy-engine/faces/XX_name.ts`, `lib/watchy-engine/index.ts`, `public/projects/X/` |

When adding or updating a watch face, keep the geometry, `defaultDarkMode`, images, year, and description synced across all three repos.

### Models
0. [Substrate](00_Substrate/) / 2024
1. [Feeling Alive](01_FeelingAlive/) / 2024
2. [Balance](02_Balance/) / 2024
3. [Sagacity](03_Sagacity/) / 2024
4. [Aion](04_Aion/) / 2024
5. [Agential Cut](05_AgentialCut/) / 2025
6. [Re-Entry](06_Re-Entry/) / 2026
7. ...
8. ...
9. ...
10. ...
11. ...
12. ...
13. ...
14. ...
15. ...
16. ...
17. ...

## License

This project is licensed under the MIT License.

The MIT License is a permissive open source license that allows for reuse, modification, distribution, and private use with minimal restrictions. It only requires that the original copyright notice and permission notice be included in all copies or substantial portions of the software.

---

*NOW Project - Exploring the dimensions of time through digital art and wearable technology*
