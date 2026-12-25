"""port_assets.py <repo>: the launcher (private/launcher) and the on-screen buttons, from the player's own copy: work/arc (eaf.py),
work/*.ttf (gfx_ttf.py), work/snd + work/se (awb.py), and private/scenes/{menu,options,title}.png, pictures of the game's own menus
without their text, taken from a PC run (pc_run.sh; frames 1380, 1968 and 888 of the run written in the README)."""
import os, sys, subprocess, shutil
from PIL import Image, ImageFilter
R = os.path.abspath(sys.argv[1]); W = R + '/work'; O = R + '/private/launcher'; T = 'PCSE00005'; os.makedirs(O + '/a', exist_ok=True)
sys.path.insert(0, R + '/tools'); import emz
LEG = os.path.dirname(R) + '/RaymanLegends-PSVitaRecomp'; LIB = os.path.expanduser('~/.local/share/ProjectNativ/Nativ/library/decrypted/') + T + '/app0'
ui = lambda p: dict(emz.images(f'{W}/arc/ui/{p}.emz'))
def trim(im): return im.crop(im.getchannel('A').point(lambda v: 255 if v > 8 else 0).getbbox())
def ogg(src, name, *a): subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', src, *a, '-c:a', 'libvorbis', '-q:a', '3', f'{O}/a/{name}.ogg'], check=True)
subprocess.run([sys.executable, R + '/tools/touch_plain.py', f'{R}/nativ/packs/{T}/touch.png', 'L'], check=True)
for f, n in (('rodin', 'port'), ('seurat', 'text')): shutil.copy(f'{W}/{f}.ttf', f'{O}/a/{n}.ttf')
for n in ('menu', 'options', 'title'):
    im = Image.open(f'{R}/private/scenes/{n}.png').convert('RGB').resize((1920, 1088), Image.LANCZOS)
    im.filter(ImageFilter.UnsharpMask(2.2, 70, 2)).save(f'{O}/a/{n}.jpg', quality=90)
b = ui('trophy_viewer/trophy_viewer')[1].convert('RGBA'); g = lambda *q: trim(b.crop(q)).resize((132, 132), Image.LANCZOS)   # the corner buttons
g(0, 0, 50, 51).save(O + '/a/back.png'); g(0, 74, 53, 126).save(O + '/a/ok.png')
c = ui('common/window_cursor/window_cursor_delux/linkage/window_cursor_delux'); c[0].convert('RGBA').crop((0, 0, 256, 28)).save(O + '/a/cursor.png'); trim(c[1].convert('RGBA')).save(O + '/a/glint.png')
for n, s in (('move', 'cursor_c'), ('ok', 'decision_c'), ('back', 'cancel_c'), ('check', 'scroll_c')): ogg(f'{W}/se/{s}.wav', n)
ogg(W + '/snd/BGM_MAIN/000.wav', 'music')
ic = Image.open(LIB + '/sce_sys/icon0.png').convert('RGBA').resize((512, 512), Image.LANCZOS); ic.save(R + '/private/launcher.png'); ic.resize((128, 128), Image.LANCZOS).save(O + '/a/icon.png')
shutil.copy(LEG + '/private/launcher/a/canal.jpg', O + '/a/canal.jpg'); shutil.copy(f'{R}/nativ/packs/{T}/launcher/index.html', O + '/index.html')
