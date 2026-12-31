# Skill data

The skills the game knows are data in `Data/Skills/Skills.json`, loaded at
start into the skill table; a problem in the file stops the game with a
message that names the entry and the field. The file replaces
`Skill_<lang>.bmd`. The skill editor (**Windows > Skill Editor**) saves it.

## The file

```json
{
  "formatVersion": 1,
  "skills": [
    {
      "number": 1,
      "displayName": {"en": "Poison", "es": "Veneno", "pt": "Veneno"},
      "requirements": {"level": 30},
      "energyPerLevel": 100,
      "damage": 12,
      "mana": 42,
      "distance": 6,
      "classRequirements": {"darkWizard": 1, "magicGladiator": 1},
      "type": "debuff",
      "masteryType": "poison"
    }
  ]
}
```

The entries are sorted by number. A field whose value is 0 is left out.

| Field | Meaning |
|---|---|
| `number` | The skill number the server sends (1 to 65534; 65535 is the packets' "no skill"). The table has a row for every number up to the highest one in the file; a number without an entry reads as an empty row and is no skill. |
| `name` | Optional: the name other data uses for the skill, letters and digits, used once. |
| `displayName` | The name, in every language the game has; a language without one shows the English. A name longer than 49 letters is cut. |
| `requirements` | What the hero needs to use the skill, named as the items name them: `level`, `strength`, `dexterity`, `leadership` and, for a skill without a `level`, `energy`. |
| `energyPerLevel` | For a skill with a `level`: the factor the energy it needs grows with: 20 + factor × level × 4 / 100 (10 + ... for a Dark Knight, × 3 / 100 for Summon Explosion and Requiem). Only with a `level`. |
| `damage` | The skill's damage; for a brand skill, how many seconds the skill it gives can be used. |
| `mana`, `abilityGauge` | What a cast costs: mana and AG. |
| `distance` | The range, in tiles. |
| `delay` | The cooldown, in milliseconds. |
| `masteryType` | The element whose set options raise the skill's damage: `ice`, `poison`, `lightning`, `fire`, `earth`, `wind` or `water`; left out for none (`none` is not a name). |
| `useType` | `master` a master skill, `brand` a brand, `masterTree` a master tree skill, `masterTreeCast` a master tree skill that is cast (`SKILL_USE_TYPE_*`); left out for a normal skill (`normal` reads the same). |
| `killCount` | The kills a guild or Illusion Temple skill costs. |
| `classRequirements` | The classes that learn the skill and the class stage they need, by class: `darkWizard`, `darkKnight`, `fairyElf`, `magicGladiator`, `darkLord`, `summoner`, `rageFighter`, `growLancer`, `runeWizard`, `illusionKnight`. A class that is left out can't learn it. |
| `type` | `buff`, `debuff` or `friendly` (`eTypeSkill`); left out for an attack (`attack` reads the same). |
| `castType` | The server's skill type, which picks the packet an attack skill sends: `area` an area skill, `areaTarget` an area skill that hits its explicit target; left out for a direct hit (`direct` reads the same). A buff ignores it. |
| `aimsAtTile` | `true` for an area skill that strikes the tile it was aimed at: the packet carries that tile, the server hits around it and the `castVisual` has it as its target. Left out (`false`), the packet carries the caster's tile. Only with `"castType": "area"`; anything else stops the game. |
| `castSound` | The sound every player near the caster hears when the server says the skill was cast (packets 0x19 and 0x1E), by its `SOUND_` name in `Data/Audio/SoundFiles.json`: `"castSound": "SOUND_GROWLANCER_WRATH"`. The game loads these sounds right after the skill table. A name that is no `SOUND_` id stops the game. Left out for none: the skills of the original classes play their sounds from their own code. |
| `castVisual` | What players see when the server says the skill was cast (packets 0x19 and 0x1E): the name of a visual of `Data/Skills/SkillVisuals.json` ([Skill visuals](#skill-visuals)), `"castVisual": "glWrath"`. A name that is no visual of that file stops the game. Left out for none. |
| `hitVisual` | What players see at each target the server says the skill hit (packet BF 0A, which carries the targets of one attack): the name of a visual of the same file, `"hitVisual": "glBrecheHit"`. It adds to the `castVisual`. A name that is no visual of that file stops the game. Left out for none: the packet then shows the Chain Lightning ray. The server sends the packet only for the skills it lists (OpenMU: Chain Lightning, Breche and its strengthener, Oversting, Wild Breath, Lightning Storm, Runic Spear and its strengthener, Rune Phrase, Charge Slash and Wind Glaive with their master skills, Blade Storm, for each strike of Plasma Ball, and for each arrow of Magic Arrow and its master skills), so a new skill with a `hitVisual` needs a change there too. |
| `buff` | The buff the skill casts, by buff number (`Data/Buffs/Buffs.json`); a master skill without one casts the buff of the base skill it builds on. Left out for none. |
| `damageType` | The kind of damage the server computes for the skill, by OpenMU's names (`DamageType`): `physical`, `wizardry`, `curse` or `fenrir`; left out for none (`none` reads the same). The skill tooltip picks its damage line by it (see below). |
| `icon` | The icon the HUD draws: `{"atlas": "skill2", "column": 3, "row": 8}`, an atlas (`skill1`, `skill2`, `skill3`, `command`: 12 x 9 cells; `master`: 25 x 18) and a cell. Left out, the HUD picks the icon by its rule for the skill number. |

A master skill's place in the master skill tree (its rank, the skill it builds on and its icon) is in
`Data/Skills/MasterSkills.json`.

### The tooltip's damage line

The skill tooltip shows a damage line from one of two formulas:

- **Wizardry damage**: the hero's wizardry damage (energy / 9 to energy / 4, with the items' bonuses) plus the
  skill's damage (its `damage` to 1.5 × `damage`). For the Summoner's curses, the curse damage instead.
- **Skill damage**: the hero's attack damage plus the skill's damage.

A `wizardry` skill shows the wizardry damage and a `physical` skill the skill damage, whichever class uses it, also
a class that gets the skill from an item (a weapon, the Dinorant). Every other skill shows the line of the hero's
class: wizardry damage for the Dark Wizard and the Summoner, skill damage for the other classes. Plasma Storm
(`fenrir`) adds a line of its own, from the hero's stats: below the wizardry damage for the Dark Wizard and the
Summoner, alone for the other classes. The lines are the skill's base damage: the server's multipliers (the staff
rise, a class's skill multiplier) are not in them.

The original client chose the line by the hero's class for every skill. So the Magic Gladiator's wizardry skills
(Evil Spirit, Gigantic Storm, Lightning, ...) showed its attack damage, though the server computes them as wizardry,
and the physical skills a Dark Wizard or a Summoner gets from an item (the slashes of early weapons, the Dinorant's
Fire Breath) showed its wizardry damage.

The shipped `damageType`s are OpenMU's (Season 6). Left out are four Magic Gladiator master skills OpenMU defines
without a master skill definition (Ice Mastery, Earth Prison and its strengthener, Gigantic Storm Strengthener),
whose type there is doubtful.

A number or a name used twice, an unknown class, a value out of its field's range or a
field of the wrong form stops the game. A field the game doesn't know, a text in
a language the game has no texts in and a name longer than 49 letters (it is
cut) are warnings. All of them go to the log and show in the editor's Data Checks
(area **Skills**, [dev-editor.md](dev-editor.md#data-checks)).
## Skill visuals

`Data/Skills/SkillVisuals.json` holds what a skill's cast shows. A skill picks one with `castVisual`, for its cast,
and one with `hitVisual`, for each target it hit. Every player near the caster sees them, whoever casts the skill. The file has three lists:

```json
{
  "formatVersion": 1,
  "models": [
    {"name": "glWrathRing", "file": "Effect/GrowLancer/gl_wratha01.bmd"}
  ],
  "textures": [
    {"name": "glBrecheRing", "file": "Effect/GrowLancer/gl_breche_ring.jpg"}
  ],
  "visuals": [
    {
      "name": "glWrath",
      "parts": [
        {"model": "glWrathRing", "follow": true, "offset": [0, 0, 5], "spin": [0, 0, 120], "scale": [0.1, 0.4], "alpha": [1, 0], "glow": true},
        {"sprite": "glBrecheRing", "at": "target", "duration": 0.6, "scale": [0.5, 3]},
        {"ground": "glBrecheRing", "follow": true, "spin": [0, 0, -360], "scale": 7.5, "alpha": [1, 0]},
        {"sound": "SOUND_GROWLANCER_SPIN_STEP_HIT", "at": "target", "delay": 0.3},
        {"particle": "spark", "count": 10}
      ]
    }
  ]
}
```

`models` and `textures` name the files the visuals draw: a `.bmd` model, or an image, under `Data`, with `/` between
folders. The game loads them at start. A file that is missing is logged, and the parts that use it draw nothing; the
other parts still show. The game has room for 256 models.

A visual used as a `hitVisual` plays once for each target. Its optional `hitDelay` (seconds, from 0 to 60; 0 when left
out) makes each target's parts start that much later than those of the target before, in the order the server sends
them. With parts at `"previous"` that `travel`, an effect jumps from target to target, as in Oversting:

```json
{
  "name": "glOverstingHit",
  "hitDelay": 0.12,
  "parts": [
    {"model": "glShork2", "at": "previous", "travel": true, "duration": 0.2, "glow": true},
    {"sprite": "glPinStar", "at": "target", "follow": true, "delay": 0.2, "scale": 0.5}
  ]
}
```

A visual's optional `attackSpeedUp` (0 or more; 0 when left out) shortens the `delay` of its parts as the hero's attack
speed grows: each is divided by 1 + attack speed × `attackSpeedUp`. An attack animation that plays at 0.16 + 0.002 ×
attack speed keys per game frame gets `0.0125` (0.002 / 0.16), and a part that starts at its key 5.2 a `delay` of 1.3
seconds (5.2 / 0.16 / 25). As with the animations, the hero's speed counts for every player's casts.

A visual's optional `speed` (units per second, a tile is 100; 0 when left out) is how fast its parts with `travel` go
to the target, however far it is; their `duration` then doesn't count. Its optional `speedUp` (above 0, up to 2; 1 when
left out) makes them that many times faster each game frame (25 per second). A flight takes from 0.04 to 5 seconds. A
part with `onArrival` starts when the flight ends, as the burst of an arrow:

```json
{
  "name": "rwMagicArrowHit",
  "speed": 300,
  "speedUp": 1.2,
  "parts": [
    {"ribbon": "rwFlame2", "travel": true, "scale": 30, "tail": 0.15},
    {"sprite": "rwStar", "at": "target", "onArrival": true, "duration": 0.4, "scale": [1, 0]}
  ]
}
```

A cast can leave something that the skill's later hits come from, such as a ball that strikes again and again. The
cast visual marks that part with `source`, and the parts of the `hitVisual` that stand at `"source"` find the one of the
caster's last cast of the same skill, as long as it shows:

```json
{"name": "rwPlasmaBall", "parts": [{"sprite": "rwBall", "source": true, "duration": 8, "velocity": [0, 50, 0]}]},
{"name": "rwPlasmaBallHit", "parts": [{"ribbon": "rwRay", "at": "source", "duration": 0.2, "scale": 40, "jitter": 15}]}
```

A visual with a `whileBuff`, the number of a buff (`Data/Buffs/Buffs.json`), needs no cast: it shows on every character
that has the buff, also one that comes into view with it, and ends with the buff. Its parts play again each time their
`duration` ends. It can't have a `sound` or an `effect`:

```json
{
  "name": "ikIllusionBladeHand",
  "whileBuff": 174,
  "parts": [
    {"model": "ikHandBuffs", "bone": 42, "follow": true, "scale": 0.5, "color": [1, 0.1, 0.1], "glow": true, "scroll": 1}
  ]
}
```

A visual with a `whileMonster`, the number of a monster (`Data/Monsters/Monsters.json`), shows in the same way on every
monster of that number for as long as it lives, such as the ring under the Illusion Knight's avatar. A visual has a
`whileBuff` or a `whileMonster`, not both.

A visual is a list of parts. All parts start together when the cast arrives, unless a part has a `delay`. Each part
has one of these nine keys:

- `model`: a model of the list. It shows for `duration` seconds.
- `sprite`: a texture of the list, or a sprite type of the effect catalogue (`Data/Effects/SpriteTypes.json`). It shows
  for `duration` seconds and always faces the camera.
- `particle`: a particle type of the effect catalogue (`Data/Effects/ParticleTypes.json`). They are made once, or
  again and again with a `rate`, and then move on their own.
- `trail`: a joint type of the effect catalogue (`Data/Effects/JointTypes.json`), such as the streaks of light of
  `pinLight`. Trails are made as particles are.
- `ground`: a texture of the list, drawn flat on the ground for `duration` seconds. It follows the slopes and glows.
- `ribbon`: a texture of the list, drawn for `duration` seconds as a glowing strip that turns its flat side to the
  camera. With a `tail` it is the streak behind a part that moves. Without one it is a ray: the whole way from where the
  part stands to the target.
- `weapon`: a texture of the list. The weapon in the right hand of the part's character is drawn a second time for
  `duration` seconds, at the part's `bone`, which it needs: nearly black, with the texture running over it at `scroll`
  and glowing in `color`. A character without a weapon there shows nothing.
- `effect`: an effect type of the effect catalogue (`Data/Effects/EffectTypes.json`), such as stones that fly or a
  crater. It is made once and then lives on its own.
- `sound`: a sound, by its `SOUND_` id (`Data/Audio/SoundFiles.json`), played once when the part starts. It is for a
  sound that comes later than the cast, such as an impact; the cast's own sound is the skill's `castSound`.

The other fields of a part are all optional:

| Field | Default | Meaning |
|---|---|---|
| `at` | `"caster"` | Where the part stands: `"caster"`, `"target"`, `"previous"` or `"source"` (see above; without a source that shows, the part doesn't show either). The target is the character the skill was cast on (0x19), or the tile it was aimed at (0x1E). With no target, the part stands at the caster. In a `hitVisual`, the target is the one that was hit, and `"previous"` is the target hit before it; for the first target, and in a `castVisual`, `"previous"` is the caster. |
| `bone` | none | The bone of its character the part stands at, by its number, in place of the character's place on the ground; the `offset` is measured from it. The players' right hand is 33, the left one 42. `"random"` picks a bone when the visual starts, the same one for all its parts. |
| `pointsTo` | none | For a model at a `bone`: the number of another bone, that the model's upright axis points to, as a flame along the forearm. It takes the place of its `angle` and `spin`. |
| `onWeapon` | none | For a sprite in a visual with a `weapon` part: how far along that weapon it stands, from `0` at the grip to `1` at the tip. It shows only while the weapon is drawn, and only on a weapon model with the bones `grip` and `tip`. |
| `follow` | `false` | Whether the part moves with its character. Without it, the part stays where the character was when the part started. |
| `travel` | `false` | Whether the part goes from where it stands to the target over its `duration`, like a projectile: it follows the target if it moves, keeps the height of its `offset`, and faces the way it goes. Not for a part at the target. |
| `toCaster` | `false` | Whether a part with `travel` goes to the caster in place of the target, also when the skill is aimed at a tile: streaks that gather in the caster's body. |
| `goalHeight` | as `offset` | How high above the target a part that travels, or a ray, ends. |
| `goalBone` | none | The bone of the target a part that travels, or a ray, ends at, by its number. `goalHeight` is then measured from it, 0 when left out. |
| `bend` | `[0, 0, 0]` | How far a part that travels, or a ray, swings out of its straight way half way there: right, forward and up, at random up to this much either way. |
| `onArrival` | `false` | Whether the part starts when the parts that travel at the visual's `speed` get to the target. Its `delay` comes on top. |
| `firstOnly` | `false` | In a `hitVisual`, whether the part shows only for the first target of an attack: a sound that should not play once per target. |
| `source` | `false` | Whether parts at `"source"` find this part. |
| `delay` | `0` | Seconds before the part starts, from 0 to 60. |
| `duration` | `1` | Seconds a model, sprite or ground part shows, or a part with a `rate` keeps making particles or trails; above 0, up to 60. |
| `offset` | `[0, 0, 0]` | Right, forward and up from where the part stands. Right and forward turn with the way the parts face: towards the target, or the tile aimed at, when there is one; else the way the caster faces. |
| `velocity` | `[0, 0, 0]` | How fast the part moves away from its `offset`: right, forward and up, in units per second (a tile is 100). It turns as `offset` does. |
| `speedUp` | `1` | How many times faster `velocity` gets each game frame; above 0, up to 2. |
| `angle` | `[0, 0, 0]` | The turn of a model, in degrees around x, y and z. The z turn adds to the way the parts face. A sprite turns by z only, and a ground part too, which also turns with the way the parts face. |
| `spin` | `[0, 0, 0]` | Degrees per second the part keeps turning, around x, y and z. |
| `orbit` | `0` | Degrees per second the `offset` keeps turning around the place the part stands at. The part's facing doesn't turn along, but the particles and trails it makes do. |
| `swirl` | `0` | Degrees per second the `offset` keeps turning around the way the part faces: with a `velocity` forward, a whirl that goes ahead. |
| `center` | `[0, 0, 0]` | The point the `offset` is measured from and turns around: right, forward and up from where the part stands. |
| `scale` | `1` | The size: a number, `[from, to]` over the part's duration, or `[from, middle, to]`, which reaches the middle value at half of it. A particle or trail has the size of the moment it is made. For a ground part, how many tiles wide it is; for a ribbon, how many units wide. |
| `alpha` | `1` | How opaque the part is, as a number, `[from, to]` or `[from, middle, to]`: `[0, 1, 0]` fades in and out. For a part with `glow`, this is its brightness. |
| `pulses` | `0` | How many times the part appears and fades again over its `duration`, with a break between two times. Its `alpha` is how opaque it gets. 0: it just shows. |
| `color` | `[1, 1, 1]` | Red, green and blue, usually from 0 to 1 each; more is brighter. |
| `glow` | `false` | Whether a model is drawn added to the scene, so it glows, rather than lit by the scene. |
| `subtract` | `false` | Whether the part takes its colors from what is behind it, in place of adding them: it darkens (see below). Only for a model, sprite, ground part or ribbon, and not with `glow`. |
| `meshColors` | none | A list of colors, one for each mesh of a model with `glow` or `subtract`, in place of `color`: `[[1, 0.2, 0.6], [0, 0, 0]]`. Meshes after the last one take the last color. |
| `scroll` | `0` | How many times its own width the texture of a model with `glow` or `subtract`, of a ribbon or of a `weapon`, moves along per second. |
| `tail` | `0` | How many seconds of its way a ribbon shows behind it, from 0 to 60. 0 is a ray. |
| `repeat` | `1` | How many times a ribbon's texture repeats along it. It starts at the ribbon's end; below 0 it starts at its front, for a texture whose tip is on its left. |
| `cross` | `false` | Whether a ribbon with a `tail` is two strips that cross, one lying and one upright, in place of one that turns to the camera. The trails of the original client are drawn this way. |
| `jitter` | `0` | How far a ribbon's points jump off the way each game frame, in units, as lightning does; or how far a model jumps off its place along the ground. |
| `pictures` | none | For a sprite, or a model with `glow` or `subtract`, whose texture is a sheet of pictures: how many are in a row (as many as in a column), how many there are in all, and how many show per second: `[4, 15, 12.5]`. A sprite shows each as large as the whole sheet would be. |
| `animationSpeed` | `0` | Animation keys of the model's first action per game frame (25 per second). 0 keeps the first key. |
| `count` | `1` | How many particles, trails or effects to make at a time, from 1 to 200. |
| `subType` | `0` | The particle's, trail's or effect's SubType, from 0 to 255. Each type reads its SubType in its own way. |
| `rate` | `0` | How many times per second a particle or trail part makes its `count` again, up to 100, for its `duration`. 0 makes them once. Only for particles and trails. |
| `spread` | `[0, 0, 0]` | How far from the part's place each particle or trail may start: at random, up to this much either way on the map's x, y and z. |
| `angleSpread` | `[0, 0, 0]` | How far from the `angle` each particle or trail may be turned: at random, up to this many degrees either way. |
| `atBones` | `false` | Whether each particle or trail starts at a bone of the character the part stands at, picked at random, instead of at the part's place: flames all over a body. A sprite goes to another bone 25 times per second. Only for particles, trails and sprites. |

### Parts that darken

A part with `subtract` takes light away: each pixel behind it keeps 1 − texture × `color` × `alpha` of its red, green
and blue. White leaves black. A color leaves its opposite: `[0, 1, 1]` takes the green and the blue away and leaves the
red, so over grey ground a turquoise part looks dark red, not turquoise. On black it can't be seen. The black and red
slashes of the Illusion Knight are pairs of a ribbon that glows and one or two that subtract:

```json
{"ribbon": "ikGswLine", "duration": 0.4, "velocity": [0, 1750, 0], "scale": 400, "color": [0.4, 0.2, 0.2], "tail": 0.4, "cross": true},
{"ribbon": "ikGswLine", "duration": 0.4, "velocity": [0, 1750, 0], "scale": 400, "color": [0, 1, 1], "subtract": true, "tail": 0.4, "cross": true}
```

To darken the ground, use a `ground` part with `subtract` and a soft round texture.

Each file entry and each part goes on a line of its own. A written file has the fields in the order above and leaves
out a field with its default value.

These problems stop the game:

- A name used twice in one list, or a name that isn't letters and digits.
- A model that is not in `models`.
- A ground part or a ribbon that is not in `textures`, or a sound that is not a `SOUND_` id.
- A sprite that is neither a texture of the list nor a sprite type.
- A particle that is not a particle type, a trail that is not a joint type, or an effect that is not an effect
  type.
- A `rate` on a part that is neither a particle nor a trail, or `atBones` on one that is not a sprite either.
- A value out of its field's range.
- A part with `travel` that stands at the target.
- A part with `onArrival` in a visual without a `speed`.
- `meshColors` on a part that is not a model with `glow` or `subtract`, `tail`, `repeat` or `cross` on one that is not
  a ribbon, or `jitter` on one that is neither a ribbon nor a model.
- `pictures` on a part that is neither a sprite nor a model with `glow` or `subtract`, or `pointsTo` on one that is not a
  model with a `bone`.
- `onWeapon` on a part that is not a sprite.
- `subtract` with `glow`, or on a particle, trail, effect or sound.
- A sound or an effect in a visual with `whileBuff` or `whileMonster`, or a visual with both.
- `toCaster` on a part without `travel`.
- A skill whose `castVisual` or `hitVisual` names no visual of the file.

A field the game doesn't know is a warning. All these problems go to the log and show in the editor's Data Checks
(area **Skills**).

At most 768 parts show at once, and the game has room for 500 trails, which its other effects use too. A part that finds no free place doesn't show. All parts end when the map changes.

## Master skills

`Data/Skills/MasterSkills.json` holds what belongs to a master skill only, as
OpenMU keeps it apart from the skill (`MasterSkillDefinition`): its place in
the master skill tree and what it adds to the buff its skill casts. The skill
itself (its name, needs, cost and the buff it casts) is in `Skills.json`.

```json
{
  "formatVersion": 1,
  "masterSkills": [
    {"skill": 420, "rank": 4, "brand": 28, "magicIcon": 120, "raises": "greaterDamageBonus", "how": "multiply"},
    {"skill": 422, "rank": 5, "brand": 420, "magicIcon": 122, "raises": "greaterDamageBonus", "how": "multiply",
     "extendsDuration": true}
  ]
}
```

The entries are sorted by skill. A field whose value is 0 is left out.

| Field | Meaning |
|---|---|
| `skill` | The skill number, a skill of `Skills.json`. |
| `rank` | The rank in the master skill tree (1 to 255). |
| `brand` | The skill the tree needs learned before this one; the HUD's brand tooltip names it. |
| `magicIcon` | The icon in the master skill atlas (25 per row), which the HUD also takes for a master skill that is cast. |
| `raises`, `how`, `extendsDuration` | What the skill adds to the buff its skill casts ([buff-data.md](buff-data.md#master-skills)). |

No editor tool writes `MasterSkills.json` yet; the Skill Editor edits
`Skills.json` only.

## Master skill tree

`Data/Skills/MasterSkillTree.json` lays out each class's master skill tree,
one entry per node, sorted by class and index:

```json
{
  "formatVersion": 1,
  "valueTables": {
    "growth1204": [12.04, 13.24, 14.45]
  },
  "nodes": [
    {"classes": ["darkKnight"], "index": 1, "skill": 300, "requiredPoints": 1, "maxLevel": 20, "arrow": 4,
     "defaultValue": 12.04, "values": "growth1204"}
  ]
}
```

| Field | Meaning |
|---|---|
| `classes` | The classes whose tree has the node: `darkWizard`, `darkKnight`, `fairyElf`, `magicGladiator`, `darkLord`, `summoner`, `rageFighter`. |
| `index` | The node's place in the tree (1 to 255), unique per class. The server names a learned node by it. |
| `column` | The column, 0 to 2 from the left; left out for 0. |
| `skill` | The master skill of the node, a skill of `Skills.json`. Its rank comes from `MasterSkills.json`. |
| `requiredPoints` | The master level points the first level costs; the server gives as many levels for them. Every further level costs one. |
| `maxLevel` | The highest level. |
| `arrow` | The arrow the tree draws from the node; left out for none. |
| `requiredSkills` | Up to two skills that need level 10 before this node can be learned; left out for none. |
| `defaultValue` | The value the tooltip shows before the skill is learned; -1 for a tooltip without a value. |
| `values` | The name of the skill's table in `valueTables`; left out when its values are unknown. |

`valueTables` lists the value a skill has at each level, from level 1, as the
server's formulas give them (OpenMU's `SkillsInitializer`), rounded to two
decimals. The server only sends the values of a skill's current and next
level; a theme that plans several points ahead (`MasterTreePlan`) takes the
others from here, and shows none when the table does not agree with what the
server sent. A node that names a missing table, or one shorter than its
`maxLevel`, stops the game.

`Data/Skills/MasterSkillTooltips.json` holds the tooltip texts of the nodes,
one entry per skill and its `classes`, sorted by skill. The texts are printf
formats in every language, shown in the player's language and in English
where it has none:

| Field | Meaning |
|---|---|
| `levelLine` | The rank, level and highest level, e.g. `Rank %d, Skill Level: %d/20`. |
| `effect` | What the skill does, with its value (`%0.2f`); `#` starts a new line. |
| `pointsLine` | The points one level costs. |
| `brandRequirement`, `rankRequirement`, `firstSkillRequirement`, `secondSkillRequirement` | The requirement lines, without values. |

A text has at most 63 characters and three numbers (`levelLine`) or 255
characters and two numbers (the others); a number is `%d`, `%f` or another
whole number or float conversion, without a width and with at most one digit
of precision (`%0.2f`). An English text outside these limits stops the game,
a translation outside them is left out with a warning. A node or tooltip
twice for one class, an unknown class and a value out of its range stop the
game too. No editor tool writes these files yet.

`tools/convert_master_skill_tree.py` converts a Season 6 `MasterSkillTreeData.bmd`
and `MasterSkillTooltip_<lang>.bmd` into these files.

Checks across the files: an entry for a number without a skill in
`Skills.json`, an attribute that is no power-up of the buff the skill casts
(`buff` in `Skills.json`, of the skill or a base skill below it) and a skill
twice are problems of `MasterSkills.json`. An item's `skill`, the
`skillName:`/`skillMana:` values of its tooltip lines and a buff's
`cancelSkill` that name no skill of `Skills.json` are errors. They show in the
editor's Data Checks, area **Skills** (the buff checks of the master skills in
area **Buffs**).

## Compared with the original client

- The original client read the skills from `Skill_<lang>.bmd`, one file per
  language, in English, Portuguese and Spanish, each with all 650 records.
  The JSON has one entry per skill and the names in every language.
- The Portuguese and Spanish files were older copies: their Summon Goblin and
  Summon Soldier needed other energy, Energy Ball another level, and about
  forty names longer than 32 letters ran into the record and overwrote the
  level, damage, mana and range of their skill. The file takes every value
  from the English one; a player's language no longer changes a skill.
- The Portuguese and Spanish names were written in Windows-1252 and read as
  UTF-8, so every accented letter showed wrong; the JSON is UTF-8.
- The class requirements were seven columns in a fixed order; the JSON names
  the classes.
- The records' duty classes, item skill flag and damage kind
  (RequireDutyClass, ItemSkill, IsDamage) are gone: the client never read them.
- The master skill tree came from `MasterSkillTreeData.bmd`, a fixed table of
  512 nodes, and its tooltips from `MasterSkillTooltip_<lang>.bmd`, of which
  the client read only the English one. The JSON has no fixed size, and the
  tooltips show in the player's language.
- Some Rage Fighter tooltips wrote `%0.2` without its conversion letter, so the
  client printed garbage instead of the value; the JSON has `%0.2f`. The
  Portuguese texts that wrote `%0,2f` are left out.
