from uni import D,np,I
from rendu import *
def L(n):
    a=(np.asarray(I.open(f'../tenue_blanche/{n}.png').convert('RGB'))/255.)**2.2;return a
def vue(nom,h,cen,ang,ech,w=700,hh=460):
    c=L(nom);S=len(c)
    def tex(m,uv):
        q=(uv%1)*S-.5;j=np.floor(q).astype(int);f=q-j;g=lambda a,b:c[(j[:,1]+b)%S,(j[:,0]+a)%S];fx=f[:,:1];fy=f[:,1:];return (g(0,0)*(1-fx)+g(1,0)*fx)*(1-fy)+(g(0,1)*(1-fx)+g(1,1)*fx)*fy,None
    r=rend(D(h),ang,0,w,hh,tex=tex,cen=np.array(cen),ech=ech);return (np.clip(r/255.,0,1)**.8*255).astype('u1')
V='36529b073df3de94';P='41fd0cfaba1214be'
o=np.vstack([np.hstack([vue('g_veste_A_relue',V,(.105,.442,.1),14,7500),vue('l_veste_2k_relue',V,(.105,.442,.1),14,7500)]),np.hstack([vue('l_veste_2k_relue',V,(0,.40,-.1),180,1900),vue('l_pantalon_relue',P,(-.135,-.215,.05),-10,7500)])]);I.fromarray(o).save('../choix/croco_vue4.png')
