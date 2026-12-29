# PVの終わり: タイトル画面が、斬り口からにじむ和紙に変わり、サムネイル(和_墨_火の粉_多め)と同じ絵で止まる
# python make_ending.py コマのフォルダ [確認だけのコマ番号...]   → コマのフォルダ/r8/Log/ending/0000.jpg〜
import sys,os,subprocess
from concurrent.futures import ProcessPoolExecutor
import numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import make_sumi_thumb as Z
from make_sumi_thumb import W,Q,sm,lay,noise,blur,INK,SHU
D=sys.argv[1].replace('\\','/')+'/r8/Log/';BASE=160;LEN=420       # タイトルの160コマ目から7秒
INKIN=37;ZOOM=275;SEAL=299                     # にじみ始め・近づき終わり・判。太鼓の打つ所に合わせてある
def rgb(k,j):
    f=f'{D}title/{BASE+5*k+j:04d}.jpg'
    r=subprocess.run(['ffmpeg','-v','error','-i',f,'-f','rawvideo','-pix_fmt','rgb24','-'],capture_output=True).stdout
    return np.frombuffer(r,np.uint8).reshape(Q,W,3).astype(np.float32)/255
def matte(k,j):                             # 黒地・白地の2枚 → 色(透明度を掛けた物)と透明度
    b,w=rgb(k,j),rgb(k,j+1);a=np.clip((1-(w-b).mean(2)-.015)/.97,0,1);return np.dstack([b*(a>0)[...,None],a])
def warp(a,s,ox,oy):                        # 拡大して置く(縦横まっすぐなので1方向ずつ)
    for ax,n,o in((0,Q,oy),(1,W,ox)):
        m=a.shape[ax];c=(np.arange(n)+.5-o)/s-.5;i=np.floor(c).astype(int);f=(c-i).astype(np.float32);ok=(c>-.5)&(c<m-.5)
        sh=[1]*a.ndim;sh[ax]=n;f=(f*1).reshape(sh);g=lambda q:np.take(a,np.clip(q,0,m-1),ax)
        a=(g(i)*(1-f)+g(i+1)*f)*ok.reshape(sh)
    return a
G=None
def init():
    global G
    Z.kiri();Z.sumi();Z.sumi(170)           # サムネイルと同じ紙・同じ字になるように乱数を進める
    p=Z.paper().astype(np.float32);pn=(1+.012*noise(Q,W,60)).astype(np.float32);g=Z.glyph(1160)[0].astype(np.float32)*.97
    se=Z.img(Z.U+'Loading/seal.png',92,92)[...,3]*(1-.35*sm(noise(92,92,1.3),.7,1.7))
    yy,xx=np.mgrid[0:Q,0:W];t=np.deg2rad(29.2)
    X,Y=xx-740,yy-450;v=np.hypot(-X*np.sin(t)+Y*np.cos(t),(X*np.cos(t)+Y*np.sin(t))*.42)   # ロゴの斬り口から細長く広がる
    r=np.random.default_rng(3);bn=lambda s:(lambda n:n/n.std())(blur(r.standard_normal((Q+420,W+420)),s)[210:-210,210:-210])
    F=(v/900+.075*bn(70)+.030*bn(16)+.014*bn(4)+.010*bn(1.5)).astype(np.float32);F-=F.min()
    # ゲームのロゴの位置と大きさ
    def box(a): x=np.where((a>.9).sum(0)>3)[0];y=np.where((a>.9).sum(1)>3)[0];return x[0],x[-1],y[0]
    A=Z.img(Z.U+'Title/logo.png',745,640)[...,3];b=box(A);c=box(matte(0,3)[...,3]);s=(c[1]-c[0])/(b[1]-b[0])
    G=dict(p=p,pn=pn,g=g,se=se,F=F,lg=(s,c[0]-s*b[0],c[2]-s*b[2]))
def embers(p,e,al):                         # サムネイルと同じ粒を、右下から流して元の場所で止める。e:0→1
    q=np.random.default_rng(8);DD=np.zeros((Q,W),np.float32);K=np.zeros((Q,W),np.float32);i=0;w2=np.random.default_rng(5)
    way=[(.80,.035),(.93,.03),(1.10,.05)]
    while i<480:
        a=(-.38+1.55*q.random()**1.25)*np.pi;c,b=way[q.integers(3)]
        k=c+.05*np.sin(a*2.3+c*9)+q.normal(0,b*(1+max(a,0)*.5)) if q.random()<.82 else q.uniform(.7,1.3)
        x=1200+740*k*np.cos(a);y=610-590*k*np.sin(a)
        if not(10<x<W-10 and 10<y<Q-10) or (70<x<715 and 140<y<750): continue
        if 1130<x<1740 and y>130 and q.random()<.75: continue
        i+=1
        jit=q.normal(0,.25);z=q.random()
        s=q.uniform(.9,2.0) if z<.80 else q.uniform(2.2,4.2) if z<.97 else q.uniform(5,7)
        L=s*(q.uniform(3,7) if q.random()<.3 and s<3 else q.uniform(1,1.7));m=int(L+s+8)
        f1,f2,f3=q.uniform(0,6),q.uniform(0,6),q.uniform(0,6);op=q.uniform(.7,1);ink=q.random()<.16
        back=(1-e)*w2.uniform(.7,1.7);kk=k+.05*np.sin(back*5+i)*min(back,1)
        A=a-back;x=1200+740*kk*np.cos(A);y=610-590*kk*np.sin(A)
        if not(-20<x<W+20 and -20<y<Q+20): continue
        th=np.arctan2(-590*np.cos(A),-740*np.sin(A))+jit+back*w2.uniform(-2,2)
        X,Y=int(np.floor(x)),int(np.floor(y));fx,fy=(x-X,y-Y) if e<1 else (0,0)
        yy,xx=np.mgrid[-m:m+1,-m:m+1].astype(np.float32);xx=xx-fx;yy=yy-fy
        u=xx*np.cos(th)+yy*np.sin(th);v=-xx*np.sin(th)+yy*np.cos(th);f=np.arctan2(v,u)
        rough=1+.22*np.sin(3*f+f1)+.16*np.sin(5*f+f2)+.1*np.sin(8*f+f3)
        g=(1-sm(np.hypot(u/L,v/s)*s/rough,s-.7,s+.7))*op
        T=K if ink else DD
        y0,y1,x0,x1=max(Y-m,0),min(Y+m+1,Q),max(X-m,0),min(X+m+1,W)
        if y1>y0 and x1>x0: T[y0:y1,x0:x1]=np.maximum(T[y0:y1,x0:x1],g[y0-Y+m:y1-Y+m,x0-X+m:x1-X+m])
    p=lay(p,K*.85*al,INK);d=(DD*.95*al)[...,None];return p*(1-d)+np.array([.74,.17,.10])*d
yy,xx=np.mgrid[0:Q,0:W]
def frame(t):
    k=t;c=lambda a,b:float(np.clip((t-a)/(b-a),0,1));es=lambda x:x*x*x*(x*(6*x-15)+10)
    z=es(c(20,ZOOM));s=1+.22*z;ox,oy=-(int(W*1.22)-W-20)*z,-(int(Q*1.22)-Q)*z
    pl=warp(matte(k,1),s,ox,oy);a=pl[...,3]
    lg=G['lg'];ls=lg[0]+(1160/745-lg[0])*z;lx=lg[1]+(-130-lg[1])*z;ly=lg[2]+(-10-lg[2])*z
    M=sm(c(INKIN,INKIN+195)*(G['F'].max()+.16)-G['F'],0,.13)
    out=0
    if M.min()<1:                           # ゲームの画面
        cs=1+.10*z;bg=warp(rgb(k,0),cs,-(cs-1)*W*.5,-(cs-1)*Q*.5)
        out=bg*(1-a[...,None])+pl[...,:3]
        r=ls/lg[0];ui=warp(matte(k,3),r,lx-r*lg[1],ly-r*lg[2])
        out=out*(1-ui[...,3:])+ui[...,:3]
        y=out@np.array([.299,.587,.114],np.float32)[...,None];out=(out-y)*1.1+y*1.05-.0325   # PVのほかの場面と同じ色の直し
    # 墨の絵
    co=pl[...,:3]/np.maximum(a,.02)[...,None];l=co@np.array([.3,.59,.11],np.float32)
    ty,tx=(yy-oy)/s,(xx-ox)/s               # 襟巻きの範囲は人物と一緒に動かす
    sy,sx=ty*1.22-237,tx*1.22-402
    rd=np.clip((co[...,0]-np.maximum(co[...,1],co[...,2])*1.25)*3.2,0,1)*(a>.5)*sm(sy/Q,.55,.62)*sm(sx/W,.52,.56);rd=blur(rd,1.5)
    p=lay(G['p'],a*(1-sm(l,.03,.62)*.86)*G['pn']*(1-rd),INK)
    p=lay(p,a*rd*(.62+.38*(1-sm(l,.12,.5))),SHU)
    p=embers(p,1-(1-c(INKIN+15,LEN-15))**2.6,c(INKIN+15,INKIN+95))
    p=lay(p,warp(G['g'],ls/(1160/745),lx,ly),INK)
    if t>=SEAL:
        q=c(SEAL,SEAL+7);w=1.35-.35*q;p=lay(p,warp(G['se'],w,560-46*(w-1),860-46*(w-1))*.92*q,SHU)
    edge=(M*(1-M)*4)[...,None]              # にじみの縁は少し濃い
    m=M[...,None];o=out*(1-m)+p*m;o=o*(1-.16*edge*m)
    return (np.clip(o,0,1)*255+.5).astype(np.uint8)
def part(ts):
    os.makedirs(D+'ending',exist_ok=True)
    x=subprocess.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s',f'{W}x{Q}','-r','60','-i','-','-start_number',str(ts[0]),'-q:v','1','-qmin','1',D+'ending/%04d.jpg'],stdin=subprocess.PIPE)
    for t in ts: x.stdin.write(frame(t).tobytes())
    x.stdin.close();x.wait()
if __name__=='__main__':
    pick=[int(x) for x in sys.argv[2:]];n=18
    J=[[t] for t in pick] or [list(range(i,min(i+6,LEN))) for i in range(0,LEN,6)]
    with ProcessPoolExecutor(min(n,len(J)),initializer=init) as ex: list(ex.map(part,J))
