"""Render illustrative panel designs (not a native plug-in screenshot)."""
from PIL import Image, ImageDraw, ImageFont
import math
from pathlib import Path
W,H=1120,650
F="/usr/share/fonts/truetype/artifacts/inter/Inter_"
def font(size,bold=False):
    path=F+("700Bold.ttf" if bold else "400Regular.ttf")
    try: return ImageFont.truetype(path,size)
    except OSError: return ImageFont.truetype("DejaVuSans-Bold.ttf" if bold else "DejaVuSans.ttf",size)
def ir(c): return tuple(int(c[i:i+2],16) for i in (0,2,4))
def gradient(im,box,c0,c1,radius=0,ellipse=False):
    x,y,x2,y2=box; w=x2-x+1;h=y2-y+1
    a,b=ir(c0),ir(c1)
    field=Image.new("RGB",(w,h)); px=field.load()
    for yy in range(h):
        for xx in range(w):
            t=(xx/max(1,w-1)+yy/max(1,h-1))*.5
            px[xx,yy]=tuple(round(a[k]*(1-t)+b[k]*t) for k in range(3))
    mask=Image.new("L",(w,h));d=ImageDraw.Draw(mask)
    if ellipse:d.ellipse((0,0,w-1,h-1),fill=255)
    else:d.rounded_rectangle((0,0,w-1,h-1),radius,fill=255)
    im.paste(field,(x,y),mask)
def render(cel):
    im=Image.new("RGB",(W,H));d=ImageDraw.Draw(im)
    ink="#171b21" if cel else "#e6e1d3"; panel="#dad6c2" if cel else "#23313d"; paper="#eedfb7" if cel else "#11191f"
    def txt(x,y,s,size=12,bold=False,anchor="la",color=None):
        d.text((x,y),s,font=font(size,bold),fill=color or ink,anchor=anchor)
    if cel:
        d.rectangle((0,0,W,H),fill="#a9b5b1");d.rectangle((3,3,W-4,H-4),outline="#171b21",width=4)
        d.rectangle((10,10,W-10,90),fill="#ebe1c5",outline="#171b21",width=2)
    else:
        gradient(im,(0,0,W-1,H-1),"40505c","121c26");d.rectangle((0,0,W,90),fill="#131c24")
        d.line((0,89,W,89),fill="#63727b")
        for x in (10,W-10):
            for y in (10,H-10):
                d.ellipse((x-4,y-4,x+4,y+4),fill="#6c7980");d.line((x-2,y+2,x+2,y-2),fill="#151b22",width=2)
    txt(30,21,"HARMONIC PREAMP 70",34,True)
    txt(31,60,"ANALOG CHARACTER  /  FOUR-BAND EQ  /  OPTICAL DYNAMICS",12)
    def rect(b,fill,outline,rr=5,width=1):d.rounded_rectangle(b,rr,fill,outline,width)
    def button(b,s,on=True):
        x,y,x2,y2=b
        rect((x+3,y+3,x2+3,y2+3),"#171b21",None,4)
        rect(b,("#efb85d" if cel else "#a53c49") if on else ("#eee6d0" if cel else "#364452"),"#171b21" if cel else "#77818a",4,2 if cel else 1)
        txt((x+x2)//2,(y+y2)//2,s,11,True,"mm")
    rect((827,33,987,66),paper,ink,4,2 if cel else 1);txt(838,49,"Cel Shading" if cel else "Hardware",14,True,"lm");d.polygon([(966,46),(978,46),(972,53)],fill=ink)
    button((1001,33,1097,66),"BYPASS",False)
    def group(b,title,sub,sw):
        x,y,x2,y2=b
        rect((x+4,y+4,x2+4,y2+4),"#171b21",None,7)
        if cel:rect(b,panel,"#171b21",7,3);d.rectangle((x+4,y+4,x2-4,y+44),fill="#bdc7bc")
        else:gradient(im,b,"354653","23313d",5);d.rounded_rectangle(b,5,outline="#57636a",width=1);d.rectangle((x+2,y+2,x2-2,y+45),fill="#1a252f")
        txt(x+12,y+5,title,17,True);txt(x+12,y+28,sub,10)
        if sw:button(sw,"ON")
    group((18,108,223,505),"PREAMP","CLASS-A CHARACTER",(159,119,210,145))
    group((235,108,589,505),"EQUALIZER","PROPORTIONAL Q",(527,119,578,145))
    group((601,108,855,505),"OPTO","PROGRAM-DEPENDENT",(792,119,843,145))
    group((867,108,1102,505),"HARMONICS","EVEN / ODD MATRIX",(1038,119,1089,145))
    group((18,520,1102,636),"","",None)
    def dial(b,name,value,pos,red=False):
        x,y,w,h=b;cx=x+w//2;cy=y+17+int((h-17-21)*.5)
        r=int(min(w,h-17-21)*.39)
        txt(cx,y+2,name,11,True,"ma")
        def pt(rad,a):return (cx+rad*math.sin(a),cy-rad*math.cos(a))
        start=math.pi*1.25;end=math.pi*2.75
        for i in range(11):
            a=start+(end-start)*i/10
            d.line([pt(r+4,a),pt(r+7+(2 if i%5==0 else 0),a)],fill="#171b21" if cel else "#89959d",width=2 if cel else 1)
        a=start+(end-start)*pos
        d.arc((cx-r-9,cy-r-9,cx+r+9,cy+r+9),135,135+270*pos,fill="#bc2b24" if cel else "#dfb777",width=3 if cel else 2)
        bb=(cx-r,cy-r,cx+r,cy+r);inner=(cx-r+5,cy-r+5,cx+r-5,cy+r-5)
        d.ellipse((bb[0]+3,bb[1]+4,bb[2]+3,bb[3]+4),fill="#171b21")
        if cel:
            d.ellipse(bb,fill="#bc423b" if red else "#6d8d96",outline="#171b21",width=3)
            d.ellipse((inner[0]-1,inner[1]-2,inner[2]-1,inner[3]-2),fill="#e28067" if red else "#9cb9b7",outline="#171b21",width=2)
        else:
            gradient(im,bb,"666b6b","14171b",ellipse=True);gradient(im,inner,"bd6770" if red else "8a9192","5d1d2b" if red else "34383d",ellipse=True)
            d.ellipse(inner,outline="#171a1c",width=1)
        d.line([pt(r*.32,a),pt(r*.8,a)],fill="#171b21" if cel else "#ffebbc",width=3)
        rect((x+5,y+h-21,x+w-5,y+h),paper,"#171b21" if cel else "#44515c",2)
        txt(cx,y+h-10,value,11,False,"mm")
    dial((43,169,74,119),"INPUT","0.0 dB",.5);dial((130,169,74,119),"DRIVE","22.0 %",.22,True);dial((86,315,74,119),"TRIM","0.0 dB",.5)
    for i,(name,fr,kind) in enumerate(zip(("LOW","LOW MID","HIGH MID","HIGH"),("100 Hz","450 Hz","2500 Hz","10000 Hz"),("SHELF","BELL","BELL","SHELF"))):
        x=247+83*i; txt(x+39,161,name,11,True,"ma")
        dial((x,184,78,112),"FREQ",fr,.5);dial((x,327,78,112),"GAIN","0.0 dB",.5);txt(x+39,462,kind,10,True,"ma")
        if i>0:d.line((240+83*i,159,240+83*i,445),fill="#a4a69e" if cel else "#44515c")
    dial((619,169,100,119),"REDUCTION","0.0 %",0,True);dial((742,169,90,119),"MAKEUP","0.0 dB",.333)
    dial((619,315,100,119),"SC HI-PASS","80 Hz",.5);button((740,350,833,385),"LIMIT",False)
    dial((877,169,100,119),"EVEN / H2","0.0 %",0);dial((990,169,100,119),"ODD / H3","0.0 %",0)
    dial((934,315,100,119),"BLEND","0.0 %",0,True)
    txt(120,465,"INPUT COLOR / TRIM",10,True,"mm");txt(728,465,"COMPRESS (OFF) / LIMIT (ON)",10,True,"mm");txt(985,465,"INDEPENDENT COLOR STAGE",10,True,"mm")
    dial((40,529,86,100),"WET MIX","100.0 %",1);dial((148,529,86,100),"OUTPUT","0.0 dB",2/3)
    def meter(x,title):
        txt(x,542,title,11,True);rect((x,557,x+255,575),paper,None,2)
        for i in range(24):
            col=("#a39f8e" if cel else "#293a44")
            d.rectangle((x+int(i*255/24)+2,560,x+int((i+1)*255/24)-1,573),fill=col)
        for frac,label in ((0,"-60"),(.4,"-36"),(.8,"-12"),(1,"0")):
            txt(x+int(frac*250),579,label,10,False,"ra" if frac==1 else "la")
    meter(270,"INPUT  -90.0 dBFS");meter(555,"OUTPUT  -90.0 dBFS")
    rect((846,535,1090,628),"#171b21",None,5);rect((844,533,1088,626),"#f3e8c9" if cel else "#d8bb79","#171b21",5,2)
    cx,cy,r=966,604,48
    for i in range(7):
        a=-.9+i*.30;pt=lambda rad:(cx+rad*math.sin(a),cy-rad*math.cos(a))
        d.line([pt(r-3),pt(r+4)],fill="#171b21",width=2);tx,ty=pt(r+13);txt(tx,ty,str(30-5*i),9,False,"mm","#171b21")
    a=.9;d.line((cx,cy,cx+(r-3)*math.sin(a),cy-(r-3)*math.cos(a)),fill="#ab3738",width=2)
    txt(966,615,"GAIN REDUCTION   0.0 dB",11,True,"mm","#171b21")
    out=Path(__file__).parent/("cel-shading-preview.png" if cel else "hardware-preview.png")
    im.save(out,optimize=True)
for theme in (False,True):render(theme)
