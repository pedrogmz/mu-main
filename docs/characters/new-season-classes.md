# Classes of later seasons

The client knows three classes from seasons after Season 6, each with three evolutions:

| Class | Second class | Third class | Server numbers | Unlock bit |
|---|---|---|---|---|
| Grow Lancer | Mirage Lancer | Shining Lancer | 28 / 30 / 31 | `0x10` |
| Rune Wizard | Rune Spell Master | Grand Rune Master | 32 / 34 / 35 | `0x20` |
| Illusion Knight | Mirage Knight | Illusion Master | 36 / 38 / 39 | `0x40` |

The server numbers follow OpenMU's rule `base * 4 + step` (first class + 0, second + 2, third + 3).
The server has to send them unshifted: OpenMU does this for clients from version 106.3 on, both when a
character is created and when a class quest is completed.

## Creating a character

The creation window shows a button for each of the ten classes. A class with an unlock bit can be
picked only when the account has the bit. OpenMU sends the bits with the character list, and the
unlock plug-ins set them:

- **Grow Lancer:** once the account has a character of level 200.
- **Rune Wizard** and **Illusion Knight:** from level 1, so they are always open.

The Rage Fighter has a bit (`0x08`) as well. The client now honours it, as it does for the Magic
Gladiator, Dark Lord and Summoner bits.

Start stats (strength / agility / vitality / energy):

| Class | Stats |
|---|---|
| Grow Lancer | 30 / 30 / 25 / 24 |
| Rune Wizard | 13 / 18 / 14 / 40 |
| Illusion Knight | 25 / 28 / 15 / 10 |

## Bodies

Each form has a skin of its own (`SKIN_CLASS_GROWLANCER` = 21 to `SKIN_CLASS_ILLUSIONMASTER` = 29, after the 21
Season 6 forms), so its unequipped body parts have their own model slots. The parts are the season 22 files
`HelmClass`, `ArmorClass`, `PantClass`, `GloveClass` and `BootClass` with these numbers, read from
`Data/Player/NewClasses/` with their textures:

| Class | First | Second | Third |
|---|---|---|---|
| Grow Lancer | `08` | `08` (there is no second body) | `308` |
| Rune Wizard | `09` | `209` | `309` |
| Illusion Knight | `14` | `214` | `314` |

Those files are not published with this repository. The web build packs them from a folder next to the
checkout, `kryon-client-private-data/Data` (`build-wasm.ps1 -PrivateData` names another one). A part whose file
is missing shares the model of its *stand-in*'s part, so without the folder the classes look as before: the Grow
Lancer as the elf, the Rune Wizard as the summoner, the Illusion Knight as the dark knight (and their second and
third classes as the stand-in's). The stand-in also still gives the size. The bodies share the Season 6 action set
for their movement: the Season 22 player file adds the actions of the later skills, not actions of the bodies.

Their portraits in the Kryon theme's character lists come from that folder too
(`Interface/RmlUi/themes/kryon/portraits/`), as they are pictures of those models.

## Skills and items

The attack skills of the classes are entries of `Data/Skills/Skills.json`, with their class
requirements in the `growLancer`, `runeWizard` and `illusionKnight` columns. Their `castType`
tells the client how to send them: a direct skill goes to its target, an area skill to its tile, where
the server spreads it. A master skill of these classes that is cast (`"useType": "masterTreeCast"`) takes the
place of its base skill and is sent the same way, by its own `castType`. Until the Season 22 actions are
wired, the body plays the closest Season 6 action of the class (a spear swing, a staff cast or a sword swing).
The set data only has columns for the seven Season 6 classes, so the new classes get no set mastery options.
The item data has a column for each of them (`growLancer`, `runeWizard`, `illusionKnight` in
`classRequirements`, `MAX_ITEM_CLASS`); the `.bmd` item files keep seven.

### Skill sounds and effect files

Each skill of these classes names the sound its cast plays in `castSound` (see
[skill-data.md](../skill-data.md)); the sounds are `SOUND_GROWLANCER_*`, `SOUND_RUNEWIZARD_*` and
`SOUND_ILLUSIONKNIGHT_*` in `Data/Audio/SoundFiles.json`, in the Sound Editor under
**Skills > Grow Lancer / Rune Wizard / Illusion Knight**. Wild Breath, Runic Spear, Burst and Haste have no
sound of their own in the client data, so they play none. The sound files (`Data/Sound/GrowLancer`,
`Data/Sound/RuneMage`, `Data/Sound/IllusionKnight`) and the effect models and textures of the skills
(`Data/Effect/GrowLancer`, `Data/Effect/RuneMage`, `Data/Effect/IllusionKnight`) are not in this
repository: they come with the game data of these classes. Without them the skills are silent and
show no effect. Two sounds come later than the cast, from a `sound` part of the visual: the impact of Spin Step
(`SOUND_GROWLANCER_SPIN_STEP_HIT`) and the explosion of Magic Pin (`SOUND_GROWLANCER_MAGIC_PIN_EXPLODE`). The hit
sounds of the other two classes are not used yet.

The skills' effects are data: each skill names a visual in `castVisual`, and the visuals in
`Data/Skills/SkillVisuals.json` say which models, sprites and particles show
([skill-data.md](../skill-data.md#skill-visuals)). The Grow Lancer's eleven skills have visuals: Spin Step,
Circle Shield, Obsidian, Magic Pin, Clash, Harsh Strike, Shining Peak, Wrath, Breche, Oversting and Wild
Breath. So do the Rune Wizard's six: Magical Shot, Magic Arrow, Plasma Ball, Lightning Storm, Runic Spear and
Rune Phrase. In Magical Shot, Magic Arrow, Plasma Ball and Runic Spear, a projectile flies to the target
(`travel`). The Illusion Knight's five have visuals too: Charge Slash, Wind Glaive, Blade Storm, Illusion
Avatar and Illusion Blade. Illusion Avatar shows the class's phantom (`Monster411.bmd`) behind the caster.
They are built by hand from the class's effect files: the original client draws them in its own code, which is
not data. So they look like the originals, not the same. The caster still plays a stand-in body animation.

The Grow Lancer's visuals use the models, colours and sizes of the original client. These things differ:

- The original plays the second phase of Spin Step and Magic Pin as skills of their own (280 and 281), which the
  server doesn't have. Here it is parts with a `delay`.
- An area skill reports the caster's own tile, so the impact of Spin Step shows a fixed distance in front of the
  caster.
- The times, places, sizes and fades of the models of Harsh Strike, Spin Step, Magic Pin, Clash, Shining Peak and Wrath
  follow the official Season 22 client. The first three and Shining Peak wait for a key of its animation, so their
  delays shorten with the attack speed (`attackSpeedUp`). The caster plays another animation here, so the effect and
  the swing don't meet exactly. The streaks and sprites of these skills follow the official client too, except the
  explosion at Magic Pin's target and the flash of Spin Step's first blow, which are chosen by eye.
- Breche, Oversting and Wild Breath also show at each target they hit (`hitVisual`), once the server has sent the
  targets (packet BF 0A, at most 32). In Oversting a sweep of light goes from target to
  target. The original colors it by how many targets are left; here it has the violet of the last one, and its pieces
  start where they do for a target three tiles away.
- The ground, flames, rays and sparks of Breche and Wild Breath, all of Circle Shield and Obsidian, and the pieces of
  Oversting's sweep follow the official Season 22 client. The two meshes of Obsidian's light have a color each there and
  share one here.

The server reports a master skill by its own number, so the Grow Lancer's name the visual and the sound of their
base skill: 540 and 543 (Spin Step), 541 and 544 (Harsh Strike), 545 (Obsidian), 546 (Magic Pin), 547 (Breche)
and 556 (Wrath).

### Glowing meshes of the items

The Season 22 weapons, shields, cloaks and wings carry their glow as extra meshes with
textures on black (`*_glow*`, `gra`, `flareBlue`, `lightning`, ...), and some carry a fire as a
strip of frames (`fire_16frame`, `fire_15f_blue`, `fire_sq`, 4 by 4 frames). The model file does
not say how a mesh is blended, so their model entries name a render style that draws those meshes
glowing:

- `glowingMeshes` draws the item's `otherMeshes` plainly and its `glowMeshes` glowing:
  `"renderStyleValues": {"glowMeshes": [2], "otherMeshes": {"allBut": [2]}}`.
- `bloodBlade` (sword 0/104) and `cloakOfDeath` (cloak 12/176) also step their fire meshes
  through the frames of the texture, 20 a second (the Cloak of Sacrifice's fires use their first
  12 frames, since the last row of `fire_sq` and `fire_15f_blue` is not full).

The same meshes are listed in the entry's `noneBlendMeshes` too. Otherwise the level glow (the
chrome and metal passes from +7 on, and the excellent glow) paints over them, and a glow mesh
shows as a solid, opaque blade or a flat fire strip. A cloak has no level glow, but its entry lists
the meshes too, so all these entries follow the same rule.

A mesh whose texture name ends in `_R` glows without a style, through the texture's name.

## Class quests

The quest data has columns only for the Season 6 classes as well. The new classes read the column of
the class whose quest items they bring, which is what OpenMU asks of them:

- **Grow Lancer** and **Illusion Knight:** the dark knight's (Broken Sword).
- **Rune Wizard:** the dark wizard's (Soul Shard of Wizard).

So they get their second class from Priestess Sebina at level 150, the hero status from Marlon at
level 220, and their third class from Apostle Devin at level 400, like the dark knight and dark wizard.
The dark knight's combo quest (Secret of the Dark Stone) is not offered to them.
