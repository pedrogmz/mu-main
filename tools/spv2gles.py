"""SPIR-V blob -> GLSL ES 3.00 for the XDL_webgl (SDL GPU on WebGL2) backend.

Usage: python spv2gles.py <in.spv> <out.gles>

The SPIRV_CROSS environment variable names the spirv-cross executable (default: spirv-cross on the PATH). CMake's
WebShaders target (cmake/WebShaders.cmake) runs this on the browser tier's SPIR-V.

GLSL ES 3.00 has no binding or set qualifiers and links the stages by variable name, so the driver finds every
resource by a name made from its SDL slot:

- uniform buffer slot N: the block mu_vs_ubN (vertex) or mu_fs_ubN (fragment);
- sampler slot N (SDL's texture N with sampler N): the combined sampler uniform mu_vs_tN or mu_fs_tN;
- varying at location N: mu_vN, in both stages.

SDL's clip space is Direct3D's: depth from 0 to w, and the first row of a render target is the top one. The vertex
shaders rewrite depth to GL's -w..w and flip Y, so every render target holds its rows top first, as in SDL, and the
driver flips only when it presents. The front face flips with Y; the driver swaps the winding to match.
"""
import json
import os
import re
import subprocess
import sys

SPIRV_CROSS = os.environ.get("SPIRV_CROSS") or "spirv-cross"
COMBINED_PREFIX = "SPIRV_Cross_Combined"
DUMMY_SAMPLER = "SPIRV_Cross_DummySampler"
# SDL's descriptor sets: samplers, textures and storage in set 0 (vertex) or 2 (fragment), uniform buffers in 1 or 3.
RESOURCE_SET = {"vert": 0, "frag": 2}
UNIFORM_SET = {"vert": 1, "frag": 3}
STAGE_PREFIX = {"vert": "mu_vs", "frag": "mu_fs"}

# GLSL ES 3.00 lacks findLSB (HLSL's firstbitlow, which the point light grid uses to walk its bits).
FIND_LSB = """
int mu_findLSB(uint v)
{
    if (v == 0u) return -1;
    int n = 0;
    if ((v & 0xFFFFu) == 0u) { n += 16; v >>= 16; }
    if ((v & 0xFFu) == 0u) { n += 8; v >>= 8; }
    if ((v & 0xFu) == 0u) { n += 4; v >>= 4; }
    if ((v & 0x3u) == 0u) { n += 2; v >>= 2; }
    if ((v & 0x1u) == 0u) { n += 1; }
    return n;
}

int mu_findLSB(int v)
{
    return mu_findLSB(uint(v));
}
"""


def glsl_name(name):
    """A SPIR-V name as spirv-cross writes it in GLSL: characters GLSL doesn't allow become underscores."""
    return re.sub(r"[^A-Za-z0-9_]", "_", name)


def run_spirv_cross(arguments):
    result = subprocess.run([SPIRV_CROSS, *arguments], capture_output=True, text=True)
    if result.returncode != 0:
        sys.stderr.write(result.stdout + result.stderr)
        raise SystemExit(result.returncode or 1)
    return result.stdout


def stage_of(reflection):
    modes = [entry["mode"] for entry in reflection.get("entryPoints", [])]
    if len(modes) != 1 or modes[0] not in STAGE_PREFIX:
        raise SystemExit(f"expected one vertex or fragment entry point, found {modes}")
    return modes[0]


def varying_renames(reflection, stage):
    """spirv-cross arguments that name the stage's varyings by location."""
    direction, variables = ("out", reflection.get("outputs", [])) if stage == "vert" else (
        "in", reflection.get("inputs", []))
    arguments = []
    for variable in variables:
        location = variable["location"]
        arguments += ["--rename-interface-variable", direction, str(location), f"mu_v{location}"]
    return arguments


def rename_uniform_blocks(glsl, reflection, stage):
    prefix = STAGE_PREFIX[stage]
    for block in reflection.get("ubos", []):
        if block["set"] != UNIFORM_SET[stage]:
            raise SystemExit(f"uniform block {block['name']} is in set {block['set']}, not {UNIFORM_SET[stage]}")
        pattern = rf"(\buniform\s+){re.escape(glsl_name(block['name']))}\b"
        glsl, count = re.subn(pattern, rf"\g<1>{prefix}_ub{block['binding']}", glsl)
        if count != 1:
            raise SystemExit(f"uniform block {block['name']} declared {count} times in the GLSL")
    return glsl


def rename_samplers(glsl, reflection, stage):
    """Each combined sampler to its texture's slot; a texture sampled through another slot's sampler can't work."""
    prefix = STAGE_PREFIX[stage]
    images = {glsl_name(image["name"]): image for image in reflection.get("separate_images", [])}
    samplers = {glsl_name(sampler["name"]): sampler for sampler in reflection.get("separate_samplers", [])}
    for resource in [*images.values(), *samplers.values()]:
        if resource["set"] != RESOURCE_SET[stage]:
            raise SystemExit(f"{resource['name']} is in set {resource['set']}, not {RESOURCE_SET[stage]}")

    # slot -> the combined samplers of that texture; a Load (texelFetch) pairs it with the dummy sampler.
    by_slot = {}
    for combined in sorted(set(re.findall(rf"\b{COMBINED_PREFIX}\w+", glsl))):
        rest = combined[len(COMBINED_PREFIX):]
        image = max((name for name in images if rest.startswith(name)), key=len, default=None)
        if image is None:
            raise SystemExit(f"{combined}: no texture of that name")
        sampler = rest[len(image):]
        slot = images[image]["binding"]
        if sampler != DUMMY_SAMPLER and samplers.get(sampler, {}).get("binding") != slot:
            raise SystemExit(f"{combined}: texture slot {slot} is sampled with another slot's sampler")
        by_slot.setdefault(slot, []).append((sampler == DUMMY_SAMPLER, combined))

    for slot, combined_samplers in by_slot.items():
        real = [name for dummy, name in combined_samplers if not dummy]
        if len(real) > 1:
            raise SystemExit(f"texture slot {slot} is sampled with more than one sampler: {real}")
        # texelFetch ignores the sampler, so a texture both loaded and sampled keeps one uniform: the sampled one.
        for dummy, name in combined_samplers:
            if dummy and real:
                glsl, count = re.subn(rf"^uniform [^;\n]*\b{name};\n", "", glsl, flags=re.M)
                if count != 1:
                    raise SystemExit(f"{name}: declared {count} times in the GLSL")
            glsl = re.sub(rf"\b{name}\b", f"{prefix}_t{slot}", glsl)
    return glsl


def add_missing_builtins(glsl):
    """Functions newer GLSL has and ES 3.00 lacks, defined after the precision statements where used."""
    if not re.search(r"\bfindLSB\(", glsl):
        return glsl
    glsl = re.sub(r"\bfindLSB\(", "mu_findLSB(", glsl)
    precision = list(re.finditer(r"^precision [^\n]*\n", glsl, flags=re.M))
    if not precision:
        raise SystemExit("no precision statement to put the helper functions after")
    end = precision[-1].end()
    return glsl[:end] + FIND_LSB + glsl[end:]


def main():
    src, dst = sys.argv[1], sys.argv[2]
    reflection = json.loads(run_spirv_cross([src, "--reflect"]))
    stage = stage_of(reflection)
    arguments = [src, "--es", "--version", "300", *varying_renames(reflection, stage)]
    if stage == "vert":
        arguments += ["--flip-vert-y", "--fixup-clipspace"]
    glsl = run_spirv_cross(arguments)
    glsl = rename_samplers(rename_uniform_blocks(glsl, reflection, stage), reflection, stage)
    glsl = add_missing_builtins(glsl)
    with open(dst, "w", encoding="utf-8", newline="\n") as output:
        output.write(glsl)


if __name__ == "__main__":
    main()
