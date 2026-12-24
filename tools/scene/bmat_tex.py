"""기록책 그림에 쓰는 재질과 책상 위 물건"""
import bpy,math,numpy as np
def nt(n):
    m=bpy.data.materials.new(n);m.use_nodes=True;t=m.node_tree;return m,t,t.links.new,t.nodes.new,t.nodes['Principled BSDF']
def plain(n,c,r=.8,metal=0):
    m,t,L,N,p=nt(n);p.inputs['Base Color'].default_value=(*c,1);p.inputs['Roughness'].default_value=r;p.inputs['Metallic'].default_value=metal;return m
def paper(n,f):
    m,t,L,N,p=nt(n);a=N('ShaderNodeTexImage');a.image=bpy.data.images.load(f+'_A.png');a.extension='EXTEND';h=N('ShaderNodeTexImage');h.image=bpy.data.images.load(f+'_H.png');h.image.colorspace_settings.name='Non-Color';b=N('ShaderNodeBump');b.inputs['Strength'].default_value=.35;b.inputs['Distance'].default_value=.0012;L(h.outputs[0],b.inputs['Height']);L(b.outputs[0],p.inputs['Normal']);L(a.outputs[0],p.inputs['Base Color']);L(a.outputs[1],p.inputs['Alpha']);p.inputs['Roughness'].default_value=.9;p.inputs['Specular IOR Level'].default_value=.2;return m
def tex(n,k,sc,tint,bump=1,rough=None):
    m,t,L,N,p=nt(n);c=N('ShaderNodeTexCoord');mp=N('ShaderNodeMapping');mp.inputs['Scale'].default_value=sc;L(c.outputs['Object'],mp.inputs[0]);a=N('ShaderNodeTexImage');a.image=bpy.data.images.load(f'/home/claude/scene/tex/{k}_A.png',check_existing=True);a.image.alpha_mode='CHANNEL_PACKED';L(mp.outputs[0],a.inputs[0]);x=N('ShaderNodeMix');x.data_type='RGBA';x.blend_type='MULTIPLY';x.inputs[0].default_value=1;L(a.outputs[0],x.inputs[6]);x.inputs[7].default_value=(*tint,1);L(x.outputs[2],p.inputs['Base Color'])
    b=N('ShaderNodeBump');b.inputs['Strength'].default_value=.5*bump;b.inputs['Distance'].default_value=.002;L(a.outputs[0],b.inputs['Height']);L(b.outputs[0],p.inputs['Normal']);p.inputs['Roughness'].default_value=rough or .7;return m
def cover(n): return tex(n,'hemp',(4,4,4),(.62,.36,.13),1.,.75)
def table(): return tex('table','wood',(1.1,1.1,1),(.36,.25,.18),1.,.55)
def props(P2,H):
    """책 오른쪽 위의 붓 한 자루"""
    def rod(a,b,ra,rb,mat,seg=24):
        a,b=np.array(a),np.array(b);d=b-a;l=np.linalg.norm(d);bpy.ops.mesh.primitive_cone_add(vertices=seg,radius1=ra,radius2=rb,depth=l,location=(a+b)/2);o=bpy.context.object;import mathutils;o.rotation_euler=mathutils.Vector(d).to_track_quat('Z','Y').to_euler();o.data.materials.append(mat);bpy.ops.object.shade_smooth()
    bam=plain('bam',(.36,.21,.085),.4);dark=plain('dk',(.05,.03,.02),.5);hr=plain('hr',(.018,.015,.013),.45)
    a=np.array(P2(1742,250,9));b=np.array(P2(1722,760,9));d=(b-a)/np.linalg.norm(b-a)
    rod(a,b,.0075,.0075,bam);rod(b,b+d*.022,.0085,.0095,dark);rod(b+d*.022,b+d*.05,.0095,.0088,hr);rod(b+d*.05,b+d*.098,.0088,.0006,hr);rod(a-d*.012,a,.0088,.0080,dark)
    for t in(.28,.55,.8): q=a+(b-a)*t;rod(q-d*.0012,q+d*.0012,.0080,.0080,dark)
