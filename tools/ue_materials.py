"""Build native editable Unreal material masters from inside the Unreal Python commandlet.
No remote dependencies or third-party content plugins are needed.
"""

import unreal as u
import os

lib = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
base = "/Game/Runtime"
if not lib.does_directory_exist(base):
    lib.make_directory(base)


def graph(name, style="solid"):
    path = base + "/" + name
    if lib.does_asset_exist(path):
        m = lib.load_asset(path)
        mel.delete_all_material_expressions(m)
    else:
        m = tools.create_asset(name, base, u.Material, u.MaterialFactoryNew())
    assert m

    def node(kind, x, y, **kwargs):
        n = mel.create_material_expression(m, getattr(u, "MaterialExpression" + kind), x, y)
        for k, v in kwargs.items():
            n.set_editor_property(k, v)
        return n

    def con(a, b, inp="", out=""):
        if not mel.connect_material_expressions(a, out, b, inp):
            raise ValueError(f"{a} -> {b} {inp} {out}")
        return b

    def dest(a, inp, out=""):
        if not mel.connect_material_property(a, out, getattr(u.MaterialProperty, "MP_" + inp)):
            raise ValueError(f"{name} {inp}")

    def param(s, d, x, y):
        return node("ScalarParameter", x, y, parameter_name=s, default_value=d)

    def product(a, b, x, y):
        q = node("Multiply", x, y)
        con(a, q, "A")
        con(b, q, "B")
        return q

    m.set_editor_property("two_sided", style in ["foliage", "glass", "sky", "solid", "water", "ripple"])
    m.set_editor_property(
        "blend_mode",
        u.BlendMode.BLEND_MASKED
        if style == "foliage"
        else u.BlendMode.BLEND_TRANSLUCENT
        if style in ["glass", "soft", "water", "ripple"]
        else u.BlendMode.BLEND_OPAQUE,
    )
    if style in ["sky", "soft", "ripple"]:
        m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    else:
        m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_DEFAULT_LIT)
    if style == "sky":
        m.set_editor_property("is_sky", True)
    if style == "foliage":
        m.set_editor_property("opacity_mask_clip_value", 0.29)
    if style in ["glass", "water"]:
        m.set_editor_property(
            "translucency_lighting_mode", u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING
        )
    tex = node(
        "TextureSampleParameter2D",
        -1170,
        -220,
        parameter_name="Pattern",
        texture=lib.load_asset("/Engine/EngineResources/WhiteSquareTexture"),
    )
    tint = node(
        "VectorParameter", -1170, 160, parameter_name="Tint", default_value=u.LinearColor(1, 1, 1, 1)
    )
    if style == "sky":
        alt = node(
            "TextureSampleParameter2D",
            -1170,
            -640,
            parameter_name="DuskMap",
            texture=lib.load_asset("/Engine/EngineResources/WhiteSquareTexture"),
        )
        mix = node("LinearInterpolate", -740, -470)
        con(tex, mix, "A")
        con(alt, mix, "B")
        con(param("Dusk", 0, -1120, -810), mix, "Alpha")
        color = product(mix, tint, -505, -150)
        dest(product(color, param("Brightness", 1, -520, 170), -240, -150), "EMISSIVE_COLOR")
    else:
        if style == "water":
            uv = node("Panner", -1380, -210, speed_x=0.012, speed_y=0.021)
            con(uv, tex, "UVs")
        v = node("VertexColor", -1040, 388)
        # Runtime sRGB bytes were converted to linear by the loader.
        shade = product(tex, tint, -793, -130)
        color = product(shade, v, -563, -30)
        if style not in ["soft", "ripple"]:
            dest(color, "BASE_COLOR")
            dest(param("Metal", 0, -400, 235), "METALLIC")
            dest(param("Roughness", 0.67, -380, 363), "ROUGHNESS")
            dest(param("Specular", 0.36, -380, 498), "SPECULAR")
        if style in ["glass", "soft"]:
            alpha = param("Alpha", 0.32, -580, 790)
            mask = node("Multiply", -306, 790)
            con(tex, mask, "A", "A")
            con(alpha, mask, "B")
            dest(mask, "OPACITY")
        if style == "water":
            # Near the surface retain the silhouette of submerged arms.
            fade = node("DepthFade", -762, 962, opacity_default=1.0, fade_distance_default=125.0)
            opacity = node("LinearInterpolate", -315, 951)
            con(param("Shallow", 0.32, -749, 753), opacity, "A")
            con(param("Deep", 0.985, -748, 834), opacity, "B")
            con(fade, opacity, "Alpha")
            dest(opacity, "OPACITY")
        if style == "ripple":
            dest(v, "OPACITY", "A")
        if style == "foliage":
            dest(tex, "OPACITY_MASK", "A")
        dest(product(color, param("Emit", 0.0, -580, 610), -278, 108), "EMISSIVE_COLOR")
    # Force all runtime usage flags before cooking. No asset mutations during play.
    mel.set_material_usage(m, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    # Headless asset authoring uses the editor's deferred shader build.
    if not u.SystemLibrary.get_command_line().lower().count("nullrhi"):
        mel.recompile_material(m)
    assert lib.save_loaded_asset(m, False)
    u.log("N219 material ready " + name)


surface_only = "ningwater" in u.SystemLibrary.get_command_line().lower()
actions_only = "ningactions" in u.SystemLibrary.get_command_line().lower()
impacts_only = "ningimpacts" in u.SystemLibrary.get_command_line().lower()
# Match prepare-source.ps1. Never import unrelated recordings from Play/sound.
action_sounds = ("swing", "touch", "guard", "stamp", "swish", "bounce")
impact_sounds = ("scuff", "timber", "panel", "masonry")
game_sounds = (
    (
        "arrive",
        "bell",
        "bike",
        "bus",
        "campus",
        "car",
        "close",
        "door",
        "grass",
        "horn",
        "latch",
        "message",
        "music",
        "next",
        "pass",
        "rain",
        "return",
        "shutter",
        "splash",
        "start",
        "step",
        "step_alt",
        "train",
        "xie",
    )
    + action_sounds
    + impact_sounds
)
selected = (
    ()
    if surface_only
    else impact_sounds
    if impacts_only
    else action_sounds
    if actions_only
    else game_sounds
)
sound_dir = os.path.normpath(
    os.path.join(os.path.dirname(os.path.realpath(__file__)), "..", "Play", "sound")
)
sources = [os.path.join(sound_dir, name + ".wav") for name in sorted(selected)]
for file in sources:
    if not os.path.isfile(file):
        raise FileNotFoundError("Missing game sound: " + file)
for style in (
    []
    if actions_only or impacts_only
    else ["solid", "foliage", "sky", "glass", "water", "soft", "ripple"]
):
    if not surface_only or style in ["water", "ripple"]:
        graph("M_" + style, style)
u.log("N219 ALL MATERIALS SAVED")
audio_path = "/Game/Runtime/Audio"
if not lib.does_directory_exist(audio_path):
    lib.make_directory(audio_path)
tasks = []
for file in sources:
    task = u.AssetImportTask()
    task.set_editor_property("automated", True)
    task.set_editor_property("filename", file)
    task.set_editor_property("destination_path", audio_path)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    tasks.append(task)
tools.import_asset_tasks(tasks)
for file in sources:
    clip = os.path.splitext(os.path.basename(file))[0]
    wav = lib.load_asset(audio_path + "/" + clip)
    if not wav:
        raise RuntimeError("Audio import failed " + clip)
    wav.set_editor_property(
        "looping", clip in {"music", "train", "campus", "car", "bike", "bus", "rain"}
    )
    lib.save_loaded_asset(wav, False)
u.log("N219 imported " + str(len(tasks)) + " sounds")
