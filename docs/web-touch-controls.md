# Touch controls of the web client

On a phone the web page draws the play screen's controls (stick, attack, two skills, two potions, chat, menu) as HTML
over the canvas and drives the client through exported functions. The page's side is `public/touch/` in the
`open-mu-browser-proxy` repository; this is the client's side.

HTML rather than RmlUi because each finger is an event of its own there: the client turns the canvas's touches into one
mouse, so a finger on the stick and another on a button could not work together.

## The parts

| Part | What it does |
|---|---|
| `GameLogic/Automation/PadController` | Plays the hero: walks by the stick, picks the target, attacks, casts, picks up. Once a frame, before `MoveHero()`. |
| `GameLogic/Automation/PadSlots` | The three buttons' rules: held, tapped, on AUTO, whose turn it is. No game state, so it has tests (`test_pad_slots`). |
| `GameLogic/Automation/Nearby`, `Talk` | The nearest monster, NPC and drop; talking to an NPC without a click. |
| `Engine/Object/Movement/WasdWalk` | `SetPadWalk()`: the stick walks as the walking keys do. |
| `UI/HUD/TouchHud` | A `UiExtension` that hides the client's own HUD, target bar and hover hints while the page draws them. |
| `UI/Chat/MessageFeed` | The chat and system messages as they came, for the page's chat. |
| `UI/HUD/WebTouchControls.cpp` | The exports that act. |
| `UI/HUD/WebTouchState.cpp` | The exports that answer, as JSON. |

## Fighting

- The target is the nearest living monster within 9 tiles, never a player. It stays the target until it dies, goes out of
  sight, or the hero walks away from it.
- With no finger on the stick the hero walks up to the target. With one on it, a pressed button strikes only what is
  already in range, and a button on AUTO waits.
- A monster no path reaches is passed over for 3 seconds.
- Buffs and heals (`type` `buff` or `friendly` in `Skills.json`) are cast on the hero; on AUTO, every 20 seconds.
- While the MU Helper runs, the buttons do nothing.

## The exports

| Export | |
|---|---|
| `MuWeb_TouchEnable(on)` | The page draws the controls. |
| `MuWeb_TouchStick(forward, strafe)` | Each -1..1, as the camera looks. |
| `MuWeb_TouchAssign(button, skill)` | Button 0 to 2; skill 0 is the plain attack. |
| `MuWeb_TouchHold(button, held)`, `MuWeb_TouchAuto(button, on)` | |
| `MuWeb_TouchReleaseAll()` | Also stops AUTO. |
| `MuWeb_TouchDrink(potion)` | 0 life, 1 mana. |
| `MuWeb_TouchInteract()` | Talks to the NPC, or picks up the drop, that the state's `action` names. |
| `MuWeb_TouchHelper()` | Starts or stops the MU Helper. |
| `MuWeb_TouchWindow(window)`, `MuWeb_TouchCloseWindows()` | |
| `MuWeb_TouchZoom(percent)` | The nearest rung of `Data/Camera/PlayerZoom.json`; below 100 shows more. |
| `MuWeb_TouchSay(text, whisperTo, channel)` | |
| `MuWeb_TouchState()`, `MuWeb_TouchSkills()`, `MuWeb_TouchMessages(after)` | JSON. |

Which potions AUTO drinks, and at what share of life or mana, is the page's: it asks for the state ten times a second.
