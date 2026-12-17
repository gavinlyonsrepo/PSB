#!/usr/bin/env python3
"""CLI utility to add, insert, replace, and remove 24x24 tiles in a vertical strip."""

from __future__ import annotations

import argparse
from pathlib import Path
from PIL import Image

TILE_SIZE = 24


def load_strip(path: Path, tile_size: int = TILE_SIZE) -> list[Image.Image]:
    """Load a vertical tileset strip and split it into individual 0-based tiles."""
    if not path.exists():
        raise FileNotFoundError(f"Tileset not found: {path}")

    with Image.open(path) as img:
        rgba = img.convert("RGBA")
        width, height = rgba.size

    if width != tile_size:
        raise ValueError(
            f"Expected strip width {tile_size}px, got {width}px in '{path}'."
        )
    if height % tile_size != 0:
        raise ValueError(
            f"Strip height ({height}px) is not a multiple of {tile_size}px in '{path}'."
        )

    count = height // tile_size
    return [
        rgba.crop((0, i * tile_size, tile_size, (i + 1) * tile_size))
        for i in range(count)
    ]


def load_tile(path: Path, tile_size: int = TILE_SIZE) -> Image.Image:
    """Load a single tile image and verify its dimensions."""
    if not path.exists():
        raise FileNotFoundError(f"Tile image not found: {path}")

    with Image.open(path) as img:
        rgba = img.convert("RGBA")
        if rgba.size != (tile_size, tile_size):
            raise ValueError(
                f"Expected tile size {tile_size}x{tile_size}, got {rgba.size[0]}x{rgba.size[1]} in '{path}'."
            )
        return rgba.copy()


def save_strip(tiles: list[Image.Image], output_path: Path, tile_size: int = TILE_SIZE) -> None:
    """Stack tiles vertically into a single strip image and write to disk."""
    output_path.parent.mkdir(parents=True, exist_ok=True)
    height = max(tile_size, tile_size * len(tiles)) if len(tiles) == 0 else tile_size * len(tiles)

    if len(tiles) == 0:
        # Avoid saving a 0-height PNG; write a blank 24x24 tile if all tiles were removed
        canvas = Image.new("RGBA", (tile_size, height), (0, 0, 0, 0))
    else:
        canvas = Image.new("RGBA", (tile_size, height), (0, 0, 0, 0))
        for idx, tile in enumerate(tiles):
            canvas.paste(tile, (0, idx * tile_size))

    canvas.save(output_path)


def validate_index(index: int, total: int, allow_end: bool = False) -> None:
    """Validate a 0-based tile index."""
    upper = total if allow_end else total - 1
    if total == 0 and not allow_end:
        raise IndexError("Tileset has no tiles to index.")
    if index < 0 or index > upper:
        raise IndexError(
            f"Index {index} out of range for tileset with {total} tile(s) (0..{max(0, upper)})."
        )


def cmd_add(args: argparse.Namespace) -> None:
    tiles = load_strip(args.input, args.size)
    new_tile = load_tile(args.tile, args.size)
    tiles.append(new_tile)
    save_strip(tiles, args.output, args.size)
    print(f"Added tile at index {len(tiles) - 1}. Total tiles: {len(tiles)} -> {args.output}")


def cmd_insert(args: argparse.Namespace) -> None:
    tiles = load_strip(args.input, args.size)
    validate_index(args.index, len(tiles), allow_end=True)
    new_tile = load_tile(args.tile, args.size)
    tiles.insert(args.index, new_tile)
    save_strip(tiles, args.output, args.size)
    print(f"Inserted tile at index {args.index}. Total tiles: {len(tiles)} -> {args.output}")


def cmd_replace(args: argparse.Namespace) -> None:
    tiles = load_strip(args.input, args.size)
    validate_index(args.index, len(tiles), allow_end=False)
    new_tile = load_tile(args.tile, args.size)
    tiles[args.index] = new_tile
    save_strip(tiles, args.output, args.size)
    print(f"Replaced tile at index {args.index}. Total tiles: {len(tiles)} -> {args.output}")


def cmd_remove(args: argparse.Namespace) -> None:
    tiles = load_strip(args.input, args.size)
    validate_index(args.index, len(tiles), allow_end=False)
    tiles.pop(args.index)
    save_strip(tiles, args.output, args.size)
    print(f"Removed tile at index {args.index}. Total tiles: {len(tiles)} -> {args.output}")


def cmd_info(args: argparse.Namespace) -> None:
    tiles = load_strip(args.input, args.size)
    print(
        f"File: {args.input} | Tile size: {args.size}x{args.size} | "
        f"Tiles: {len(tiles)} (indices 0..{max(0, len(tiles) - 1)}) | "
        f"Strip size: {args.size}x{len(tiles) * args.size}"
    )


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Manage 24x24 vertically stacked tileset strips using 0-based indices."
    )
    parser.add_argument(
        "--size",
        type=int,
        default=TILE_SIZE,
        help="Tile width and height in pixels (default: 24).",
    )

    subparsers = parser.add_subparsers(dest="command", required=True)

    # add
    p_add = subparsers.add_parser("add", help="Append a tile to the bottom of the strip.")
    p_add.add_argument("input", type=Path, help="Input tileset strip path.")
    p_add.add_argument("tile", type=Path, help="Path to 24x24 tile to append.")
    p_add.add_argument("-o", "--output", type=Path, help="Output path (defaults to overwriting input).")

    # insert
    p_ins = subparsers.add_parser("insert", help="Insert a tile at a 0-based index.")
    p_ins.add_argument("input", type=Path, help="Input tileset strip path.")
    p_ins.add_argument("index", type=int, help="0-based insertion index.")
    p_ins.add_argument("tile", type=Path, help="Path to 24x24 tile to insert.")
    p_ins.add_argument("-o", "--output", type=Path, help="Output path (defaults to overwriting input).")

    # replace
    p_rep = subparsers.add_parser("replace", help="Replace the tile at a 0-based index.")
    p_rep.add_argument("input", type=Path, help="Input tileset strip path.")
    p_rep.add_argument("index", type=int, help="0-based index of tile to replace.")
    p_rep.add_argument("tile", type=Path, help="Path to replacement 24x24 tile.")
    p_rep.add_argument("-o", "--output", type=Path, help="Output path (defaults to overwriting input).")

    # remove
    p_rem = subparsers.add_parser("remove", help="Remove the tile at a 0-based index.")
    p_rem.add_argument("input", type=Path, help="Input tileset strip path.")
    p_rem.add_argument("index", type=int, help="0-based index of tile to remove.")
    p_rem.add_argument("-o", "--output", type=Path, help="Output path (defaults to overwriting input).")

    # info
    p_info = subparsers.add_parser("info", help="Show tile count, valid indices, and strip dimensions.")
    p_info.add_argument("input", type=Path, help="Input tileset strip path.")

    return parser


def main() -> None:
    parser = build_parser()
    args = parser.parse_args()
    if hasattr(args, "output") and args.output is None:
        args.output = args.input

    handlers = {
        "add": cmd_add,
        "insert": cmd_insert,
        "replace": cmd_replace,
        "remove": cmd_remove,
        "info": cmd_info,
    }
    handlers[args.command](args)


if __name__ == "__main__":
    main()