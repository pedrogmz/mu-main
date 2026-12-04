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

## What is still missing

The classes have no models, items or skills of their own yet. Until they do:

- Each class is drawn with the models of a Season 6 class, its *stand-in*: the Grow Lancer as the
  elf, the Rune Wizard as the summoner, the Illusion Knight as the dark knight (and their second
  and third classes as the stand-in's).
- The item, skill and set data only has columns for the seven Season 6 classes. The new classes
  can't equip any item and get no set mastery options.

## Class quests

The quest data has columns only for the Season 6 classes as well. The new classes read the column of
the class whose quest items they bring, which is what OpenMU asks of them:

- **Grow Lancer** and **Illusion Knight:** the dark knight's (Broken Sword).
- **Rune Wizard:** the dark wizard's (Soul Shard of Wizard).

So they get their second class from Priestess Sebina at level 150, the hero status from Marlon at
level 220, and their third class from Apostle Devin at level 400, like the dark knight and dark wizard.
The dark knight's combo quest (Secret of the Dark Stone) is not offered to them.
