"""Run with UnrealEditor-Cmd -run=pythonscript before cooking the Android package."""
import os
import unreal as ue
lib = ue.MaterialEditingLibrary
props = ue.MaterialProperty
tools = ue.AssetToolsHelpers.get_asset_tools()
folder = '/Game/Drive'
ue.EditorAssetLibrary.make_directory(folder)
# A fresh commandlet has not discovered engine content on its first run.
registry = ue.AssetRegistryHelpers.get_asset_registry()
registry.scan_paths_synchronous(["/Engine/EngineSky/VolumetricClouds", folder], True)


def prepare_cloud_material():
    # Cook one instance and its referenced textures with the other Drive
    # assets. Keep edits to the project's instance on subsequent builds.
    assets = ue.EditorAssetLibrary
    path = folder + "/MI_NeonSky"
    existing = assets.does_asset_exist(path)
    if existing:
        instance = assets.load_asset(path)
    else:
        source = "/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst"
        if not assets.does_asset_exist(source):
            raise RuntimeError("Missing engine volumetric cloud material " + source)
        instance = assets.duplicate_asset(source, path)
    if not isinstance(instance, ue.MaterialInstanceConstant):
        raise RuntimeError("Expected a cloud material instance at " + path)
    base = instance.get_base_material()
    if not base or base.get_editor_property("material_domain") != ue.MaterialDomain.MD_VOLUME:
        raise RuntimeError("Expected a Volume domain material at " + path)
    if existing:
        return
    # Enable the third 3D noise sample only on materials exposing this
    # switch. Keep all of the engine's authored noise scales and weights.
    for name in lib.get_static_switch_parameter_names(base) or ():
        if str(name).casefold() == "usenoise3":
            if not lib.get_material_instance_static_switch_parameter_value(instance, name):
                # UE 5.8.4 leaves the setter return flag false even on success.
                # Read back the effective switch after updating the instance.
                lib.set_material_instance_static_switch_parameter_value(instance, name, True)
                lib.update_material_instance(instance)
                if not lib.get_material_instance_static_switch_parameter_value(instance, name):
                    raise RuntimeError("Could not enable UseNoise3 on " + path)
            break
    if not assets.save_loaded_asset(instance, only_if_is_dirty=False):
        raise RuntimeError("Could not save cloud material " + path)


prepare_cloud_material()


def generate(name):
    path = folder + '/' + name
    if ue.EditorAssetLibrary.does_asset_exist(path):
        ue.log('Keeping existing material ' + path)
        return
    material = tools.create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
    if not material:
        raise RuntimeError(path)
    material.set_editor_property("used_with_instanced_static_meshes", True)

    def node(kind, x, y, **values):
        exp = lib.create_material_expression(material, kind, x, y)
        for key, val in values.items():
            exp.set_editor_property(key, val)
        return exp

    def output(exp, slot):
        if not lib.connect_material_property(exp, "", slot):
            raise RuntimeError(name + " missing output " + str(slot))

    def custom(code, x, y, **sources):
        inputs = []
        for key in sources:
            inp = ue.CustomInput()
            inp.set_editor_property("input_name", key)
            inputs.append(inp)
        expr = node(ue.MaterialExpressionCustom, x, y,
                    output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3,
                    inputs=inputs, code=code)
        for key, source in sources.items():
            if not lib.connect_material_expressions(source, "", expr, key):
                raise RuntimeError(name + " missing input " + key)
        return expr

    tint = node(ue.MaterialExpressionVectorParameter, -960, 0, parameter_name="Tint",
                default_value=ue.LinearColor(.11,.17,.26,1))
    pos = node(ue.MaterialExpressionWorldPosition, -960, 300)
    finish = node(ue.MaterialExpressionScalarParameter, -330, 560, parameter_name="Finish", default_value=.28)
    if name == "M_Body":
        material.set_editor_property("two_sided", True)
        color = node(ue.MaterialExpressionVertexColor, -920, -280)
        output(color, props.MP_BASE_COLOR)
        output(node(ue.MaterialExpressionConstant, -200, 100, r=.215), props.MP_ROUGHNESS)
        output(node(ue.MaterialExpressionConstant, -200, 260, r=.51), props.MP_METALLIC)
        lamps = node(ue.MaterialExpressionMultiply, -660, -220)
        for pin, dest in (("", "A"), ("A", "B")):
            if not lib.connect_material_expressions(color, pin, lamps, dest):
                raise RuntimeError("Body lamp mask connection failed")
        output(custom("return RGB.rgb * 4.0;", -390, -180, RGB=lamps), props.MP_EMISSIVE_COLOR)
    elif name == "M_City":
        normal = node(ue.MaterialExpressionPixelNormalWS, -960, 560)
        glow = custom("""
float3 p = float3(WorldPos.xyz) * .01;
float2 uv = float2(abs(N.x) > .5 ? p.y : p.x, p.z)*float2(.68,.32);
float2 v=abs(frac(uv)-.5);
float seed=frac(sin(dot(floor(uv),float2(7.81,39.13)))*4728.04);
float glass=step(max(v.x,v.y),.425)*step(.044,v.x);
float mask=step(.70,seed)*glass;
return mask*lerp(float3(1.7,.56,.18),float3(.17,.72,1.54),step(.89,seed));
""", -414, 260, WorldPos=pos, N=normal)
        output(glow, props.MP_EMISSIVE_COLOR)
        output(tint, props.MP_BASE_COLOR)
        output(finish, props.MP_ROUGHNESS)
    elif name == "M_Road":
        road_type = node(ue.MaterialExpressionScalarParameter, -740, 680,
                         parameter_name="RoadType", default_value=2.)
        # Transform the cube once per vertex. The road is 20 m across 100 local cm.
        space = ue.MaterialPositionTransformSource
        local = node(ue.MaterialExpressionTransformPosition, -730, -270,
                     transform_source_type=space.TRANSFORMPOSSOURCE_WORLD,
                     transform_type=space.TRANSFORMPOSSOURCE_INSTANCE)
        interp = node(ue.MaterialExpressionVertexInterpolator, -510, -260)
        if not (lib.connect_material_expressions(pos, "", local, "") and
                lib.connect_material_expressions(local, "", interp, "")):
            raise RuntimeError("Road position transform failed")
        lanes = custom("""
float2 m = float2(WorldPos.xy)*.01;
// UE +X north, +Y east. Type 10 runs east, 11 is an intersection,
// 18 is a curved segment belonging to a 125 m radius mountain pass.
if(abs(RoadType-10.)<.5 || abs(RoadType-27.)<.5) m=m.yx;
float x=m.y-250.*round(m.y/250.);
if(abs(RoadType-19.)<.5) x=.20*LocalPos.y;
if(abs(RoadType-27.)<.5) x=.20*LocalPos.x;
if(abs(RoadType-18.)<.5) {
    float2 local=m.yx-floor(m.yx/5000.)*5000.;
    float right=step(625.,local.x);
    float2 center=float2(lerp(250.,1000.,right),
                         right>.5 ? (local.y<625.?375.:875.) : 625.);
    float2 rel=local-center;
    x=length(rel)-125.;
    m.x=125.*atan2(rel.y,rel.x);
}
float dash=(1.-smoothstep(.05,.09,abs(frac(x*.25+.5)-.5)*4.))*step(frac(m.x/9.),.44);
float edgeStripe=1.-smoothstep(.06,.14,abs(abs(x)-8.04));
float grain=frac(sin(dot(floor(m*63.),float2(11.32,5.78)))*9132.);
float visible=step(.5,abs(RoadType-11.));
return TintColor.rgb*.33+grain*.022+visible*(dash*.6+edgeStripe*float3(.92,.55,.08));
""", -360, 0, WorldPos=pos, TintColor=tint, RoadType=road_type, LocalPos=interp)
        output(lanes, props.MP_BASE_COLOR)
        output(node(ue.MaterialExpressionConstant, -300, 340, r=.145), props.MP_ROUGHNESS)
    elif name == "M_Lamp":
        output(custom("return TintColor.rgb*6.0;", -380, 140, TintColor=tint), props.MP_EMISSIVE_COLOR)
    else:
        output(tint, props.MP_BASE_COLOR)
        output(finish, props.MP_ROUGHNESS)
        output(node(ue.MaterialExpressionConstant, -334, 300, r=.43), props.MP_METALLIC)
    lib.recompile_material(material)
    if not ue.EditorAssetLibrary.save_loaded_asset(material, only_if_is_dirty=False):
        raise RuntimeError("Could not save " + path)

for asset in ("M_Paint", "M_Lamp", "M_Road", "M_City", "M_Body"):
    generate(asset)


def import_loop(index):
    name = f"motor{index}"
    path = folder + "/" + name
    if ue.EditorAssetLibrary.does_asset_exist(path):
        return
    root = ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())
    src = os.path.join(root, "Preview", "assets", name + ".wav")
    if not os.path.isfile(src):
        raise FileNotFoundError(src)
    task = ue.AssetImportTask()
    task.set_editor_property("automated", True)
    task.set_editor_property("filename", src)
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("save", True)
    tools.import_asset_tasks([task])
    if not isinstance(ue.EditorAssetLibrary.load_asset(path), ue.SoundWave):
        raise RuntimeError("Sound wave import failed " + path)


for index in range(4, 8):
    import_loop(index)
