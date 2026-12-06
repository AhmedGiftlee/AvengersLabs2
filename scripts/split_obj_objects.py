import argparse
import re
from pathlib import Path, PureWindowsPath


class ObjPart:
    def __init__(self, name):
        self.name = name
        self.records = []
        self.positions = set()
        self.texcoords = set()
        self.normals = set()
        self.materials = set()
        self.face_count = 0


def parse_index(value, item_count, label):
    index = int(value)
    if index == 0:
        raise ValueError(f"OBJ {label} index cannot be zero")
    index = index - 1 if index > 0 else item_count + index
    if index < 0 or index >= item_count:
        raise ValueError(f"OBJ {label} index is out of range: {value}")
    return index


def parse_face(line, counts):
    references = []
    for token in line.split()[1:]:
        fields = token.split("/")
        if len(fields) > 3 or not fields[0]:
            raise ValueError(f"Unsupported OBJ face reference: {token}")
        position = parse_index(fields[0], counts[0], "position")
        texcoord = None
        normal = None
        if len(fields) > 1 and fields[1]:
            texcoord = parse_index(fields[1], counts[1], "texture")
        if len(fields) > 2 and fields[2]:
            normal = parse_index(fields[2], counts[2], "normal")
        references.append((position, texcoord, normal))
    return references


def safe_name(name, used_names):
    slug = re.sub(r"[^A-Za-z0-9_-]+", "_", name).strip("_").lower()
    if not slug:
        slug = "part"
    candidate = slug
    suffix = 2
    while candidate in used_names:
        candidate = f"{slug}_{suffix}"
        suffix += 1
    used_names.add(candidate)
    return candidate


def parse_obj(source):
    positions = []
    position_values = []
    texcoords = []
    normals = []
    parts = []
    current = None

    with source.open("r", encoding="utf-8", errors="replace") as obj_file:
        for line_number, line in enumerate(obj_file, 1):
            if line.startswith("v "):
                values = line.split()
                if len(values) < 4:
                    raise ValueError(f"Invalid vertex on line {line_number}")
                position_values.append(tuple(float(value) for value in values[1:4]))
                positions.append(line.rstrip("\r\n"))
            elif line.startswith("vt "):
                texcoords.append(line.rstrip("\r\n"))
            elif line.startswith("vn "):
                normals.append(line.rstrip("\r\n"))
            elif line.startswith("o "):
                current = ObjPart(line[2:].strip())
                parts.append(current)
            elif current is not None and line.startswith("f "):
                references = parse_face(
                    line, (len(positions), len(texcoords), len(normals))
                )
                current.face_count += 1
                current.positions.update(ref[0] for ref in references)
                current.texcoords.update(
                    ref[1] for ref in references if ref[1] is not None
                )
                current.normals.update(
                    ref[2] for ref in references if ref[2] is not None
                )
                current.records.append(("face", references))
            elif current is not None:
                record = line.rstrip("\r\n")
                if record.startswith("usemtl "):
                    current.materials.add(record[7:].strip())
                if record and not record.startswith("mtllib "):
                    current.records.append(("text", record))
            elif line.startswith("f "):
                raise ValueError(f"Face before first object on line {line_number}")

    if not parts:
        raise ValueError("OBJ contains no named objects to split")
    if any(part.face_count == 0 for part in parts):
        raise ValueError("OBJ contains an empty named object")
    return parts, positions, position_values, texcoords, normals


def normalized_mtl(source_mtl, output_mtl):
    output_lines = []
    texture_names = set()
    with source_mtl.open("r", encoding="utf-8", errors="replace") as mtl_file:
        for line in mtl_file:
            stripped = line.strip()
            if stripped.startswith("map_Kd "):
                _, texture_path = stripped.split(None, 1)
                texture_name = PureWindowsPath(texture_path).name
                if not texture_name:
                    raise ValueError(f"Invalid diffuse texture path: {texture_path}")
                texture_names.add(texture_name)
                output_lines.append(f"map_Kd ../textures/{texture_name}\n")
            else:
                output_lines.append(line)
    with output_mtl.open("w", encoding="utf-8", newline="\n") as output_file:
        output_file.write("".join(output_lines))
    return sorted(texture_names)


def write_part(part, slug, output_dir, positions, position_values, texcoords, normals):
    position_ids = sorted(part.positions)
    texcoord_ids = sorted(part.texcoords)
    normal_ids = sorted(part.normals)
    position_map = {old: new for new, old in enumerate(position_ids, 1)}
    texcoord_map = {old: new for new, old in enumerate(texcoord_ids, 1)}
    normal_map = {old: new for new, old in enumerate(normal_ids, 1)}

    minima = [min(position_values[i][axis] for i in position_ids) for axis in range(3)]
    maxima = [max(position_values[i][axis] for i in position_ids) for axis in range(3)]
    center = [(minima[axis] + maxima[axis]) * 0.5 for axis in range(3)]

    path = output_dir / "parts" / f"{slug}.obj"
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="utf-8", newline="\n") as obj_file:
        obj_file.write("# Generated from a named OBJ object by split_obj_objects.py\n")
        obj_file.write("mtllib ../scene1_waiting_room.mtl\n")
        obj_file.write(f"o {slug}\n")
        for old in position_ids:
            x, y, z = position_values[old]
            obj_file.write(
                f"v {x - center[0]:.9g} {y - center[1]:.9g} {z - center[2]:.9g}\n"
            )
        for old in texcoord_ids:
            obj_file.write(texcoords[old] + "\n")
        for old in normal_ids:
            obj_file.write(normals[old] + "\n")

        for kind, value in part.records:
            if kind == "text":
                obj_file.write(value + "\n")
                continue
            tokens = []
            for position, texcoord, normal in value:
                token = str(position_map[position])
                if texcoord is not None:
                    token += "/" + str(texcoord_map[texcoord])
                elif normal is not None:
                    token += "/"
                if normal is not None:
                    token += "/" + str(normal_map[normal])
                tokens.append(token)
            obj_file.write("f " + " ".join(tokens) + "\n")

    return path, center, minima, maxima


def main():
    parser = argparse.ArgumentParser(
        description="Export every top-level OBJ object as its own centered OBJ."
    )
    parser.add_argument("obj", type=Path, help="Source OBJ file")
    parser.add_argument(
        "--mtl", type=Path, help="Source MTL file (defaults to the same basename)"
    )
    parser.add_argument(
        "--output",
        type=Path,
        default=Path("assets/local_downloads/scene1_waiting_room"),
        help="Output directory (defaults to an ignored local-assets folder)",
    )
    args = parser.parse_args()

    source = args.obj.resolve()
    source_mtl = args.mtl.resolve() if args.mtl else source.with_suffix(".mtl")
    if not source.is_file():
        parser.error(f"OBJ file not found: {source}")
    if not source_mtl.is_file():
        parser.error(f"MTL file not found: {source_mtl}")

    parts, positions, position_values, texcoords, normals = parse_obj(source)
    output_dir = args.output.resolve()
    output_dir.mkdir(parents=True, exist_ok=True)
    texture_names = normalized_mtl(
        source_mtl, output_dir / "scene1_waiting_room.mtl"
    )
    used_names = set()
    manifest_path = output_dir / "scene1_parts.tsv"
    report_path = output_dir / "scene1_parts_report.tsv"

    with manifest_path.open("w", encoding="ascii", newline="\n") as manifest, \
            report_path.open("w", encoding="ascii", newline="\n") as report:
        manifest.write("# id\tfilename\tcenter_x\tcenter_y\tcenter_z\n")
        report.write(
            "# id\tsource_object\tfilename\tcenter_x\tcenter_y\tcenter_z"
            "\tmin_x\tmin_y\tmin_z\tmax_x\tmax_y\tmax_z"
            "\tfaces\tmaterials\n"
        )
        for part in parts:
            slug = safe_name(part.name, used_names)
            path, center, minima, maxima = write_part(
                part, slug, output_dir, positions, position_values, texcoords, normals
            )
            filename = path.relative_to(output_dir).as_posix()
            cx, cy, cz = center
            manifest.write(f"{slug}\t{filename}\t{cx:.9g}\t{cy:.9g}\t{cz:.9g}\n")
            bounds = [*minima, *maxima]
            report.write(
                f"{slug}\t{part.name}\t{filename}\t{cx:.9g}\t{cy:.9g}\t{cz:.9g}"
                + "".join(f"\t{value:.9g}" for value in bounds)
                + f"\t{part.face_count}\t{','.join(sorted(part.materials))}\n"
            )

    textures_dir = output_dir / "textures"
    textures_dir.mkdir(exist_ok=True)
    missing_textures = [
        name for name in texture_names if not (textures_dir / name).is_file()
    ]
    missing_list = output_dir / "missing_diffuse_textures.txt"
    with missing_list.open("w", encoding="ascii", newline="\n") as missing_file:
        missing_file.write(
            "Place the following MTL diffuse images in this directory:\n"
            + "".join(f"textures/{name}\n" for name in missing_textures)
        )

    print(f"Exported {len(parts)} named objects to {output_dir}")
    print(f"Total faces: {sum(part.face_count for part in parts)}")
    print(f"Part manifest: {manifest_path}")
    print(f"Separation report: {report_path}")
    print(f"Missing diffuse texture files: {len(missing_textures)}")
    for name in missing_textures:
        print(f"  {name}")


if __name__ == "__main__":
    main()
