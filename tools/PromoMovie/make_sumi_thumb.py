# 和紙と墨のサムネイル。python make_sumi_thumb.py 出力フォルダ
# 霧: ゲームの画面(霧の中の後ろ姿)を墨の濃淡にする / 墨: タイトル画面の後ろ姿を墨で描いた形にする。色は朱だけ
import subprocess,sys,os
import numpy as np
H=os.path.dirname(os.path.abspath(__file__)).replace('\\','/');U=H+'/../../2026_winter/data/UI/';OUT=sys.argv[1] if __name__=='__main__' else ''
W,Q=1920,1080;R=np.random.default_rng(4)
def rd(f,vf='null'):
    p=subprocess.run(['ffmpeg','-v','error','-i',f,'-vf',vf+',format=rgba','-f','rawvideo','-'],capture_output=True)
    w,h=map(int,subprocess.run(['ffprobe','-v','error','-show_entries','stream=width,height','-of','csv=p=0',f],capture_output=True,text=True).stdout.strip().split(',')[:2])
    return p.stdout,w,h
def img(f,w,h,crop=None):   # 大きさを w×h にして読む
    vf=(f'crop={crop},' if crop else '')+f'scale={w}:{h}:flags=lanczos'
    return np.frombuffer(rd(f,vf)[0],np.uint8).reshape(h,w,4).astype(float)/255
def blur(a,s):
    h,w=a.shape;m=int(s*3)+1;b=np.pad(a,m,mode='edge')
    fy=np.fft.fftfreq(b.shape[0])[:,None];fx=np.fft.rfftfreq(b.shape[1])[None]
    return np.fft.irfft2(np.fft.rfft2(b)*np.exp(-2*(np.pi*s)**2*(fy**2+fx**2)),b.shape)[m:m+h,m:m+w]
def noise(h,w,s):
    n=blur(R.standard_normal((h,w)),s);return n/n.std()
sm=lambda x,a,b:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def paper():
    g=.010*noise(Q,W,1.2)+.010*noise(Q,W,14)+.014*noise(Q,W,160)
    f=np.zeros((Q,W))                       # 紙の繊維
    for _ in range(420):
        x,y,a=R.uniform(0,W),R.uniform(0,Q),R.uniform(0,6.28);k=R.uniform(-.03,.03);c=R.choice([-1,1,1])
        for _ in range(int(R.uniform(20,90))):
            a+=k;x+=np.cos(a);y+=np.sin(a)
            if 0<=int(x)<W and 0<=int(y)<Q: f[int(y),int(x)]=c
    g+=.05*blur(f,.8)
    yy,xx=np.mgrid[0:Q,0:W];e=np.hypot((xx-W/2)/W,(yy-Q/2)/Q)
    return np.array([.895,.862,.790])[None,None]*(1+g-.10*sm(e,.42,.75))[...,None]
INK=np.array([.105,.098,.095]);SHU=np.array([.690,.165,.115])
def lay(p,d,c): d=np.clip(d,0,1)[...,None];return p*(1-d)+p*c/np.array([.895,.862,.790])*d
def glyph(w):                               # タイトルロゴの「忍」の形だけを墨にする
    a=img(U+'Title/logo_steel.png',w,int(w*640/745));h=a.shape[0]
    m=blur((a[...,3]>.97).astype(float),w/700)
    dx,dy=noise(h,w,7)*.5,noise(h,w,7)*.5;yy,xx=np.mgrid[0:h,0:w]
    m=m[np.clip(yy+dy,0,h-1).astype(int),np.clip(xx+dx,0,w-1).astype(int)]
    m=sm(blur(m,.8),.35,.65)
    t=np.deg2rad(29.2);u=xx*np.cos(t)+yy*np.sin(t);v=-xx*np.sin(t)+yy*np.cos(t)
    n=R.standard_normal((h,w));dry=noise(h,w,1.6)*.35+blur(noise(h,w,1),1)*.2
    # 右へ払う所ほどかすれる
    st=np.interp(v.ravel(),np.linspace(v.min(),v.max(),900),np.convolve(R.standard_normal(900),np.ones(2)/1.4,'same')).reshape(h,w)
    k=sm(xx/w,.50,.78)*.75
    m*=1-k*sm(st+dry,.35,1.0)
    return m*(.95+.02*noise(h,w,40)).clip(.85,1),v,u
def put(d,g,x,y):
    h,w=g.shape;X,Y=max(x,0),max(y,0);X2,Y2=min(x+w,W),min(y+h,Q)
    d[Y:Y2,X:X2]=np.maximum(d[Y:Y2,X:X2],g[Y-y:Y2-y,X-x:X2-x])
def seal(p,x,y,s):
    a=img(U+'Loading/seal.png',s,s)[...,3]*(1-.35*sm(noise(s,s,1.3),.7,1.7))
    d=np.zeros((Q,W));put(d,a,x,y);return lay(p,d*.92,SHU)
def save(p,n):
    q=(np.clip(p,0,1)*255).astype(np.uint8)
    subprocess.run(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s',f'{W}x{Q}','-i','-','-frames:v','1','-q:v','2',f'{OUT}/{n}.jpg'],input=q.tobytes(),check=True)
def city(crop):
    a=img(H+'/thumb/mist.jpg',W,Q,crop)[...,:3]@[.3,.59,.11];return a
yy,xx=np.mgrid[0:Q,0:W]
def kiri():
    p=paper();L=city('1650:928:0:152')
    d=sm(1-L/.40,.0,1.0)*.97
    haze=sm(xx/W,.36,.62)                   # 左は霧で消して余白にする
    d*=haze
    d=np.maximum(d-.02,0)*(1+.012*noise(Q,W,60))
    p=lay(p,d,INK)
    g,v,u=glyph(1010);D=np.zeros((Q,W));put(D,g*.97,-60,70);p=lay(p,D,INK)
    return seal(p,560,790,84)
def embers(p,n):                             # 火の粉。光らせず朱の粒だけ。人物のまわりを筋になって巻き、左上へ流れて消える
    q=np.random.default_rng(8);D=np.zeros((Q,W));K=np.zeros((Q,W));i=0
    way=[(.80,.035),(.93,.03),(1.10,.05)]                    # 風の筋(半径, 幅)
    while i<n:
        a=(-.38+1.55*q.random()**1.25)*np.pi;c,b=way[q.integers(3)]
        k=c+.05*np.sin(a*2.3+c*9)+q.normal(0,b*(1+max(a,0)*.5)) if q.random()<.82 else q.uniform(.7,1.3)
        x=1200+740*k*np.cos(a);y=610-590*k*np.sin(a)
        if not(10<x<W-10 and 10<y<Q-10) or (70<x<715 and 140<y<750): continue
        if 1130<x<1740 and y>130 and q.random()<.75: continue   # 人物の上は少しだけ
        i+=1
        th=np.arctan2(-590*np.cos(a),-740*np.sin(a))+q.normal(0,.25);z=q.random()
        s=q.uniform(.9,2.0) if z<.80 else q.uniform(2.2,4.2) if z<.97 else q.uniform(5,7)
        L=s*(q.uniform(3,7) if q.random()<.3 and s<3 else q.uniform(1,1.7))   # ときどき尾を引く
        m=int(L+s+8);X,Y=int(x),int(y);yy,xx=np.mgrid[-m:m+1,-m:m+1].astype(float)
        u=xx*np.cos(th)+yy*np.sin(th);v=-xx*np.sin(th)+yy*np.cos(th);f=np.arctan2(v,u)
        rough=1+.22*np.sin(3*f+q.uniform(0,6))+.16*np.sin(5*f+q.uniform(0,6))+.1*np.sin(8*f+q.uniform(0,6))   # 灰のかけらのようにいびつに
        g=(1-sm(np.hypot(u/L,v/s)*s/rough,s-.7,s+.7))*q.uniform(.7,1)
        T=K if q.random()<.16 else D                            # 燃え尽きた物は墨
        y0,y1,x0,x1=max(Y-m,0),min(Y+m+1,Q),max(X-m,0),min(X+m+1,W)
        T[y0:y1,x0:x1]=np.maximum(T[y0:y1,x0:x1],g[y0-Y+m:y1-Y+m,x0-X+m:x1-X+m])
    p=lay(p,K*.85,INK);D=(D*.95)[...,None]
    return p*(1-D)+np.array([.74,.17,.10])*D
def sumi(n=0):
    p=paper()
    a=img(H+'/thumb/title_player.png',int(W*1.22),int(Q*1.22));ox,oy=int(W*1.22)-W-20,int(Q*1.22)-Q
    a=a[oy:oy+Q,ox:ox+W];l=a[...,:3]@[.3,.59,.11];al=a[...,3]
    r=np.clip((a[...,0]-np.maximum(a[...,1],a[...,2])*1.25)*3.2,0,1)*(al>.5)*sm(yy/Q,.55,.62)*sm(xx/W,.52,.56) # 襟巻き
    r=blur(r,1.5)
    tone=1-sm(l,.03,.62)*.86
    d=al*tone*(1+.012*noise(Q,W,60))
    p=lay(p,d*(1-r),INK)
    p=lay(p,al*r*(.62+.38*(1-sm(l,.12,.5))),SHU)
    g,v,u=glyph(1160);D=np.zeros((Q,W));put(D,g*.97,-130,-10);p=lay(p,D,INK)
    if n: p=embers(p,n)
    return seal(p,560,860,92)
if __name__=='__main__':
    os.makedirs(OUT,exist_ok=True)
    save(kiri(),'和_霧');save(sumi(),'和_墨');save(sumi(170),'和_墨_火の粉_少なめ');save(sumi(480),'和_墨_火の粉_多め')
