# `tileset_tool.py` Usage Guide

A command-line utility for managing vertically stacked `24x24` tileset strips using **0-based indexing** (where tile `0` is the top tile).

## Prerequisites

Install Pillow before running the script:

```bash
pip install Pillow
```

---

## Commands

By default, commands overwrite the input file. Use `-o` / `--output` to write to a new file instead.

### 1. Inspect a Tileset (`info`)
Check how many tiles are in a strip and see its valid index range:

```bash
python tileset_tool.py info tiles.png
```

### 2. Add a Tile (`add`)
Append a `24x24` tile to the bottom of the strip:

```bash
python tileset_tool.py add tiles.png grass.png
```

### 3. Insert a Tile (`insert`)
Insert a `24x24` tile at a specific `0`-based index (shifts existing tiles below it down):

```bash
python tileset_tool.py insert tiles.png 1 water.png
```

### 4. Replace a Tile (`replace`)
Overwrite the tile at a specific `0`-based index without changing strip height:

```bash
python tileset_tool.py replace tiles.png 0 stone.png
```

### 5. Remove a Tile (`remove`)
Delete the tile at a specific `0`-based index:

```bash
python tileset_tool.py remove tiles.png 2
```

---

## Options

| Flag | Description |
| :--- | :--- |
| `-o`, `--output <path>` | Save changes to a new file instead of overwriting the input file. |
| `--size <pixels>` | Override the default `24` pixel tile size (place before the subcommand). |

### Examples with Options

```bash
# Save to a separate output file
python tileset_tool.py add tiles.png lava.png -o tiles_v2.png

# Use a 16x16 tileset instead of 24x24
python tileset_tool.py --size 16 info tiles_16.png
```