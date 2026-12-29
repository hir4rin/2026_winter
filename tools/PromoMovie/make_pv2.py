# プロモーション映像 v2。ゲームのコピーで自動で撮ったコマ(1080p・60fps・HUDなし)から作る。使い方は README.md
# python make_pv2.py コマのフォルダ(r0〜r11 がある所) 出力.mp4 一時フォルダ
import subprocess,sys,os,re,csv
from concurrent.futures import ThreadPoolExecutor
import numpy as np
HERE=os.path.dirname(os.path.abspath(__file__)).replace('\\','/')
SRC,OUT,TMP=[p.replace('\\','/') for p in sys.argv[1:4]]
SND=HERE+'/../../2026_winter/data/Sound/'
EDGE='C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'
FPS=60;SR=48000
os.makedirs(TMP,exist_ok=True)
def run(a):
    r=subprocess.run(a,capture_output=True)
    if r.returncode: raise SystemExit(' '.join(a)[:600]+'\n'+r.stderr.decode('utf8','replace')[-2000:])
    return r.stdout
# 名前, 撮った回, 場面, 最初のコマ, 終わりのコマ, 指定(bar=黒帯, flash=頭を白く, g=明るさ, fin/fout=フェード(コマ))。回が None は黒
# 曲は120BPM(1拍30コマ)。wkick から fin の前までは長さを30の倍数にする
S=[('city',0,'endA',130,400,dict(bar=1,g=1.22,fin=40)),('face',1,'endB',325,425,dict(bar=1,g=1.38)),
('ambush',0,'leap',30,90,dict(bar=1)),('leap',0,'leap',235,325,dict(bar=1,g=1.3)),('sword',0,'leap',360,420,dict(bar=1,g=1.12)),
('fall',2,'start',168,204,dict(bar=1,g=1.25)),('land',2,'start',214,286,dict(bar=1,g=1.25)),('b1',None,'',0,36,{}),
('kick',5,'wkick',10,70,dict(flash=1)),('runf',5,'wrunf',60,150,dict(g=1.3)),('runb',5,'wrun',150,240,dict(g=1.2)),
('train',10,'train',30,90,dict(flash=1)),('heavy',3,'heavy',26,116,{}),('air',3,'air',110,200,{}),('skillx',4,'skillx',8,98,{}),('skilly',4,'skilly',70,160,{}),('charge',4,'charge',90,150,{}),
('dodge',7,'dodge',130,220,dict(flash=1)),
('assa',7,'assa',15,105,dict(flash=1)),('stab',4,'partk',75,165,{}),
('steal',9,'steal',91,181,dict(flash=1)),('stealb',9,'stealb',160,280,{}),
('ult1',7,'ult',10,100,dict(flash=1)),('ult2',7,'ult',110,200,{}),('ult3',7,'ult',235,325,{}),
('eye',6,'appear',0,60,dict(flash=1)),('roar',6,'appear',180,270,{}),('bfight',6,'bfight',0,60,{}),('bskill',6,'bfight',195,285,{}),('bsteal',6,'bsteal',75,225,{}),
('fin',11,'fin',0,322,dict(flash=1)),('b2',None,'',0,24,{}),('title',8,'title',34,160,dict(g=1.0)),('ending',8,'ending',0,420,dict(raw=1))]   # ending は make_ending.py で作る
AT={};t=0
for n,p,s,a,b,o in S: AT[n]=(t/FPS,a);t+=b-a
TOTAL=t/FPS
def T(n,f): return AT[n][0]+(f-AT[n][1])/FPS   # 場面のコマ → 完成の秒
CAP=[('in2',1.3,4.3)]+[(c,AT[n][0],AT[n][0]+d) for c,n,d in(('run','kick',2.6),('cut','train',2.4),('dodge','dodge',1.5),('kill','assa',2.4),('steal','steal',2.6),('ult','ult1',2.4),('boss','eye',2.5))]
def seg(i):
    n,p,s,a,b,o=S[i];f=f'{TMP}/s{i:02d}.mp4';fr=b-a
    enc=['-frames:v',str(fr),'-an','-r',str(FPS),'-c:v','libx264','-preset','veryfast','-crf','12','-pix_fmt','yuv420p','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-color_range','tv',f]
    if p is None: run(['ffmpeg','-v','error','-y','-f','lavfi','-i',f'color=black:s=1920x1080:r={FPS}']+enc);return
    d=f'{SRC}/r{p}/Log/{s}'
    if not os.path.exists(f'{d}/{b-1:04d}.jpg'): raise SystemExit('コマが足りない '+d)
    v=['scale=1920:1080:flags=lanczos:in_range=pc:out_range=tv:in_color_matrix=bt601:out_color_matrix=bt709','setsar=1','format=yuv420p']
    if not o.get('raw'): v.append(f"eq=contrast=1.05:saturation=1.1:gamma={o.get('g',1.1)}")
    if o.get('flash'): v.append('fade=in:0:7:color=white')
    if o.get('fin'): v.append(f"fade=in:0:{o['fin']}")
    if o.get('fout'): v.append(f"fade=out:{fr-o['fout']}:{o['fout']}")
    if o.get('bar'): v.append('drawbox=0:0:iw:132:black:fill,drawbox=0:ih-132:iw:132:black:fill')
    run(['ffmpeg','-v','error','-y','-threads','3','-framerate',str(FPS),'-start_number',str(a),'-i',d+'/%04d.jpg','-vf',','.join(v)]+enc)
def cap(c):
    subprocess.run([EDGE,'--headless=new','--disable-gpu','--hide-scrollbars','--mute-audio',f'--user-data-dir={TMP}/edge_{c}','--default-background-color=00000000','--window-size=1920,1080',f'--screenshot={TMP}/c_{c}.png',f'file:///{HERE}/telop.html#{c}'],capture_output=True)
    if not os.path.exists(f'{TMP}/c_{c}.png'): raise SystemExit('字幕の画像を作れない '+c)
def load(f,ss=0,d=None):
    a=['ffmpeg','-v','error','-ss',str(ss)]+(['-t',str(d)] if d else [])+['-i',f,'-ac','2','-ar',str(SR),'-f','f32le','-']
    return np.frombuffer(run(a),np.float32).reshape(-1,2).copy()
# ログの名前 → ファイル。それ以外は名前のまま Player・Boss・UI から探す
NAME={'AttackSwordAirSE':'Player/sword_air.mp3','KickAirSE':'Player/KickUp.wav','GuardHit':'Player/ガードヒットse.mp3','GuardHit2':'Player/ガードヒットse (2).mp3','GuardParry':'Player/ガード弾きse.mp3'}
DB={'AttackSwordAirSE':-11,'GuardHit':-13,'GuardHit2':-13,'GuardParry':-10,'HitBlood':-7,'HitSkill':-7,'SkillStart':-9,'WallKick':-6,'Jump':-9,'Land':-8,'HeavyLanding':-3,'KessatsuHit':-3,'UltBurst':-4,'BossRoar':-3,'BossBoot':-3,'BossGatlingExplode':-3,'PartBrokenStab':-3,'PartBrokenHead':-4,'TitleSlash':-2,'FinisherSlash':-1,'FinisherSplit':-1,'FinisherPowerDown':-5,'FinisherCharge':-6,'FinisherJump':-4}
SKIP={'Footstep','FallWind','ResultCount','Decide','PageTurn','VoiceMissionStart','VoiceMissionContinue','VoiceUmiAmbush','VoiceUmiBeat'}
def sefile(n):
    if n in NAME: return SND+'SE/'+NAME[n]
    if n.startswith('Voice'): return f'{SND}SE/Voice/{n[5:]}.wav'
    for d in('Player','Boss','UI'):
        if os.path.exists(f'{SND}SE/{d}/{n}.wav'): return f'{SND}SE/{d}/{n}.wav'
    raise SystemExit('SEが無い '+n)
def events():
    L=[]
    for n,p,s,a,b,o in S:
        if p is None: continue
        for r in csv.reader(open(f'{SRC}/r{p}/Log/se.csv',encoding='utf8')):
            f=max(int(r[1]),0);k=r[2]
            if r[0]!=s or not a<=f<b-4 or k.startswith('LOOP:') or k in SKIP: continue
            L.append((T(n,f),k,DB.get(k,-8 if k.startswith('Voice') else -6)))
    # ログに出ない音
    L+=[(T('city',190),'VoiceMissionStart',-5),(T('ambush',30),'BossMissileWarn',-9),(T('leap',238),'FallRush',-7),(T('sword',361),'AttackSwordAirSE',-9),(T('fall',168),'FallRush',-9)]
    L+=[(T('ambush',f),'BossExplode',d) for f,d in((32,-8),(46,-7),(62,-6),(80,-5))]
    L+=[(T('charge',90),'ChargeSwing',-8),(T('dodge',150),'PartBrokenDash',-7)]
    # 同じ音が3コマ以内に重なったら1つにする
    L.sort();R=[]
    for e in L:
        if not any(e[1]==q[1] and e[0]-q[0]<.05 for q in R): R.append(e)
    return R
def audio():
    m=np.zeros((int((TOTAL+1)*SR),2),np.float32)
    def put(x,t,db,fi=0,fo=0):
        x=x*10**(db/20)
        if fi: k=int(fi*SR);x[:k]*=np.linspace(0,1,k)[:,None]
        if fo: k=min(int(fo*SR),len(x));x[-k:]*=np.linspace(1,0,k)[:,None]
        i=int(t*SR);x=x[:max(len(m)-i,0)];m[i:i+len(x)]+=x
    a=AT['kick'][0];b=AT['fin'][0];ti=T('title',84);B=SND+'BGM/'
    put(load(B+'as_title_piano_1083450.ogg',0,a-.3),0,5,.5,1.2)
    put(load(B+'as_boss_kingmech_152401.ogg',45.31-(AT['ult1'][0]-a),b-a),a,-5,0,.02)   # 曲が大きくなる所を「解き放つ」に合わせる
    put(load(B+'as_title_taiko_1285588.ogg',28.32,TOTAL-ti),ti,-2,0,1.6)
    c={}
    for t,n,db in events():
        if n not in c: c[n]=load(sefile(n))
        put(c[n],t,db)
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
with ThreadPoolExecutor(5) as ex:
    j=[ex.submit(audio)]+[ex.submit(cap,c[0]) for c in CAP]+[ex.submit(seg,i) for i in range(len(S))]
    for x in j: x.result()
open(TMP+'/l.txt','w').write(''.join(f"file 's{i:02d}.mp4'\n" for i in range(len(S))))
inp=[];fc='';last='0:v'
for i,(c,a,b) in enumerate(CAP):
    inp+=['-loop','1','-framerate',str(FPS),'-t',str(b-a),'-i',f'{TMP}/c_{c}.png']
    fi=.8 if c=='in2' else .12
    fc+=f"[{i+1}:v]format=rgba,fade=in:st=0:d={fi}:alpha=1,fade=out:st={b-a-.3}:d=0.3:alpha=1,setpts=PTS+{a}/TB[c{i}];"
    x="0" if c=='in2' else f"60*pow(max(0\\,1-(t-{a})/0.25)\\,3)"
    fc+=f"[{last}][c{i}]overlay=x='{x}':y=0:eof_action=pass[v{i}];";last=f'v{i}'
run(['ffmpeg','-v','error','-y','-f','concat','-safe','0','-i',TMP+'/l.txt']+inp+['-i',TMP+'/a.wav','-filter_complex',fc.rstrip(';'),'-map',f'[{last}]','-map',f'{len(CAP)+1}:a','-c:v','libx264','-preset','medium','-crf','17','-pix_fmt','yuv420p','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-c:a','aac','-b:a','320k','-movflags','+faststart','-t',str(TOTAL),OUT])
print('長さ',round(TOTAL,2),{k:round(v[0],2) for k,v in AT.items()})
