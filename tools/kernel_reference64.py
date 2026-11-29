"""Independent OCP reference, not native CADWorkbench integration."""
import json
from OCP.BRepOffsetAPI import BRepOffsetAPI_MakeFilling
from OCP.BRepBuilderAPI import BRepBuilderAPI_MakeEdge, BRepBuilderAPI_Transform
from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox
from OCP.BRepAlgoAPI import BRepAlgoAPI_Common
from OCP.gp import gp_Pnt,gp_Trsf,gp_Ax1,gp_Dir,gp_Vec
from OCP.GeomAbs import GeomAbs_C0
from OCP.BRepCheck import BRepCheck_Analyzer
from OCP.GProp import GProp_GProps
from OCP.BRepGProp import BRepGProp
import math

def measure(shape,volume=False):
    props=GProp_GProps();(BRepGProp.VolumeProperties_s if volume else BRepGProp.SurfaceProperties_s)(shape,props);return props.Mass()
def main():
    reports=[]
    for label,points,expected in [('planar_quad',[(0,0,0),(10,0,0),(10,8,0),(0,8,0)],80),('warped_quad',[(0,0,0),(10,0,0),(10,8,2),(0,8,0)],None),('triangle',[(0,0,0),(10,0,0),(5,8,0)],40)]:
        fill=BRepOffsetAPI_MakeFilling()
        for i,p in enumerate(points):fill.Add(BRepBuilderAPI_MakeEdge(gp_Pnt(*p),gp_Pnt(*points[(i+1)%len(points)])).Edge(),GeomAbs_C0,True)
        fill.Build();assert fill.IsDone() and fill.G0Error()<=1e-5
        face=fill.Shape();area=measure(face);assert BRepCheck_Analyzer(face).IsValid() and area>0 and (expected is None or abs(area-expected)<1e-3)
        reports.append(dict(case=label,area_mm2=area,g0_error_mm=fill.G0Error(),status='PASS'))
    source=BRepPrimAPI_MakeBox(5,5,5).Shape()
    for angle,xyz,expected in [(30,(30,0,0),0),(-60,(0,30,0),0),(0,(1,0,0),100)]:
        r=gp_Trsf();r.SetRotation(gp_Ax1(gp_Pnt(),gp_Dir(0,0,1)),math.radians(angle));t=gp_Trsf();t.SetTranslation(gp_Vec(*xyz));copy=BRepBuilderAPI_Transform(source,t.Multiplied(r),True).Shape();common=BRepAlgoAPI_Common(source,copy);common.Build();assert common.IsDone() and BRepCheck_Analyzer(copy).IsValid() and abs(measure(copy,True)-125)<1e-6
        overlap=measure(common.Shape(),True);assert abs(overlap-expected)<1e-6
        reports.append(dict(case='rigid_placement',angle=angle,offset=xyz,overlap_mm3=overlap,status='PASS'))
    print(json.dumps(reports,indent=2))
if __name__=='__main__':main()
