# プロモーション映像を作る。使い方は README.md
import subprocess,sys,os,re
from concurrent.futures import ThreadPoolExecutor
import numpy as np
HERE=os.path.dirname(os.path.abspath(__file__)).replace('\\','/')
SRC,OUT,TMP=[p.replace('\\','/') for p in sys.argv[1:4]]
SND=HERE+'/../../2026_winter/data/Sound/'
EDGE='C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'
FPS=30;SR=48000
os.makedirs(TMP,exist_ok=True)
def run(a): 
    r=subprocess.run(a,capture_output=True)
    if r.returncode: raise SystemExit(' '.join(a)+'\n'+r.stderr.decode('utf8','replace')[-2000:])
    return r.stdout
# 名前, 元の動画の秒, 長さ(秒), 指定(bar=黒帯, flash=頭を白く, z=拡大, fin/fout=フェード)。None は黒
S=[('dawn',171.6,4.0,dict(bar=1,fin=1.0)),('sword',281.25,.8,dict(bar=1)),('fall',282.4,.8,dict(bar=1)),('land',283.45,1.5,dict(bar=1)),('b1',None,.9,{}),
('kick1',289.0,1,dict(flash=1)),('run1',237.4,1,{}),('run2',332.7,1,{}),('kick2',414.4,1,{}),('run3',452.35,1,{}),
('ring',348.0,1.5,dict(flash=1)),('air',353.0,1,{}),('burst',472.0,1.5,{}),('skill1',420.5,1.5,{}),('skill2',33.7,1.5,{}),
('assa',233.4,2,dict(flash=1)),('stab',474.5,2,{}),
('break',582.0,3.5,dict(flash=1)),('baz',423.05,1.5,{}),
('ult1',324.4,1.5,dict(flash=1)),('ketsu1',326.65,1.5,{}),('ult2',440.4,1.5,{}),('ketsu2',442.7,2,{}),('ketsu3',141.2,1.5,{}),
('rain',198.95,2,dict(flash=1)),('king',510.95,1.5,dict(z=1.6,cy=.46)),('kfight',517.5,1.5,{}),('kskill',528.1,1,{}),('kbomb1',530.65,1.5,{}),('kult',535.4,1.5,{}),('kbomb2',545.75,1.5,{}),('klast',548.5,1,{}),
('fin',549.95,5.3,dict(flash=1)),('b2',None,.7,{}),('title',0,6,dict(fout=1.2))]
AT={};t=0
for n,s,d,o in S: AT[n]=(t,s,d);t=round(t+d,3)
TOTAL=t
def T(n,src): return AT[n][0]+src-AT[n][1]   # 元の動画の秒 → 完成の秒
# 字幕: 画像, 出る秒, 消える秒
CAP=[('in1',1.7,4.7),('run',AT['kick1'][0],AT['kick1'][0]+3),('cut',AT['ring'][0],AT['ring'][0]+2.5),('kill',AT['assa'][0],AT['assa'][0]+2),('steal',AT['break'][0],AT['break'][0]+2.2),('ult',AT['ult1'][0],AT['ult1'][0]+1.5),('boss',AT['king'][0],AT['king'][0]+3)]
def seg(i):
    n,s,d,o=S[i];f=f'{TMP}/s{i:02d}.mp4';fr=round(d*FPS)
    enc=['-frames:v',str(fr),'-an','-r',str(FPS),'-c:v','libx264','-preset','veryfast','-crf','12','-pix_fmt','yuv420p',f]
    if s is None: run(['ffmpeg','-v','error','-y','-f','lavfi','-i',f'color=black:s=1920x1080:r={FPS}']+enc);return
    z=o.get('z',1);v=[f'fps={FPS}']
    if z>1: v.append(f"crop=iw/{z}:ih/{z}:(iw-iw/{z})/2:(ih-ih/{z})*{o.get('cy',.5)}")
    v+=['scale=1920:1080:flags=lanczos','setsar=1','unsharp=5:5:0.5','eq=contrast=1.05:saturation=1.1:gamma=1.1']
    if o.get('flash'): v.append('fade=in:0:4:color=white')
    if o.get('fin'): v.append(f"fade=in:st=0:d={o['fin']}")
    if o.get('fout'): v.append(f"fade=out:st={d-o['fout']}:d={o['fout']}")
    if o.get('bar'): v.append('drawbox=0:0:iw:132:black:fill,drawbox=0:ih-132:iw:132:black:fill')
    run(['ffmpeg','-v','error','-y','-threads','4','-ss',str(s),'-t',str(d+.2),'-i',SRC,'-vf',','.join(v)]+enc)
def cap(c):
    subprocess.run([EDGE,'--headless=new','--disable-gpu','--hide-scrollbars','--mute-audio',f'--user-data-dir={TMP}/edge_{c}','--default-background-color=00000000','--window-size=1920,1080',f'--screenshot={TMP}/c_{c}.png',f'file:///{HERE}/telop.html#{c}'],capture_output=True)
    if not os.path.exists(f'{TMP}/c_{c}.png'): raise SystemExit('字幕の画像を作れない '+c)
def load(f,ss=0,d=None):
    a=['ffmpeg','-v','error','-ss',str(ss)]+(['-t',str(d)] if d else [])+['-i',SND+f,'-ac','2','-ar',str(SR),'-f','f32le','-']
    return np.frombuffer(run(a),np.float32).reshape(-1,2).copy()
def audio():
    m=np.zeros((int((TOTAL+1)*SR),2),np.float32)
    def put(x,t,db,fi=0,fo=0):
        x=x*10**(db/20)
        if fi: k=int(fi*SR);x[:k]*=np.linspace(0,1,k)[:,None]
        if fo: k=min(int(fo*SR),len(x));x[-k:]*=np.linspace(1,0,k)[:,None]
        i=int(t*SR);x=x[:len(m)-i];m[i:i+len(x)]+=x
    a=AT['kick1'][0];b=AT['fin'][0];ti=T('title',1.42)
    put(load('BGM/as_title_piano_1083450.ogg',0,7.3),0,5,.5,1.2)
    put(load('BGM/as_boss_kingmech_152401.ogg',45.31-(AT['ult1'][0]-a),b-a),a,-5,0,.02)   # 曲が大きくなる所を「解き放つ」に合わせる
    put(load('BGM/as_title_taiko_1285588.ogg',28.32,TOTAL-ti),ti,-2,0,1.6)
    P='SE/Player/';B='SE/Boss/'
    C=[('sword',281.25,P+'FallRush',-8),('land',283.55,P+'HeavyLanding',-3),
    *[('kick1',x,P+'WallKick',-7) for x in(289.15,289.37,289.61,289.86)],('run1',237.41,P+'Jump',-9),('run2',332.86,P+'WallKick',-7),('run2',333.53,P+'Jump',-9),*[('kick2',x,P+'WallKick',-7) for x in(414.57,414.73,414.91,415.13)],('run3',452.35,P+'Jump',-9),
    ('ring',348.0,P+'HitSlash',-6),('ring',348.26,P+'ChargeSwing',-8),('ring',348.7,P+'HitSkill',-6),('air',353.17,P+'HitSlash',-7),('air',353.45,P+'HitSlash',-5),('burst',472.4,P+'HitSlash',-7),('burst',472.69,P+'HitSkill',-5),
    ('skill1',420.69,P+'HitSkill',-6),('skill1',420.93,P+'HitSlash',-7),('skill1',421.29,P+'ChargeSwing',-8),('skill2',33.92,P+'HitSkill',-6),('skill2',34.06,P+'HitSlash',-7),
    ('assa',233.81,P+'ExecutePress',-7),('assa',234.31,P+'AirAssasinKill',-4),('stab',474.5,P+'PartBrokenReady',-8),('stab',475.76,P+'PartBrokenStab',-3),('stab',476.2,P+'HitBlood',-6),
    ('break',582.2,P+'ChargeWave',-5),('break',582.58,P+'PartBreak',-6),('break',584.6,P+'KessatsuHit',-6),('break',584.88,B+'BossExplode',-4),('baz',423.09,P+'KessatsuHit',-6),('baz',423.9,B+'BossExplode',-4),
    ('ult1',324.4,P+'UltChargeAbsorb',-7),('ult1',324.95,P+'UltBurst',-4),('ketsu1',326.76,P+'KessatsuHit',-3),('ult2',440.45,P+'UltAbsorb',-8),('ult2',440.95,P+'UltBurst',-5),('ketsu2',442.76,P+'KessatsuHit',-3),('ketsu2',443.95,B+'BossExplode',-4),('ketsu3',141.47,P+'HitSkill',-6),('ketsu3',142.0,P+'KessatsuHit',-4),
    ('rain',198.95,B+'BossMissileWarn',-8),('rain',199.02,B+'BossMissileFall',-9),('rain',199.7,B+'BossExplode',-6),('rain',200.2,B+'BossExplode',-7),('rain',200.65,B+'BossExplode',-4),('king',510.95,B+'BossRoar',-3),
    ('kfight',517.73,P+'HitSlash',-7),('kfight',518.08,P+'HitSlash',-7),('kfight',518.4,B+'BossSwing',-6),('kskill',528.27,P+'HitSkill',-6),('kskill',528.54,P+'PartBreak',-6),('kbomb1',531.22,B+'BossGatlingExplode',-4),('kult',535.4,P+'UltChargeAbsorb',-7),('kult',535.95,P+'UltBurst',-4),('kbomb2',546.2,B+'BossGatlingExplode',-4),('klast',548.7,B+'BossExplode',-7),('klast',549.16,P+'HitSlash',-6),
    ('fin',549.97,P+'FinisherPowerDown',-3),('fin',550.26,P+'FinisherCharge',-3),('fin',551.35,P+'FinisherJump',-4),('fin',552.18,P+'FinisherSlash',-1),('fin',553.3,P+'FinisherSplit',-1),
    ('title',1.34,P+'ChargeSwing',-5),('title',1.42,P+'HitSlash',-3)]
    for n,s,f,db in C: put(load(f+'.wav'),max(T(n,s),0),db)
    m=m[:int(TOTAL*SR)];k=int(.3*SR);m[-k:]*=np.linspace(1,0,k)[:,None]
    m.astype(np.float32).tofile(TMP+'/a.f32')
    raw=['-f','f32le','-ar',str(SR),'-ac','2','-i',TMP+'/a.f32']
    lim='volume={}dB,alimiter=limit=0.84:level=false:attack=2:release=60'
    def lufs(g): 
        e=subprocess.run(['ffmpeg','-hide_banner']+raw+['-af',lim.format(g)+',ebur128=peak=true','-f','null','-'],capture_output=True).stderr.decode('utf8','replace')
        return float(re.findall(r'I:\s+(-?[\d.]+) LUFS',e)[-1])
    g=0
    for _ in range(4): g+=-14-lufs(g)          # YouTube の基準 -14LUFS に合わせる
    run(['ffmpeg','-v','error','-y']+raw+['-af',lim.format(round(g,2)),'-c:a','pcm_s24le',TMP+'/a.wav'])
with ThreadPoolExecutor(6) as ex:
    j=[ex.submit(audio)]+[ex.submit(cap,c[0]) for c in CAP]+[ex.submit(seg,i) for i in range(len(S))]
    for x in j: x.result()
open(TMP+'/l.txt','w').write(''.join(f"file 's{i:02d}.mp4'\n" for i in range(len(S))))
inp=[];fc='';last='0:v'
for i,(c,a,b) in enumerate(CAP):
    inp+=['-loop','1','-framerate',str(FPS),'-t',str(b-a),'-i',f'{TMP}/c_{c}.png']
    fi=.8 if c=='in1' else .12
    fc+=f"[{i+1}:v]format=rgba,fade=in:st=0:d={fi}:alpha=1,fade=out:st={b-a-.3}:d=0.3:alpha=1,setpts=PTS+{a}/TB[c{i}];"
    x="0" if c=='in1' else f"60*pow(max(0\\,1-(t-{a})/0.25)\\,3)"
    fc+=f"[{last}][c{i}]overlay=x='{x}':y=0:eof_action=pass[v{i}];";last=f'v{i}'
run(['ffmpeg','-v','error','-y','-f','concat','-safe','0','-i',TMP+'/l.txt']+inp+['-i',TMP+'/a.wav','-filter_complex',fc.rstrip(';'),'-map',f'[{last}]','-map',f'{len(CAP)+1}:a','-c:v','libx264','-preset','medium','-crf','17','-pix_fmt','yuv420p','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-c:a','aac','-b:a','320k','-movflags','+faststart','-t',str(TOTAL),OUT])
print('長さ',TOTAL,{k:v[0] for k,v in AT.items()})
