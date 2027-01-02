# Item icons of the admin panel

OpenMU's admin panel shows items with pictures (`item_<group>_<number>_<level>[_e].png`). `tools/ItemIcons/make_item_icons.py`
makes them from the client's own drawing of an item in the inventory, so they look like in the game.

The script shows items through the **item sheet**: instead of the scene, the web client draws the items it is given on
a plain background. It photographs each sheet on black and on white and gets the transparency from the difference,
which also keeps the glows.

1. Configure a web build with `-DMU_ITEM_SHEET=ON` and build `Main`. The option is for developers: switch it off
   again before building a client for players. It compiles only two files anew.
2. Serve the build like the normal client. No server or login is needed.
3. Name the items as `group:number` or `group:first-last`:

   ```sh
   uv run --with pillow --with numpy --with websocket-client tools/ItemIcons/make_item_icons.py \
     --url http://localhost:8190 --out icons 0:101-104 7:91-95
   ```

Equipment (groups 0 to 11) gets a picture for each level that looks different, normal and excellent; the other groups
get one. Items without a model are reported as `empty`. An item is skipped when `src/bin/Data/Items` doesn't have it.

Pictures of models that may not be published don't belong into a repository either: put them into the folder of the
server's `AdminPanel:ItemPicturesFolder`.
