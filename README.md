# Leaf Menu

A mod menu for **Animal Crossing: New Leaf - Welcome amiibo** (3DS). It opens inside the game and looks like a part of it, in the
language of your game.

Place items and trees, paint the grass, walk over rivers and roofs, or speed up the game. While you play online, it also protects
you from other players who try to crash your game. New versions install themselves, if you want.

| | |
|:---:|:---:|
| <img src="images/main-menu.png" width="320" alt="The main menu with the folders Player, Town and Game"><br>The menu | <img src="images/place-items.png" width="320" alt="Pictures of trees to choose from"><br>Place Items |
| <img src="images/builder.png" width="320" alt="The builder with a tree, three sizes and the buttons Place, Copy and Remove"><br>The builder | <img src="images/edit-grass.png" width="320" alt="Five kinds of grass, three sizes and the buttons Paint and Copy"><br>Edit Grass |

## Install

You need a 3DS with [Luma3DS](https://github.com/LumaTeam/Luma3DS). **Make a backup of your save first:** some entries change your
town for good.

1. Unpack `leaf-menu-<version>.zip` to the root of your SD card, so that its folder `luma` lands on the one that is there.
2. Hold **SELECT** while you turn on the console, and turn on *Enable game patching*.
3. Start the game. The title screen shows "Leaf Menu" and its version.
4. Load your town and press **SELECT** to open the menu.

One .zip is for all versions of the game: America, Europe, Japan and Korea, with update 1.5 or as *Welcome amiibo*.

- Do not run another plugin (.3gx) at the same time. The game can crash, and the menu warns you about it.
- **Remove:** delete the folder of your game in `luma/titles` (the title IDs are [below](#build)). If you have other mods for the
  game, delete only the files that are also in the .zip. Your settings and favorites are in the folder `leaf-menu`.

## Update

When there is a new version, a window on the title screen asks you. Pick *Get it*: the menu downloads the update, installs it and
restarts the game. Pick *Later*, and it asks again the next time you start the game.

- Your town, your settings and your favorites stay as they are.
- The console needs the internet. The menu only asks GitHub for the newest version and sends nothing about you or your town.
- Every update is signed. The menu checks it before it replaces anything, so only a real version of Leaf Menu gets installed.
- You do not want this? Turn off *Updates* under *Game*. You can always unpack the new .zip over the old one instead.
- If the menu is gone because the console went off during an update, unpack the .zip again.

## What it can do

Every entry has a help text on the upper screen.

### Player

| | |
|---|---|
| **Walk Over Objects** | Walk over roofs and water and through trees and furniture. Rooms keep their walls. |
| **Stack Items** | Fruit, turnips and paper you pick up go onto a stack in your pockets, even when they are full. Bells go into the wallet first. |
| **Money** | Enter the Bells in your wallet, your savings, your medals and your MEOW Coupons. |
| **Town Census** | A third page in your TPC with 79 numbers about what you did in town. The game counts them but never shows them. |
| **Development Permit** | Get the permit at once. If you still live in a tent, you pick a roof and your house is built too. |

### Town

| | |
|---|---|
| **Place Items** | Trees, flowers, bushes, rocks, fruit, tools and your designs as pictures, with a search and favorites |
| **Place Anywhere** | Drop, plant and build where the game says no: at doors, in rivers, on paths |
| **Edit Grass** | Paint how worn the grass is, or change the whole town |
| **Preserve Grass** | The grass neither wears off nor grows back. |
| **Preserve Items** | Items in front of doors or in the river stay there. |
| **Plants Grow Anywhere** | Trees, bushes and bamboo grow in any place instead of wilting. |
| **Keep Tree Size** | Young trees, cedars, palms and bamboo stay as small as they are. |
| **Keep Bush Size** | Young bushes stay as small as they are. |
| **Protect Flowers** | Flowers do not break when you run over them, in your town also not under visitors. |
| **Shops Always Open** | The shops are open day and night (not for your visitors). |
| **Turnip Price** | What you get for a turnip, one price for the whole week |
| **Local Fruit** | Choose which fruit counts as local. |
| **Grass Shape** | Triangles, circles or squares |

### Villagers

| | |
|---|---|
| **Nobody Moves Away** | No villager gets the wish to move away. Who has packed already still leaves. |
| **Nobody Moves In** | Only villagers you invite move in. |

### Game

| | |
|---|---|
| **Date and Time** | Set the clock of the game in its own window. On another day the game saves and starts that day. |
| **Fast Game** | The game runs up to twice as fast (at normal speed with other players). |
| **Fast Text** | In a talk, the whole page is there at once. |
| **Updates** | Looks for a new version of the menu on the title screen, see [Update](#update). |

### Crash Protection

It checks what other players send you and removes what would crash your game: impossible moves, broken data, unknown items and
badges. Everything is on from the start.

### Pretendo

The menu makes the game fit to the servers of [Pretendo](https://pretendo.network), so that you can visit friends and go to the
island. Your console still needs the usual setup of Pretendo.

## Place Items and Edit Grass

A tap on a picture in *Place Items* puts the item next to you. The button with the squares opens the builder. There, and in
*Edit Grass*, you move a square over the ground:

| button | Place Items | Edit Grass |
|---|---|---|
| **Circle Pad** or **+Control Pad** | move the square | move the square |
| **A** | place | paint |
| **X** | remove | |
| **Y** | copy what is there | copy the grass that is there |
| **L** | next favorite | next kind of grass |
| **R** | size: 1x1, 3x3 or 5x5 | size: 1x1, 3x3 or 5x5 |
| **B** | back | back |
| **SELECT** | close | close |

## Build

You need [devkitARM](https://devkitpro.org), [CMake](https://cmake.org) 3.24 or newer, [Ninja](https://ninja-build.org) and
[Python](https://www.python.org) 3. No file of the game is needed.

```
cmake --preset default
cmake --build --preset default
```

The result is `build/default/leaf-menu-<version>.zip`. CMake downloads
[leaf-menu-framework](https://github.com/RedShyGuy/leaf-menu-framework), which has the menu itself, the windows and the loader. If
its repository lies beside this one, that folder is used instead.

GitHub also builds every push by itself: the .zip is in the run under *Actions*. It is only for testing.

For a release on GitHub, `cmake --preset release` and `cmake --build --preset release` make the folder `build/release/release`: the
.zip and the signed files that the menu downloads for its update. Only the owner of the private key can do this. The tag is
`v<version>`, and all files of the folder belong to the release.

To build for one version only while you try things: `cmake --preset default -DLEAF_TITLES=0004000000086300`

| | with update 1.5 | *Welcome amiibo* |
|---|---|---|
| America | `0004000000086300` | `0004000000198E00` |
| Europe | `0004000000086400` | `0004000000198F00` |
| Japan | `0004000000086200` | `0004000000198D00` |
| Korea | `0004000000086500` | `0004000000199000` |

| folder | |
|---|---|
| `src` | the code: `dMenu.cpp` has the pages of the menu, each folder the entries of one topic |
| `assets/Str` | the texts in 7 languages |
| `config` | for each version of the game: addresses of its functions, and the places where it is changed |
| `game` | headers of the game that the framework does not have |
| `images` | the pictures of this page |

No file of Nintendo is in this repository or in the .zip. This project does not belong to Nintendo.

## License

[PolyForm Noncommercial 1.0.0](LICENSE.md): you may use, change and share it, but not make money with it.

*Developed with AI **assistance**. Designed, thoroughly reviewed and tested by me.*
