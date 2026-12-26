"""Mobile asset set: smaller textures, baked audio, shaders, plus files.txt that drives unpacking on the device."""
import sys,shutil,hashlib,pathlib
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
root,out,audio=map(pathlib.Path,sys.argv[1:4]); data=out/'data'
if out.exists(): shutil.rmtree(out)
BIG={'castle_stone','castle_stone_dark','floor_tiles','cobblestone','chess_floor'}   # surfaces right under the camera keep full resolution
def tex(p):
    q=data/'assets/textures'/p.name; name=p.stem.rsplit('_',1)[0]
    if name in BIG or p.suffix=='.txt': shutil.copy(p,q); return
    im=Image.open(p); im=im.resize((im.width//2,im.height//2),Image.BOX); im.save(q,**({'quality':90} if p.suffix=='.jpg' else {'optimize':True}))
(data/'assets/textures').mkdir(parents=True)
with ThreadPoolExecutor(4) as ex: list(ex.map(tex,sorted((root/'assets/textures').iterdir())))
for d in ('ui','fonts','voice'): shutil.copytree(root/'assets'/d,data/'assets'/d)
shutil.copytree(audio,data/'assets/baked'); shutil.copytree(root/'engine/shaders',data/'shaders')
files=sorted(p for p in data.rglob('*') if p.is_file()); h=hashlib.sha1()
for p in files: h.update(p.read_bytes())
(out/'files.txt').write_text(h.hexdigest()+'\n'+'\n'.join(str(p.relative_to(data)) for p in files)+'\n')
print(len(files),'files',sum(p.stat().st_size for p in files)//1048576,'MB')
