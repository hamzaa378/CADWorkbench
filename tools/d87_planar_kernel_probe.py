"""Independent OCP probe of the D87 test fixture, not the native SceneDocument."""
import json
import math
from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox
from OCP.gp import gp_Pnt, gp_Trsf, gp_Vec, gp_Ax1, gp_Dir
from OCP.BRepBuilderAPI import BRepBuilderAPI_Transform
from OCP.BRepAlgoAPI import BRepAlgoAPI_Common
from OCP.BRepGProp import BRepGProp
from OCP.GProp import GProp_GProps
from OCP.BRepCheck import BRepCheck_Analyzer


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def volume(shape):
    props = GProp_GProps()
    BRepGProp.VolumeProperties_s(shape, props)
    return props.Mass()


def intersection(a, b):
    common = BRepAlgoAPI_Common(a, b)
    common.Build()
    require(common.IsDone(), 'Boolean common failed')
    return volume(common.Shape())


def run():
    base = BRepPrimAPI_MakeBox(50, 35, 5).Shape()
    child = BRepPrimAPI_MakeBox(gp_Pnt(5, 8, 5), 6, 4, 3).Shape()
    fixture = BRepPrimAPI_MakeBox(gp_Pnt(25, 8, 5), 6, 4, 3).Shape()

    def move(du, angle):
        t = gp_Trsf()
        t.SetRotation(gp_Ax1(gp_Pnt(5, 8, 5), gp_Dir(0, 0, 1)), math.radians(angle))
        old = t.TranslationPart()
        t.SetTranslationPart(gp_Vec(old.X() + du, old.Y(), old.Z()))
        result = BRepBuilderAPI_Transform(child, t, True).Shape()
        require(BRepCheck_Analyzer(result).IsValid(), 'Transformed solid invalid')
        return result

    samples = [round(intersection(move(40*i/8, 0), fixture), 9) for i in range(9)]
    require(abs(samples[0])+abs(samples[-1]) < 1e-7 and abs(samples[4]-72) < 1e-7,
            'Clear endpoint / obstructed midpoint test failed')
    safe = [intersection(move(5*i/6, 90*i/6), fixture) for i in range(7)]
    require(max(safe) < 1e-7, 'Safe sample fixture overlap')
    m = move(5, 90)
    require(abs(volume(m)-72) < 1e-7 and abs(intersection(m, base)) < 1e-7,
            'Rigid volume or parent interference test failed')
    return {'scope': 'Independent OCP geometry probe; not native application acceptance',
            'status': 'PASS', 'sampled_fixture_overlap_mm3': samples,
            'safe_sample_max_fixture_overlap_mm3': max(safe),
            'safe_final_solid_volume_mm3': volume(m),
            'safe_final_parent_overlap_mm3': intersection(m, base)}


if __name__ == '__main__':
    print(json.dumps(run(), indent=2))
