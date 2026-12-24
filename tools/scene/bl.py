import bpy,numpy as np,math,mathutils
from human import *
def reset(): bpy.ops.wm.read_factory_settings(use_empty=True)
def obj(name,V,F,uv=None,smooth=True):
    """Unreal 좌표(cm)를 Blender 좌표(m, y 반전)로"""
    me=bpy.data.meshes.new(name);FF=[]
    for f in F: g=list(dict.fromkeys(int(x) for x in f));FF.append(g)
    me.from_pydata((np.asarray(V)*[.01,-.01,.01]).tolist(),[],FF);me.update()
    if uv is not None:
        l=me.uv_layers.new(name='UVMap');U,FT=uv;k=0
        for f,ft in zip(F,FT):
            seen=[];t=[]
            for a,b in zip(f,ft):
                if a not in seen: seen.append(a);t.append(b)
            for b in t: l.data[k].uv=U[b];k+=1
    if smooth: me.polygons.foreach_set('use_smooth',[True]*len(me.polygons))
    o=bpy.data.objects.new(name,me);bpy.context.scene.collection.objects.link(o);return o
def baked(o):
    """수정자를 적용한 결과를 Unreal 좌표의 (V,N,UV,F삼각형)로"""
    dg=bpy.context.evaluated_depsgraph_get();e=o.evaluated_get(dg);me=e.to_mesh();me.calc_loop_triangles()
    nv=len(me.vertices);nl=len(me.loops);co=np.zeros(nv*3);me.vertices.foreach_get('co',co);co=co.reshape(-1,3);li=np.zeros(nl,int);me.loops.foreach_get('vertex_index',li);no=np.array([v.vector for v in me.corner_normals]) if len(me.corner_normals) else np.zeros((nl,3))
    uv=np.zeros(nl*2)
    if me.uv_layers: me.uv_layers[0].uv.foreach_get('vector',uv)
    uv=uv.reshape(-1,2);t=np.zeros(len(me.loop_triangles)*3,int);me.loop_triangles.foreach_get('loops',t)
    key=np.c_[li,np.round(uv*8192).astype(int),np.round(no*200).astype(int)];_,first,inv=np.unique(key,axis=0,return_index=True,return_inverse=True);e.to_mesh_clear()
    V=co[li[first]]*[100,-100,100];N=no[first]*[1,-1,1];U=uv[first].copy();U[:,1]=1-U[:,1];return V,N,U,inv.ravel()[t].reshape(-1,3)
