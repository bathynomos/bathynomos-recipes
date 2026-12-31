# What was tried

BathynomOS does not install recipes yet. On 2026-12-23, each one was laid out by a script as ADR 0041 says, then started in a sandbox with the mounts of the ADR and part of the packages of BathynomOS's image of 2026-12-20. Three things differ from BathynomOS: the pictures were drawn by software, the controller was a simulated Xbox 360 one, and the environment told SDL to use Wayland and to read the controller without the keyboard focus.

For the first three, the controller was tried before the recipes were written, on the same releases laid out by hand. Started from the recipe, they were only seen to open.

| Recipe | Started from the recipe | With the controller, laid out by hand | Not tried |
|---|---|---|---|
| `diablo` | Yes, with the free demo | From the title to the village, with a new character | The full game |
| `supertuxkart` | Yes, up to the menu | Menus and driving, in the story mode | A whole race; the actions of the recipe |
| `morrowind` | Yes, with OpenMW's free template, its files renamed as the game's | Menus, walking and looking, in the template | The game itself and its add-ons |

The next ones were started from the recipe, then played with the controller, with the console in French and the sound recorded.

| Recipe | Played | Not tried |
|---|---|---|
| `heroes-2` | With the free demo, given an empty `HEROES2.EXE`: a new game, a hero moved on the map, a save, in French | The full game and its add-on; a town; a battle; loading a save; the videos; a second start |
| `doom`, `doom-2` | With the files of Freedoom renamed as the game's: menus, playing, quitting | The games' own files |
| `freedoom-1`, `freedoom-2` | Menus, playing; a save in Phase 1 | Loading a save; a whole level |
| `beneath-a-steel-sky` | The introduction, the first room, a save made and loaded, in French | The other languages |
| `flight-of-the-amazon-queen` | The introduction, the first rooms, a save made and loaded | A whole chapter |
| `moonlight` | From a first start, with Sunshine on the same machine: the computer found by its announcement, paired with the code shown, a stream shown and closed, the settings, quitting | A computer elsewhere on the network; the sound of a stream; decoding by a graphics card |
| `portablemc` | In parts, on 2026-12-31: the code to sign in, asked from Microsoft; the game's own demo, started by the screens with an expired session, without a network and with one that answers nothing; its menus, walking and the pause menu, in French | A sign-in up to its end, and so the full game; loading a world; playing with others; the sound; the whole recipe in one go |

Not tried for any of them: a graphics card, the frame rate, a real controller, and BathynomOS itself. The sound and French were not tried either for the first three.

## Known limits

- **SuperTuxKart** calls every player "Player": it reads the name from its own file only. Its official build brings an SDL that cannot draw on Wayland, so the recipe adds Arch Linux's.
- **Morrowind** ended at once in a borderless window of the default size, 800x600. The recipe gives 1920x1080, whatever the screen. It also adds three X libraries of Arch Linux, which the official build needs and does not bring, and counts on BathynomOS's image for `libX11` and `libXext`.
- **Heroes of Might and Magic II**, as GOG sells it, keeps its videos in a CD image, which the recipe does not open: the game has none.
- **Doom, Doom II and Freedoom** have menus in English only, whatever the console's language.
- **Beneath a Steel Sky** has French texts and English voices. It and **Flight of the Amazon Queen**, in English only, are played with a pointer that the left stick moves.
- **Moonlight** finds the computers of the local network by itself. Adding one by its address, or renaming it, needs BathynomOS's on-screen keyboard, which was not tried. A stream is closed with Start, Back, LB and RB held together. It asks for 1080p at 60 frames per second until its settings say otherwise, and does not play in HDR. It does not start until BathynomOS's image has the VA-API library, which was added by hand for the trial.
- **PortableMC, a launcher for Minecraft** needs the Internet for its first start, to sign in and to download about 600 MB for each player. Then it plays offline. Its version is the one of the recipe, which the controller support follows. A crash of its Java is not reported as one: PortableMC gives it the status of a normal end.
