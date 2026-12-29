# 技術解説動画を作る(① 手触り / ② カメラ / ③ バトル設計)。使い方は README.md
import subprocess,sys,os,re,csv
from concurrent.futures import ThreadPoolExecutor
import numpy as np
HERE=os.path.dirname(os.path.abspath(__file__)).replace('\\','/')
NO=int(sys.argv[1]);CAP,OUT,TMP=[p.replace('\\','/') for p in sys.argv[2:5]]
GAME=HERE+'/../../2026_winter/'
EDGE='C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'
FPS=60;SR=48000
os.makedirs(TMP,exist_ok=True)
def run(a):
    r=subprocess.run(a,capture_output=True,stdin=subprocess.DEVNULL,timeout=150)
    if r.returncode: raise SystemExit(' '.join(a)+'\n'+r.stderr.decode('utf8','replace')[-2000:])
    return r.stdout
# 撮った素材の場所と記録(run0〜2=①、3・4=②、5・6=③。最後に次の動画の映像も使うので全部読む)
DIR={};LOG={};SE={}
for i in range(7):
    L=f'{CAP}/run{i}/Log'
    for r in csv.DictReader(open(L+'/test.csv',encoding='utf8')): LOG.setdefault(r['scene'],[]).append(r);DIR[r['scene']]=L+'/'+r['scene']
    for l in open(L+'/se.csv',encoding='utf8'):
        s,f,n=l.strip().split(',');SE.setdefault(s,[]).append((int(f),n))
# カット: (場面, 始め, 終わり, 速さ, 字幕など[(画像, 始めF, 終わりF)]) / ('slide', 画像, 秒) / ('chap', 章のキー) 章の扉 / ('split', 左, 右, 始め, 終わり, 速さ, 画像)
def dan(sc,a,b):   # コンボの段が変わったところ
    v=[];last=None;n=0
    for r in LOG[sc][a:b]:
        if r['combo']!=last:
            last=r['combo']
            if last=='-1': continue
            n+=1;v.append([f'dan-{n}',int(r['f']),b])
            if len(v)>1: v[-2][2]=v[-1][1]
    return [tuple(x) for x in v]
def hit(sc,a,b):   # 敵のHPが減ったところ
    v=[];L=LOG[sc]
    for i in range(a,b):
        if L[i]['ehp']<L[i-1]['ehp']:
            v.append([f'hit-{len(v)+1}',i,b])
            if len(v)>1: v[-2][2]=i
    return [tuple(x) for x in v]
S1=lambda:[('open',5,305,1,[('title',60,305)]),
('chap','csv'),
('heavy',8,98,1,[('cap-a1',8,98)]),('skillh',8,98,1,[('cap-a1',8,98)]),('light',8,98,1,[('cap-a1',8,98)]),('charge',75,165,1,[('cap-a1',75,165)]),
('slide','row-0',2),('slide','row-1',4),
('live',0,190,.8,[('cap-a2',0,190)]+dan('live',0,190)),
('slide','csv-0',2),('slide','csv-1',3),('slide','csv-2',3),('slide','csv-3',2),
('live',235,520,1,[('cap-a3',235,325),('f8',285,318),('cap-a4',325,520)]+dan('live',310,520)),
('live',318,505,.5,[('cap-a5',318,505)]+dan('live',310,505)),
('chap','multi'),
('rise_ng',90,215,.4,[('cap-b1',90,215),('ng',90,215)]+hit('rise_ng',95,215)),
('slide','multi-0',3),('slide','multi-1',3.5),
('rise_ok',90,215,.4,[('cap-b2',90,215),('ok',90,215)]+hit('rise_ok',95,215)),
('light',8,148,.6,[('cap-b3',8,148)]),
('chap','cancel'),
('dodge_ng',5,95,.5,[('cap-c1',5,95),('ng',5,95)]),
('slide','cancel-0',1.5),('slide','cancel-1',2),('slide','cancel-2',3),
('split','dodge_ng','dodge_ok',5,95,.35,'split-0'),
('split','combo_ng','combo_ok',5,95,.35,'split-1'),
('flow',5,235,1,[('cap-c4',5,235)])]
def C(sc,a,b,v,cap,*o): return (sc,a,b,v,[(cap,a,b)]+[(x,a,b) for x in o])
S2=lambda:[('trans_ok',35,255,1,[('title2',35,255)]),
('chap','trans'),
C('trans_ng',5,115,.5,'cap-d1','ng'),
('slide','blend-0',2),('slide','blend-1',4.5),
('split','trans_ng','trans_ok',10,125,.35,'split-2'),
C('trans_ok',5,250,1,'cap-d2'),
('chap','air'),
('slide','air-0',2.5),('slide','air-1',3.5),
('split','air_ng','air_ok',118,245,.4,'split-3'),
C('air_ok',95,265,.8,'cap-e1'),
('chap','battle'),
C('battle_ng',5,130,.6,'cap-f1','ng'),
('slide','side-0',4),
C('battle_ok',5,130,.6,'cap-f2','ok'),
('slide','side-1',3.5),
('split','wall_ng','wall_ok',5,130,.4,'split-4'),
('stick',70,178,.7,[('cap-f3',70,178),('stick',115,178)])]
S3=lambda:[('part',5,235,1,[('title3',5,235)]),
('chap','guard'),
C('guard_ng',5,175,.75,'cap-g1'),
('slide','guard-0',2.5),('slide','guard-1',3.5),
('guard_ok',5,275,.9,[('cap-g2',5,120),('cap-g3',120,275)]),
('chap','part'),
('slide','part-0',4.5),
('part',5,470,1,[('cap-h1',5,240),('cap-h2',240,470)]),
('chap','token'),
C('token_ng',165,300,.55,'cap-i1','ng'),
('slide','token-0',3.5),('slide','token-1',2.5),
C('token_ok',165,300,.55,'cap-i2','ok'),
('chap','group'),
C('group_ng',0,150,.6,'cap-j1','ng'),
('slide','group-0',4.5),
C('group_ok',0,150,.6,'cap-j2','ok')]
S={1:S1,2:S2,3:S3}[NO]();BODY=len(S)
# 終わり: 最後の説明を長めに止める → 地の色だけで一呼吸 → ロゴを斬る → (場面, 始めF, 速さ, 文字)。曲の拍に合わせる
BEAT=60/136;BEAT0=.123;REST=.6;BREATH=.9;LOGO=3;SPLIT=.62;TAIL=5.6   # 1拍の秒 / 最初の拍 / 最後の説明の後に長めに止める秒 / 地の色だけの一呼吸の秒(ここから次の拍まで延びる) / 斬るまでの拍数 / 割れる秒 / 斬ってから終わりまでの秒
FIN={1:('trans_ok',35,.62,'next-2'),2:('part',5,.62,'next-3'),3:('guard_ok',100,.5,'name')}[NO]
CHAP=3.4;HOLD=.7;FADE=.3   # 章の扉の秒数 / 扉の前で止めておく秒数 / 地の色へのフェード
def dur(c): return round(CHAP*FPS) if c[0]=='chap' else round(c[2]*FPS) if c[0]=='slide' else round((c[4]-c[3])/c[5]) if c[0]=='split' else round((c[2]-c[1])/c[3])
N0=[dur(c) for c in S]
def last(i): return i<BODY and S[i][0]!='chap' and (i+1==BODY or S[i+1][0]=='chap')   # セクションの最後のカット
N=[n+(round(HOLD*FPS) if last(i) else 0) for i,n in enumerate(N0)];
N[-1]+=round(REST*FPS)
# 何も無い地の色で一呼吸。ロゴの出だしが拍に乗るように長さを決める
k=int(np.ceil((sum(N)/FPS+BREATH-BEAT0)/BEAT));bt=lambda j:round((BEAT0+(k+j)*BEAT)*FPS);n=bt(0)-sum(N);S.append(('slide','plain',n/FPS));N0.append(n);N.append(n)
CUT=bt(LOGO)-bt(0);n=CUT+round(TAIL*FPS);S.append(('fin',)+FIN);N0.append(n);N.append(n)
ST=[sum(N[:i]) for i in range(len(S))];TOTAL=sum(N)/FPS
IDS={'plain','logo-0','logo-1',FIN[3]}|{'chap-'+c[1] for c in S if c[0]=='chap'}|{c[1] for c in S if c[0]=='slide'}|{c[6] for c in S if c[0]=='split'}|{o[0] for c in S if c[0] not in('slide','split','chap','fin') for o in c[4]}
def shot(i):
    f=f'{TMP}/{i}.png'
    if os.path.exists(f): os.remove(f)
    subprocess.run([EDGE,'--headless=new','--disable-gpu','--hide-scrollbars','--mute-audio',f'--user-data-dir={TMP}/edge_{i}','--default-background-color=00000000','--window-size=1920,1080',f'--screenshot={f}',f'file:///{HERE}/parts.html#{i}'],capture_output=True)
    if not os.path.exists(f): raise SystemExit('画像を作れない '+i)
ENC=['-an','-c:v','libx264','-preset','veryfast','-crf','14','-pix_fmt','yuv420p','-color_range','tv','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709']
def fin(i):   # ロゴを斬ると画面が線で割れて、奥から映像が出る
    _,sc,a,v,txt=S[i];n=N[i];W,H=1920,1080;m=n-CUT
    raw=lambda f:np.frombuffer(run(['ffmpeg','-v','error','-i',f'{TMP}/{f}.png','-pix_fmt','rgb24','-f','rawvideo','-']),np.uint8).reshape(H,W,3)
    pl=raw('plain').astype(np.float32);c0,c1=raw('logo-0'),raw('logo-1').astype(np.float32)
    x0,y0,dx,dy=map(float,open(GAME+'data/UI/Title/logo_cut.csv').read().split()[1].split(','));x0,y0=494+x0*1.25,140+y0*1.25
    Y,X=np.mgrid[0:H,0:W].astype(np.float32);D=(Y-y0)*dx-(X-x0)*dy;L=(X-x0)*dx+(Y-y0)*dy   # 線からの距離・線に沿った位置
    src=subprocess.Popen(['ffmpeg','-v','error','-framerate',str(FPS*v),'-start_number',str(a),'-i',f'{DIR[sc]}/%04d.jpg','-loop','1','-framerate',str(FPS),'-t',f'{m/FPS+1:.3f}','-i',f'{TMP}/{txt}.png','-filter_complex',
        f'[0:v]fps={FPS},setsar=1,scale=in_range=pc:out_range=tv:out_color_matrix=bt709,format=yuv420p,eq=contrast=1.04:saturation=1.08:gamma=1.12[v];[1:v]format=rgba,fade=t=in:st={SPLIT+.25}:d=0.35:alpha=1[t];[v][t]overlay=eof_action=repeat,tpad=stop_mode=clone:stop_duration=3,scale=in_range=tv:in_color_matrix=bt709:out_range=pc,format=rgb24[o]',
        '-map','[o]','-frames:v',str(m),'-f','rawvideo','-'],stdout=subprocess.PIPE)
    out=subprocess.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s',f'{W}x{H}','-r',str(FPS),'-i','-','-vf','scale=in_range=pc:out_range=tv:out_color_matrix=bt709']+ENC+[f'{TMP}/s{i:02d}.mp4'],stdin=subprocess.PIPE)
    for f in range(CUT): out.stdin.write((pl*(1-min(1,f/18))+c0*min(1,f/18)).astype(np.uint8).tobytes())   # 地の色からロゴへ
    ks=round(SPLIT*FPS);wait=9;end=36
    for f in range(m):
        g=np.frombuffer(src.stdout.read(W*H*3),np.uint8).reshape(H,W,3)
        if f<ks:
            # 光の線が走る → 少し止まる → 線で割れて左右へずれる
            q=max(0,(f-wait)/(ks-wait));s=1150*q**2.4;pic=g.astype(np.float32)*(.45+.55*q)
            head=-900+2600*min(1,(f+1)/3)
            for side in(-1,1):   # -1=上 1=下
                ox,oy=round(side*(-dy*s-dx*s*.35)),round(side*(dx*s-dy*s*.35))
                ys,ye,xs,xe=max(0,oy),min(H,H+oy),max(0,ox),min(W,W+ox)
                if ys>=ye or xs>=xe: continue
                sl=(slice(ys,ye),slice(xs,xe));so=(slice(ys-oy,ye-oy),slice(xs-ox,xe-ox))
                d=D[so]*side;k=d>=0;card=c1[so]
                if q>0: card=card+np.exp(-d.clip(0)/5)[...,None]*np.float32([255,190,180])*(1-q)
                pic[sl]=np.where(k[...,None],card,pic[sl])
            if f<wait+8:
                e=1-max(0,f-3)/(wait+5);w=9*e+.8;gl=np.exp(-(D/w)**2)*1.3+np.exp(-np.abs(D)/(70*e+4))*.55
                pic=pic+(gl*((head-L)/350).clip(0,1)*e)[...,None]*np.float32([255,150,140])
            pic=pic.clip(0,255)
        else: pic=g
        if f>=m-end: pic=pic*((m-1-f)/end)
        out.stdin.write(np.asarray(pic).astype(np.uint8).tobytes())
    out.stdin.close();src.stdout.close()
    if src.wait() or out.wait(): raise SystemExit('終わりのカットを作れない')
def seg(i):
    c=S[i];n=N[i];png=lambda x:['-loop','1','-framerate',str(FPS),'-t',f'{n/FPS+1:.3f}','-i',f'{TMP}/{x}.png']
    seq=lambda s,a,v:['-framerate',str(FPS*v),'-start_number',str(a),'-i',f'{DIR[s]}/%04d.jpg']
    g=f'fps={FPS},setsar=1,scale=in_range=pc:out_range=tv:out_color_matrix=bt709,format=yuv420p,eq=contrast=1.04:saturation=1.08:gamma=1.12'
    if c[0]=='fin': return fin(i)
    if c[0]=='chap':
        inp=png('plain')+png('chap-'+c[1])
        fc=f"[1:v]format=rgba,fade=t=in:st=0.1:d=0.4:alpha=1,fade=t=out:st={CHAP-FADE}:d={FADE}:alpha=1[c];[0:v]scale=out_range=tv:out_color_matrix=bt709,format=yuv420p,setsar=1[p];[p][c]overlay=x='-60*pow(1-min(max(t-0.1,0)/0.5,1),3)'[o]"
    elif c[0]=='slide': inp=png(c[1]);fc='[0:v]scale=out_range=tv:out_color_matrix=bt709,format=yuv420p,setsar=1[o]'
    elif c[0]=='split':
        inp=['-f','lavfi','-i',f'color=0xF8F3EA:s=1920x1080:r={FPS}']+seq(c[1],c[3],c[5])+seq(c[2],c[3],c[5])+png(c[6])
        fc=f'[1:v]{g},scale=930:523[a];[2:v]{g},scale=930:523[b];[0:v][3:v]overlay[p];[p][a]overlay=20:250:eof_action=repeat[q];[q][b]overlay=970:250:eof_action=repeat[o]'
    else:
        inp=seq(c[0],c[1],c[3]);fc=f'[0:v]{g}[v0]';p=0
        for o,a,b in c[4]:
            p+=1;inp+=png(o);x=(max(a,c[1])-c[1])/c[3]/FPS;y=(b-c[1])/c[3]/FPS+(1 if b>=c[2] else 0)
            fc+=f";[v{p-1}][{p}:v]overlay=enable='gte(t,{x:.4f})*lt(t,{y:.4f})'[v{p}]"
        fc+=f';[v{p}]null[o]'
    # セクションの頭は地の色からフェード
    k=inp.count('-i');out='[o]'
    if i and S[i-1][0]=='chap':
        inp+=png('plain');fc+=f";[{k}:v]format=rgba,fade=t=out:st=0:d={FADE}:alpha=1[u];{out}[u]overlay[y]";out='[y]'
    f=f'{TMP}/s{i:02d}.mp4';w=f'{TMP}/w{i:02d}.mp4' if last(i) else f
    run(['ffmpeg','-v','error','-y']+inp+['-filter_complex',fc,'-map',out,'-frames:v',str(N0[i]),'-r',str(FPS)]+ENC+[w])
    # セクションの最後は止めて、地の色へフェード。1回でまとめてやると ffmpeg が固まることがあるので分ける
    if last(i): run(['ffmpeg','-v','error','-y','-i',w]+png('plain')+['-filter_complex',f"[0:v]tpad=stop_mode=clone:stop_duration=3[h];[1:v]format=rgba,fade=t=in:st={n/FPS-FADE}:d={FADE}:alpha=1[w];[h][w]overlay[x]",'-map','[x]','-frames:v',str(n),'-r',str(FPS)]+ENC+[f])
def load(f,ss=0,d=None):
    return np.frombuffer(run(['ffmpeg','-v','error','-ss',str(ss)]+(['-t',str(d)] if d else [])+['-i',GAME+'data/Sound/'+f,'-ac','2','-ar',str(SR),'-f','f32le','-']),np.float32).reshape(-1,2).copy()
def audio():
    src=open(GAME+'Sound/SoundManager.cpp',encoding='utf-8-sig').read()
    files={m[0]:'SE/Player/'+m[1] for m in re.findall(r'\{ "(\w+)", "([^"]+\.(?:wav|mp3))", k\w+ \}',src[src.index('playerSes'):src.index('uiSes')])}
    files.update({m[0]:m[1] for m in re.findall(r'm_sounds\["(Voice\w+)"\] = LoadSoundMem\("data/Sound/([^"]+)"',src)})
    for i in(0,1): files[f'VoiceAttack{i}']=f'SE/Voice/Attack{i}.wav'
    m=np.zeros((int((TOTAL+1)*SR),2),np.float32);cache={}
    def put(x,t,db):
        i=int(t*SR);x=x[:max(len(m)-i,0)];m[i:i+len(x)]+=x*10**(db/20)
    bgm=load('BGM/as_stage_cyber_1572206.ogg',0,TOTAL);k=int(2.5*SR);bgm[-k:]*=np.linspace(1,0,k)[:,None];put(bgm,0,-17)
    for c,st in zip(S,ST):
        if c[0] in('slide','chap'): continue
        if c[0]=='fin':
            put(load('SE/UI/TitleSlash.wav'),(st+CUT)/FPS,-4);c=(c[1],c[2],c[2]+int((N[-1]-CUT)*c[3]),c[3]);st+=CUT
        s,a,b,v=(c[2],c[3],c[4],c[5]) if c[0]=='split' else c[:4]
        for f,n in SE.get(s,[]):
            if not a<=f<b or n not in files: continue
            if n not in cache: cache[n]=load(files[n])
            put(cache[n],(st+(f-a)/v)/FPS,-7)
    m=m[:int(TOTAL*SR)];m.astype(np.float32).tofile(TMP+'/a.f32')
    run(['ffmpeg','-v','error','-y','-f','f32le','-ar',str(SR),'-ac','2','-i',TMP+'/a.f32','-af','loudnorm=I=-16:TP=-1.5:LRA=11','-ar',str(SR),TMP+'/b.wav'])
    e=subprocess.run(['ffmpeg','-hide_banner','-i',TMP+'/b.wav','-af','ebur128','-f','null','-'],capture_output=True).stderr.decode('utf8','replace')
    g=-16-float(re.findall(r'I:\s+(-[\d.]+) LUFS',e)[-1])   # 3本の音量をそろえる
    run(['ffmpeg','-v','error','-y','-i',TMP+'/b.wav','-af',f'volume={g:.2f}dB,alimiter=limit=0.84:level=disabled','-ar',str(SR),TMP+'/a.wav'])
if __name__=='__main__':
    with ThreadPoolExecutor(6) as ex: list(ex.map(shot,sorted(IDS)))
    with ThreadPoolExecutor(5) as ex:
        a=ex.submit(audio);list(ex.map(seg,range(len(S))));a.result()
    open(TMP+'/l.txt','w').write(''.join(f"file 's{i:02d}.mp4'\n" for i in range(len(S))))
    run(['ffmpeg','-v','error','-y','-f','concat','-safe','0','-i',TMP+'/l.txt','-i',TMP+'/a.wav','-c:v','libx264','-preset','fast','-crf','18','-pix_fmt','yuv420p','-color_range','tv','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-c:a','aac','-b:a','256k','-movflags','+faststart','-t',f'{TOTAL:.3f}',OUT])
    print('長さ',round(TOTAL,1))
    print('斬る',round((ST[-1]+CUT)/FPS,2))
    for c,st in zip(S,ST): print(f'{st/FPS:6.1f}',c[0],c[1])
