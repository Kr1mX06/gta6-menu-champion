import glob;from rendu import *;from PIL import Image
D=lambda h:charge((glob.glob(f'../candidats/{h}/*.gltf')+glob.glob(f'../modeles/{h}/*.gltf'))[0])[1]
hx=lambda c:np.array([int(c[i:i+2],16)/255 for i in(0,2,4)])**2.2
