"""Render original hardware/cel-shaded design previews. No reference photos embedded."""
from PIL import Image, ImageDraw, ImageFont, ImageFilter
import math
from pathlib import Path
import numpy as np
W,H,S=1240,805,2
F="/usr/share/fonts/truetype/artifacts/inter/Inter_"
def rgb(c):return tuple(bytes.fromhex(c.lstrip("#")))
def xy(v):return tuple(int(round(x*S)) for x in v)
def font(size,bold=False):
    path=F+("700Bold.ttf" if bold else "400Regular.ttf")
    try:return ImageFont.truetype(path,int(size*S))
    except OSError:return ImageFont.truetype("DejaVuSans-Bold.ttf" if bold else "DejaVuSans.ttf",int(size*S))
def polar(cx,cy,r,a):return (cx+r*math.sin(a),cy-r*math.cos(a))
def lobes(cx,cy,r,n,a,d):
    return [polar(cx,cy,r*(1-d*(.5+.5*math.cos(n*(i*math.tau/144-a)))),i*math.tau/144) for i in range(144)]
def wing(cx,cy,r,a):
    verts=[(-.15,-1.02),(.15,-1.02),(.27,-.58),(.55,-.37),(.63,.08),(.51,.48),(.25,.66),(-.25,.66),(-.51,.48),(-.63,.08),(-.55,-.37),(-.27,-.58)]
    return [(cx+r*(x*math.cos(a)-y*math.sin(a)),cy+r*(x*math.sin(a)+y*math.cos(a))) for x,y in verts]
def render(cel):
    im=Image.new("RGB",(W*S,H*S));d=ImageDraw.Draw(im);ink="#f0f3f5";black="#08131f";paper="#12253a" if cel else "#101f30"
    def rect(b,f=None,o=None,r=0,w=1):
        if r:d.rounded_rectangle(xy(b),r*S,fill=f,outline=o,width=max(1,int(w*S)))
        else:d.rectangle(xy(b),fill=f,outline=o,width=max(1,int(w*S)))
    def ell(b,f=None,o=None,w=1):d.ellipse(xy(b),fill=f,outline=o,width=max(1,int(w*S)))
    def poly(pts,f,o=None,w=1):
        v=[xy(p) for p in pts];d.polygon(v,fill=f)
        if o:d.line(v+[v[0]],fill=o,width=max(1,int(w*S)),joint="curve")
    def line(pts,f,w=1):d.line([xy(p) for p in pts],fill=f,width=max(1,int(w*S)),joint="curve")
    def txt(x,y,s,size=12,bold=False,anchor="la",color=ink):d.text(xy((x,y)),s,font=font(size,bold),fill=color,anchor=anchor)
    def gradient(b,c0,c1,shape="rect",radius=0,pts=None,radial=False,noise=0):
        x,y,x2,y2=xy(b);w=x2-x+1;h=y2-y+1
        Y,X=np.mgrid[0:h,0:w];X=X/max(1,w-1);Y=Y/max(1,h-1)
        if radial:t=np.clip(np.sqrt((X-.35)**2+(Y-.30)**2)/.85,0,1)
        else:t=np.clip(X*.40+Y*.60,0,1)
        a=np.array(rgb(c0));z=np.array(rgb(c1));p=a[None,None,:]*(1-t[...,None])+z[None,None,:]*t[...,None]
        if noise:
            rng=np.random.default_rng(70);p=p+rng.normal(0,noise,(h,w,1))
        field=Image.fromarray(np.uint8(np.clip(p,0,255)));mask=Image.new("L",(w,h));md=ImageDraw.Draw(mask)
        if shape=="ellipse":md.ellipse((0,0,w-1,h-1),fill=255)
        elif shape=="polygon":md.polygon([(int(px*S-x),int(py*S-y)) for px,py in pts],fill=255)
        else:md.rounded_rectangle((0,0,w-1,h-1),radius*S,fill=255)
        im.paste(field,(x,y),mask)
    def shade_polygon(pts,c0,c1):
        x=min(p[0] for p in pts)-1;y=min(p[1] for p in pts)-1
        x2=max(p[0] for p in pts)+1;y2=max(p[1] for p in pts)+1
        gradient((x,y,x2,y2),c0,c1,shape="polygon",pts=pts)
    def screw(x,y,r):
        b=(x-r,y-r,x+r,y+r);ell((x-r-1,y-r-1,x+r+1,y+r+1),black)
        if cel:ell(b,"#b3c5d1",black,1)
        else:gradient(b,"#d1dae0","#354b5b","ellipse")
        line([(x-r*.65,y+r*.32),(x+r*.65,y-r*.32)],black,1.8)
    def metal(cx,cy,r,a):
        b=(cx-r,cy-r,cx+r,cy+r);ell((cx-r-1.6,cy-r-1.6,cx+r+1.6,cy+r+1.6),black)
        if cel:
            ell(b,"#a7bccb")
            shades=["#e7eff3","#688394","#d0dce5","#91a9b8"]
            for i,c in enumerate(shades):
                d.pieslice(xy(b),math.degrees(a)-90+i*90,math.degrees(a)-90+(i+1)*90,fill=c)
            ell(b,None,black,1.1)
        else:
            x,y,x2,y2=xy(b);ww=x2-x+1;hh=y2-y+1
            Y,X=np.mgrid[0:hh,0:ww];xx=(X-(ww-1)/2)/((ww-1)/2);yy=(Y-(hh-1)/2)/((hh-1)/2)
            ang=np.arctan2(yy,xx)-a;rad=np.sqrt(xx**2+yy**2)
            t=np.clip(.54+.29*np.cos(2*ang)+.12*np.cos(4*ang)+.04*np.sin(rad*90),0,1)
            light=np.array([238,245,248]);dark=np.array([75,91,103]);pix=np.uint8(dark+(light-dark)*t[...,None])
            m=Image.new("L",(ww,hh));ImageDraw.Draw(m).ellipse((0,0,ww-1,hh-1),fill=255)
            im.paste(Image.fromarray(pix),(x,y),m);ell(b,None,"#dce4e7",.7)
    if cel:
        rect((0,0,W,H),"#142c45",black,0,4);rect((12,13,W-12,98),"#203e5b")
        rect((16,18,W-16,H-18),None,"#2f4961",0,1)
    else:
        gradient((0,0,W-1,H-1),"#34516c","#101f34",noise=.8)
        for i in range(5,H,5):line([(5,i),(W-5,i)],"#2e4458" if i%15==0 else "#293f54",.35)
        gradient((0,0,W-1,100),"#2b4157","#14263b",noise=.4)
    line([(16,99),(W-16,99)],"#718698",1)
    for x in [12,W-12]:
        for y in [12,H-12]:screw(x,y,5.5)
    txt(30,18,"HARMONIC PREAMP 70",38,True)
    txt(32,70,"CLASS A CHARACTER  /  FOUR-BAND EQ  /  OPTICAL DYNAMICS  /  HARMONIC MATRIX",12)
    def combo(b,caption):
        rect(b,paper,"#7c92a5",4,1.4);x,y,x2,y2=b;txt(x+10,(y+y2)/2,caption,13,True,"lm")
        poly([(x2-19,y+14),(x2-9,y+14),(x2-14,y+20)],ink)
    def switch(b,caption,on=True):
        x,y,x2,y2=b;rect((x+2,y+3,x2+2,y2+3),black,None,3)
        if cel:rect(b,"#b84047" if on else "#34495d","#8296a6",3,1.5)
        else:gradient(b,"#b84f54" if on else "#495d72","#541a26" if on else "#182738",radius=3);rect(b,None,"#8296a6",3,1)
        ell((x+7,(y+y2)/2-3,x+13,(y+y2)/2+3),"#f3d288" if on else "#647687")
        txt((x+x2)/2+5,(y+y2)/2,caption,11,True,"mm")
    combo((941,39,1096,74),"Cel Shading" if cel else "Hardware");switch((1110,39,1216,74),"BYPASS",False)
    def panel(b,title,subtitle,sw=None):
        x,y,x2,y2=b
        rect((x+3,y+4,x2+3,y2+4),black,None,2)
        if cel:rect(b,"#263c54",black,2,2.4);rect((x+3,y+2,x2-3,y+45),"#304c66")
        else:gradient(b,"#2e465d","#172c42",radius=2,noise=.3);rect(b,None,"#63788b",2,1.2);rect((x+2,y+2,x2-2,y+45),"#1a2e42")
        line([(x+10,y+46),(x2-10,y+46)],"#5c7486",.8)
        txt(x+13,y+4,title,17,True);txt(x+13,y+27,subtitle,10)
        if sw:switch(sw,"ON")
    panel((22,110,266,542),"PREAMP","INPUT STAGE",(199,125,255,153))
    panel((276,110,660,542),"EQUALIZER","PROPORTIONAL Q",(594,125,650,153))
    panel((670,110,904,542),"OPTO","DYNAMIC LEVELING",(841,125,897,153))
    panel((914,110,1218,542),"HARMONICS","EVEN / ODD MATRIX",(1153,125,1209,153))
    panel((22,554,1218,785),"MASTER","PARALLEL MIX / OUTPUT")
    def knob(b,name,val,pos,kind):
        x,y,w,h=b;cx=x+w/2;cy=y+20+(h-20-22)*.5;r=min(w,h-20-22)*.365;topY=cy-r*.12;a=math.pi*1.25+math.pi*1.5*pos
        txt(cx,y+3,name,12,True,"ma")
        for i in range(13):
            aa=math.pi*1.25+math.pi*1.5*i/12
            line([polar(cx,cy,r+5,aa),polar(cx,cy,r+5+(8 if i%3==0 else 4),aa)],ink,1.8 if i%3==0 else 1)
        bb=(cx-r,cy-r,cx+r,cy+r)
        if cel:
            ell((bb[0]+5,bb[1]+6,bb[2]+5,bb[3]+6),black);ell(bb,"#131e2a","#496176",2.4)
        else:
            for i in range(5,0,-1):ell((bb[0]-i+4,bb[1]-i+5,bb[2]+i+4,bb[3]+i+5),"#122337")
            gradient(bb,"#82909b","#0a1018","ellipse");ell(bb,None,"#080e16",1.3)
        pre=kind=="pre";pointer=kind=="pointer"
        pts=wing(cx,topY,r*.95,a) if pointer else lobes(cx,topY,r*.91,10 if pre else 9,a,.12 if pre else .14)
        poly([(xx+1.5,yy+5) for xx,yy in pts],"#511723" if pre else black)
        if cel:
            poly(pts,"#b7494e" if pre else "#354b5e")
            # Clip bright and dark facets to the same knob silhouette.
            mask=Image.new("L",im.size);ImageDraw.Draw(mask).polygon([xy(v) for v in pts],fill=255)
            overlay=im.copy();od=ImageDraw.Draw(overlay)
            od.polygon([xy(v) for v in [(cx-r*1.3,topY-r),(cx+r*.7,topY-r),(cx-r*.3,topY+r*.2),(cx-r*1.3,topY+r*.2)]],fill="#df7771" if pre else "#667f92")
            od.rectangle(xy((cx-r,topY+r*.32,cx+r,topY+r*1.12)),fill="#7e2631" if pre else "#142231")
            im.paste(overlay,(0,0),mask)
            line(pts+[pts[0]],black,2.2)
        else:
            shade_polygon(pts,"#cc6871" if pre else "#647380","#42141e" if pre else "#111923");line(pts+[pts[0]],black,1)
        if pre:
            rr=r*.57;b2=(cx-rr,topY-rr,cx+rr,topY+rr)
            if cel:ell(b2,"#8d2736","#4b1924",2)
            else:gradient(b2,"#6e1d2c","#bb4e56","ellipse");ell(b2,None,"#541723",1.4)
            line([polar(cx,topY,r*.53,a),polar(cx,topY,r*.83,a)],ink,3.3 if cel else 2.6)
        else:
            metal(cx,topY,r*(.34 if pointer else .55),a)
            if pointer:line([polar(cx,topY,r*.45,a),polar(cx,topY,r*.90,a)],ink,3)
            else:
                q=polar(cx,topY,r*.73,a);ell((q[0]-2.7,q[1]-2.7,q[0]+2.7,q[1]+2.7),ink)
        rect((x+7,y+h-22,x+w-7,y+h),paper,"#506475" if not cel else black,2,1)
        txt(cx,y+h-11,val,12,False,"mm")
    knob((43,188,104,144),"INPUT GAIN","0.0 dB",.5,"pre");knob((151,188,104,144),"DRIVE","22.0 %",.22,"pre");knob((96,355,105,143),"TRIM","0.0 dB",.5,"pointer")
    for i,(band,fr,kind) in enumerate(zip(("LOW","LOW MID","HIGH MID","HIGH"),("100 Hz","450 Hz","2500 Hz","10000 Hz"),("SHELF","BELL","BELL","SHELF"))):
        x=280+93*i;txt(x+44,170,band,12,True,"ma")
        knob((x,197,88,137),"FREQ",fr,.5,"round");knob((x,365,88,137),"GAIN","0.0 dB",.5,"pointer")
        txt(x+44,516,kind,10,True,"ma")
        if i>0:line([(277+93*i,163),(277+93*i,512)],"#577084",.7)
    knob((670,188,109,144),"REDUCTION","0.0 %",0,"round");knob((790,188,109,144),"MAKEUP","0.0 dB",1/3,"pointer")
    knob((670,355,109,143),"SC HI-PASS","80 Hz",.5,"round");switch((796,403,895,439),"LIMIT",False)
    knob((925,188,128,144),"EVEN / H2","0.0 %",0,"round");knob((1081,188,128,144),"ODD / H3","0.0 %",0,"round")
    knob((1002,355,128,143),"BLEND","0.0 %",0,"round")
    txt(144,519,"INPUT COLOR / TRIM",11,True,"mm");txt(787,519,"COMPRESS (OFF) / LIMIT (ON)",10,True,"mm");txt(1066,519,"INDEPENDENT COLOR STAGE",11,True,"mm")
    knob((50,611,116,158),"WET MIX","100.0 %",1,"round");knob((193,611,116,158),"OUTPUT","0.0 dB",2/3,"pointer")
    def meter(x,y,label):
        txt(x,y,label,12,True);rect((x,y+20,x+386,y+41),paper,None,2)
        for i in range(30):rect((x+i*386/30+2,y+23,x+(i+1)*386/30-1,y+38),"#33485b")
        for frac,label in ((0,"-60"),(.4,"-36"),(.8,"-12"),(1,"0")):txt(x+frac*384,y+45,label,10,False,"ra" if frac==1 else "la")
    meter(344,611,"INPUT PEAK   -90.0 dBFS");meter(344,697,"OUTPUT PEAK   -90.0 dBFS")
    txt(855,617,"METER SOURCE",12,True,"mm");combo((772,636,938,671),"OUT VU")
    txt(855,699,"0 VU = -18 dBFS RMS",11,False,"mm");txt(855,733,"GR  0.0 dB",15,True,"mm")
    # Measured VU display with a generous square black bezel, round amber dial and original scale.
    bx,by,bx2,by2=988,570,1195,777
    rect((bx+3,by+4,bx2+3,by2+4),black,None,10)
    if cel:rect((bx,by,bx2,by2),"#1b2531",black,10,3)
    else:gradient((bx,by,bx2,by2),"#4a5360","#080c13",radius=10);rect((bx,by,bx2,by2),None,"#718391",10,1)
    for x in [bx+14,bx2-14]:
        for y in [by+14,by2-14]:screw(x,y,5.4)
    cx=(bx+bx2)/2;cy=(by+by2)/2;r=(bx2-bx)*.455
    ell((cx-r-5,cy-r-5,cx+r+5,cy+r+5),"#070e16");ell((cx-r-2.6,cy-r-2.6,cx+r+2.6,cy+r+2.6),None,"#6b7880",2.4 if cel else 1.5)
    if cel:ell((cx-r,cy-r,cx+r,cy+r),"#e9cf70");ell((cx-r+7,cy-r+8,cx+r-13,cy+r-12),"#f8e6a3")
    else:gradient((cx-r,cy-r,cx+r,cy+r),"#f7e0a1","#c89d50","ellipse",radial=True,noise=.25)
    ell((cx-r,cy-r,cx+r,cy+r),None,black,1.5)
    p=cy+r*.53;rr=r*.91;ang=[-1.05,-.76,-.58,-.40,-.22,-.06,.04,.59,1.05];vs=[-20,-10,-7,-5,-3,-1,0,3,5];tc="#25201a";red="#ad282e"
    def angle(v):return np.interp(v,vs,ang)
    def arc(a,b,fill,width):
        line([polar(cx,p,rr,a+(b-a)*i/70) for i in range(71)],fill,width)
    arc(-1.05,1.05,tc,2);arc(angle(0),angle(5),red,2.6)
    for v in [-20,-10,-7,-5,-3,-2,-1,0,1,3,5]:
        a=angle(v);lab=v not in [-2,-1,1];col=red if v>=0 else tc
        line([polar(cx,p,rr-3,a),polar(cx,p,rr-(12 if lab else 8),a)],col,1.8 if lab else 1)
        if lab:
            x,y=polar(cx,p,rr+10,a);txt(x,y,str(v),10,True,"mm",col)
    txt(cx,cy+4,"VU",25,True,"mm",tc)
    line([(cx,p),polar(cx,p,rr-1,-1.05)],"#5d2527",1.9);ell((cx-7,p-7,cx+7,p+7),black);metal(cx,p,5.2,0)
    txt(cx,cy+r*.74+1,"-60.0 VU",10,True,"mm",tc)
    out=Path(__file__).parent/("cel-shading-preview.png" if cel else "hardware-preview.png")
    im.resize((W,H),Image.Resampling.LANCZOS).quantize(colors=256,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE).save(out,optimize=True)
for theme in (False,True):render(theme)
