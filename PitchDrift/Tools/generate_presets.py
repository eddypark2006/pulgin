# Generates PitchDrift/Source/Presets.cpp from the preview's preset definitions
import json
def alt(n,a,b,stp):
    r=[[i*stp,(b if i%2 else a),'step'] for i in range(n)]; r.append([n*stp,a]); return r
def seq(vals,stp,sh='step'):
    r=[[i*stp,v,sh] for i,v in enumerate(vals)]; r.append([len(vals)*stp,vals[0]]); return r
def perBeat(offs,bars=1):
    r=[]
    for b in range(4*bars):
        for o,v in offs: r.append([b+o,v,'step'])
    r.append([4*bars,offs[0][1]]); return r
RND=lambda L:[[0,1,'step'],[L*4,1]]
CLEAN=seq([0,12,0,12],1); SUB=[[0,0,'step'],[3,-12,'step'],[4,0]]; FAST=alt(8,0,12,.5); TRILL=alt(16,0,12,.25); DOWN=seq([0,-12,0,-12],1)
OFF=[[0,0,'step'],[.75,12,'step'],[1,0,'step'],[1.75,12,'step'],[2,0,'step'],[2.5,12,'step'],[2.75,0,'step'],[3.5,12,'step'],[4,0]]
GALLOP=perBeat([[0,0],[.5,12],[.75,0]]); ROLL=[[0,0,'step'],[3,12,'step'],[3.25,0,'step'],[3.5,12,'step'],[3.625,0,'step'],[3.75,12,'step'],[3.875,0,'step'],[4,0]]
HALF=[[0,0,'step'],[4,12,'step'],[8,0]]; SLIDE=[[0,0,'smooth'],[2,12,'smooth'],[4,0]]
STUT=[[0,0,'step'],[.75,12,'step'],[1.5,0,'step'],[2,12,'step'],[2.75,0,'step'],[3.5,12,'step'],[4,0]]
BUILD=[[0,0,'step']]+[[12+i*.25,(0 if i%2 else 12),'step'] for i in range(16)]+[[16,0]]
CALL=[[0,0,'step']]+[[x+4,y,s] for x,y,s in alt(8,0,12,.5)[:-1]]+[[8,0]]
G=[
dict(c='grit',ko=['언더그라운드 그릿','옥타브 점프에 테이프 포화·소프트 클립·12비트를 얹어 거칠고 두껍게.'],en=['Underground grit','Octave jump with tape saturation, soft clip, and 12-bit crunch.'],len=1,p=CLEAN,k=dict(glide=10),t=dict(drive=45,dens=100,clip=40,bits=12,rate=24000,noise=10,tone=9000,widen=40,comp=40)),
dict(c='grit',ko=['로파이 크런치','하프타임 옥타브에 낮은 샘플레이트와 바이닐 잡음.'],en=['Lo-fi crunch','Half-time octave with low sample rate and vinyl dust.'],len=2,p=HALF,k=dict(glide=20),t=dict(drive=20,dens=60,bits=10,rate=16000,noise=30,tone=6000,comp=30,widen=30)),
dict(c='grit',ko=['8비트 점프','빠른 옥타브 점프를 6비트·11kHz로 깎아 게임기 같은 소리로.'],en=['8-bit jump','Fast octave jumps crushed to 6-bit, 11 kHz.'],len=1,p=FAST,k=dict(glide=0),t=dict(drive=30,clip=60,cm='hard',bits=6,rate=11000,tone=12000)),
dict(c='grit',ko=['퍼즈 서브 드롭','마지막 박의 옥타브 드롭을 퍼즈와 하드 클립으로 찢어지게.'],en=['Fuzz sub drop','Last-beat octave drop torn up with fuzz and hard clip.'],len=1,p=SUB,k=dict(glide=0),t=dict(sat='fuzz',drive=60,dens=120,clip=50,cm='hard',tone=7000,comp=50)),
dict(c='grit',ko=['디지털 먼지','옥타브 트릴 위로 낮은 비트·샘플레이트와 잡음이 자글자글.'],en=['Digital dust','Octave trill buried in low bits, low rate, and crackle.'],len=1,p=TRILL,k=dict(glide=0),t=dict(bits=8,rate=8000,noise=45,tone=5000,widen=60),g=dict(mix=30,size=40,dens=25,spread=12,q='oct',rev=30,scat=150,width=100)),
dict(c='grit',ko=['폴드 글리치','웨이브 폴딩으로 파형을 접어 금속성으로 지글거리는 점프.'],en=['Fold glitch','Wavefolded octave jumps with a metallic sizzle.'],len=1,p=FAST,k=dict(glide=0),t=dict(drive=50,clip=70,cm='fold',bits=10,tone=11000),g=dict(mix=40,size=30,dens=40,spread=12,q='oct',rev=50,scat=120,fb=30,width=100)),
dict(c='grit',ko=['튜브 웜스','튜브 포화로 따뜻하게 살짝만 거칠게. 어디에나 무난해요.'],en=['Tube warmth','Gentle tube warmth with a little grit.'],len=1,p=CLEAN,k=dict(glide=10),t=dict(sat='tube',drive=25,dens=80,tone=12000,comp=35,widen=30)),
dict(c='grit',ko=['하드 클립 트랩','하드 클립과 강한 컴프로 앞으로 튀어나오는 트랩 점프.'],en=['Hard clip trap','Hard-clipped, heavily compressed trap jump.'],len=1,p=CLEAN,k=dict(glide=5),t=dict(drive=35,clip=65,cm='hard',comp=60,widen=30,dens=60)),
dict(c='grit',ko=['카세트 테이프','늘어지는 카세트처럼 옥타브를 미끄러지고, 히스 잡음이 깔려요.'],en=['Cassette tape','Slides octaves like a stretched cassette with tape hiss.'],len=1,p=SLIDE,k=dict(glide=30),t=dict(drive=30,dens=90,rate=22000,noise=25,tone=8000,comp=25),x=dict(dly=dict(wet=25,spd=1.5,time=12))),
dict(c='grit',ko=['라디오 점프','좁은 대역과 튜브 일그러짐으로 낡은 라디오에서 나오는 엇박 점프.'],en=['Radio jump','Offbeat jumps through a narrow, tube-driven old radio.'],len=1,p=OFF,k=dict(glide=5),t=dict(sat='tube',drive=40,bits=10,noise=20,tone=3500)),
dict(c='grit',ko=['스퀘어 퍼즈','퍼즈를 세게 걸어 네모난 파형처럼 깨지는 빠른 점프.'],en=['Square fuzz','Fast jumps fuzzed into a near-square wave.'],len=1,p=FAST,k=dict(glide=0),t=dict(sat='fuzz',drive=80,dens=120,clip=30,cm='hard',tone=9000)),
dict(c='grit',ko=['4비트 크런치','옥타브 트릴을 4비트·6kHz로 끝까지 깎았어요. 원음과 섞어서.'],en=['4-bit crunch','Octave trill crushed to 4-bit, 6 kHz, blended in.'],len=1,p=TRILL,k=dict(glide=0),t=dict(bits=4,rate=6000,mix=70,tone=10000)),
dict(c='grit',ko=['다크 서브 그릿','아래 옥타브 점프에 어두운 톤과 묵직한 튜브 포화.'],en=['Dark sub grit','Down-octave jumps with dark tone and heavy tube saturation.'],len=1,p=DOWN,k=dict(glide=10),t=dict(sat='tube',drive=50,dens=130,tone=4000,comp=50)),
dict(c='grit',ko=['폴드 롤','마지막 박 옥타브 롤을 웨이브 폴딩으로 금속성으로.'],en=['Fold roll','Last-beat octave roll turned metallic with wavefolding.'],len=1,p=ROLL,k=dict(glide=0),t=dict(drive=40,clip=60,cm='fold',tone=12000)),
dict(c='grit',ko=['노이즈 갤럽','말발굽 리듬 점프에 잡음과 12비트, 넓은 스테레오.'],en=['Noise gallop','Galloping jumps with noise, 12-bit grit, and wide stereo.'],len=1,p=GALLOP,k=dict(glide=3),t=dict(bits=12,rate=18000,noise=50,widen=50,drive=20)),
dict(c='grit',ko=['그릿 스프레이','옥타브 그레인 스프레이를 10비트로 거칠게 깎았어요.'],en=['Grit spray','Octave grain spray roughened to 10-bit.'],len=1,p=CLEAN,k=dict(glide=10),t=dict(drive=35,bits=10,tone=10000,widen=40),g=dict(mix=45,size=90,dens=18,spread=12,q='oct',rev=25,scat=250,fb=10,width=80)),
dict(c='safe',ko=['옥타브 점프 클린','박마다 원음과 한 옥타브 위를 오가요.'],en=['Clean octave jump','Root and octave-up on alternating beats.'],len=1,p=CLEAN,k=dict(glide=10)),
dict(c='safe',ko=['빠른 옥타브 점프','8분음표마다 옥타브를 오가요.'],en=['Fast octave jump','Octave flips every 8th note.'],len=1,p=FAST,k=dict(glide=5)),
dict(c='safe',ko=['옥타브 트릴','16분음표로 빠르게 옥타브를 떨어요.'],en=['Octave trill','Rapid 16th-note octave flutter.'],len=1,p=TRILL,k=dict(glide=0)),
dict(c='safe',ko=['다운 점프','한 옥타브 아래로 뛰었다 돌아와요.'],en=['Down jump','Drops an octave and back.'],len=1,p=DOWN,k=dict(glide=10)),
dict(c='safe',ko=['엇박 점프','엇박에서 옥타브로 튀어 그루브가 살아나요.'],en=['Offbeat jump','Octave pops on the offbeats.'],len=1,p=OFF,k=dict(glide=5)),
dict(c='safe',ko=['갤럽 옥타브','말발굽 리듬으로 옥타브를 타요.'],en=['Gallop octave','Octave jumps in a galloping rhythm.'],len=1,p=GALLOP,k=dict(glide=3)),
dict(c='safe',ko=['트랩 롤 옥타브','마지막 박에서 옥타브 롤이 쏟아져요.'],en=['Trap roll octave','Rolls octaves on the last beat.'],len=1,p=ROLL,k=dict(glide=0)),
dict(c='safe',ko=['서브 드롭','마지막 박에서만 한 옥타브 툭 떨어져요.'],en=['Sub drop','Drops an octave on the last beat only.'],len=1,p=SUB,k=dict(glide=0)),
dict(c='safe',ko=['2옥타브 사다리','2마디 동안 2옥타브 위까지 올라갔다 내려와요.'],en=['Two-octave ladder','Climbs two octaves and back down.'],len=2,p=seq([0,12,24,12,0,-12,0,12],1),k=dict(glide=10)),
dict(c='safe',ko=['하프타임 옥타브','첫 마디는 원음, 둘째 마디는 한 옥타브 위.'],en=['Half-time octave','Bar one at root, bar two an octave up.'],len=2,p=HALF,k=dict(glide=20)),
dict(c='safe',ko=['옥타브 슬라이드','한 옥타브를 부드럽게 미끄러져 오르내려요.'],en=['Octave slide','Glides up and down an octave.'],len=1,p=SLIDE,k=dict(glide=30)),
dict(c='safe',ko=['셋잇단 옥타브','박마다 셋잇단으로 원음-위-원음을 타요.'],en=['Triplet octave','Root-up-root in triplets every beat.'],len=1,p=perBeat([[0,0],[1/3,12],[2/3,0]]),k=dict(glide=0)),
dict(c='safe',ko=['스윙 옥타브','박마다 스윙 리듬으로 위로 튀어요.'],en=['Swing octave','Swung octave pops on every beat.'],len=1,p=perBeat([[0,0],[2/3,12]]),k=dict(glide=5)),
dict(c='safe',ko=['더블 옥타브 점프','원음과 2옥타브 위를 오가요.'],en=['Double octave jump','Root and two octaves up.'],len=1,p=seq([0,24,0,24],1),k=dict(glide=10)),
dict(c='safe',ko=['서브 바운스','8분음표마다 원음과 아래 옥타브를 오가요.'],en=['Sub bounce','Root and octave-down every 8th.'],len=1,p=alt(8,0,-12,.5),k=dict(glide=5)),
dict(c='safe',ko=['옥타브 스터터','3-3-2 리듬으로 옥타브가 말을 더듬듯 튀어요.'],en=['Octave stutter','Octave jumps in a stuttering 3-3-2 rhythm.'],len=1,p=STUT,k=dict(glide=3)),
dict(c='safe',ko=['드롭 앤 라이즈','아래 옥타브로 떨어졌다가 위 옥타브로 솟아올라요.'],en=['Drop and rise','Dips an octave down, then rises an octave up.'],len=1,p=seq([0,-12,0,12],1),k=dict(glide=10)),
dict(c='safe',ko=['콜 앤 리스폰스','첫 마디는 그대로, 둘째 마디에서 8분 옥타브로 대답해요.'],en=['Call and response','Bar one plain, bar two answers with 8th-note octaves.'],len=2,p=CALL,k=dict(glide=5)),
dict(c='safe',ko=['4마디 빌드업','3마디는 그대로 두고 4마디째 옥타브 트릴로 터뜨려요.'],en=['Four-bar build','Holds for three bars, then explodes into an octave trill.'],len=4,p=BUILD,k=dict(glide=0)),
dict(c='safe',ko=['4마디 옥타브 체인지','마디마다 원음 → 위 → 원음 → 아래로 바뀌어요.'],en=['Four-bar octave change','Root, up, root, down, one bar each.'],len=4,p=[[0,0,'step'],[4,12,'step'],[8,0,'step'],[12,-12,'step'],[16,0]],k=dict(glide=15)),
dict(c='safe',ko=['랜덤 옥타브','언제 뛸지 모르는 옥타브 점프. 무작위여도 키 안이에요.'],en=['Random octave','Unpredictable octave jumps that stay in key.'],mode='random',len=1,p=RND(1),kr=dict(amount=12,speed=4,smooth=0,chaos=40)),
dict(c='safe',ko=['랜덤 업 옥타브','무작위로 위 옥타브로만 튀어요.'],en=['Random up octave','Randomly pops up an octave, never down.'],mode='random',len=1,p=RND(1),kr=dict(amount=12,speed=3,smooth=0,chaos=50),x=dict(dir='up')),
dict(c='safe',ko=['랜덤 2옥타브','위아래 2옥타브까지 무작위로 크게 튀어요.'],en=['Random two octaves','Random jumps up to two octaves either way.'],mode='random',len=1,p=RND(1),kr=dict(amount=24,speed=6,smooth=0,chaos=60)),
dict(c='safe',ko=['옥타브 스프레이','옥타브 점프 위로 옥타브 그레인이 흩뿌려져요.'],en=['Octave spray','Octave grains sprayed over a clean octave jump.'],len=1,p=CLEAN,k=dict(glide=10),g=dict(mix=45,size=90,dens=18,spread=12,q='oct',rev=25,scat=250,fb=10,width=80)),
dict(c='near',lock='fifth',ko=['옥타브 점프','처음 만든 그 프리셋. 마지막에 5도를 거쳐 돌아와요.'],en=['Octave jump','The original. Passes through a fifth on the way back.'],len=1,p=[[0,0,'step'],[1,12,'step'],[2,0,'step'],[3,7,'linear'],[4,0]],k=dict(glide=10)),
dict(c='near',lock='fifth',ko=['5도 점프','원음과 5도 위를 오가다 옥타브로 튀어요.'],en=['Fifth jump','Root and fifth, popping to the octave.'],len=1,p=seq([0,7,0,7,12,7,0,7],.5),k=dict(glide=8)),
dict(c='near',lock='fifth',ko=['파워코드 점프','원음·5도·옥타브를 타는 파워코드 모양.'],en=['Power chord jump','Root, fifth, octave like a power chord.'],len=1,p=seq([0,7,12,7],1),k=dict(glide=5)),
dict(c='near',lock='fifth',ko=['4도 점프','원음과 4도 위를 오가요.'],en=['Fourth jump','Root and a fourth up.'],len=1,p=seq([0,5,0,5,12,5,0,5],.5),k=dict(glide=8)),
dict(c='near',lock='fifth',ko=['5도 사다리','5도씩 2옥타브까지 올라갔다 내려와요.'],en=['Fifth ladder','Climbs in fifths up to two octaves.'],len=2,p=seq([0,7,12,19,24,19,12,7],1),k=dict(glide=10)),
dict(c='near',lock='fifth',ko=['다운 5도','4도 아래와 옥타브 아래로 내려가요.'],en=['Down fifth','Drops to the fourth below and the octave below.'],len=1,p=seq([0,-5,-12,-5],1),k=dict(glide=10)),
dict(c='near',lock='fifth',ko=['랜덤 5도','옥타브와 5도·4도 사이를 무작위로 오가요.'],en=['Random fifths','Random jumps between octaves, fifths, and fourths.'],mode='random',len=1,p=RND(1),kr=dict(amount=12,speed=4,smooth=0,chaos=40)),
]
SH={'smooth':0,'linear':1,'step':2}
KMAP=dict(amount='dAmount',glide='dGlide',mix='dMix')
KRMAP=dict(amount='rAmount',speed='rSpeed',smooth='rSmooth',chaos='chaos',spike='spike',mix='rMix')
GMAP=dict(mix='gMix',size='gSize',dens='gDens',pitch='gPitch',spread='gSpread',rev='gRev',scat='gScat',fb='gFb',width='gWidth')
TMAP=dict(drive='tDrive',dens='tDens',clip='tClip',bits='tBits',rate='tRate',noise='tNoise',tone='tTone',widen='tWiden',comp='tComp',mix='tMix')
def cstr(s): return json.dumps(s,ensure_ascii=False)
out=[]
for p in G:
    vals=[]
    for k,v in p.get('k',{}).items(): vals.append((KMAP[k],v))
    for k,v in p.get('kr',{}).items(): vals.append((KRMAP[k],v))
    x=p.get('x',{})
    if 'dir' in x: vals.append(('direction',{'both':0,'down':1,'up':2}[x['dir']]))
    for k,v in x.get('dly',{}).items(): vals.append(({'wet':'dlyWet','spd':'dlySpeed','time':'dlyTime'}[k],v))
    for k,v in p.get('g',{}).items():
        vals.append(('gQuant',{'free':0,'semi':1,'oct':2,'fifth':3}[v]) if k=='q' else (GMAP[k],v))
    for k,v in p.get('t',{}).items():
        if k=='sat': vals.append(('tSat',{'tape':0,'tube':1,'fuzz':2}[v]))
        elif k=='cm': vals.append(('tClipMode',{'soft':0,'hard':1,'fold':2}[v]))
        else: vals.append((TMAP[k],v))
    vals.append(('keyLock',{'oct':1,'fifth':2}[p.get('lock','oct')]))
    mode=0 if p.get('mode')=='random' else 1
    F=lambda v: repr(float(v))+'f'
    pts=', '.join('{%s, %s, %d}'%(F(a[0]),F(a[1]),SH[a[2]] if len(a)>2 else 2) for a in p['p'])
    vs=', '.join('{ "%s", %s }'%(k,F(v)) for k,v in vals)
    out.append('        { "%s", %s, %s, %s, %s, %d, %d,\n          { %s },\n          { %s } },'%(p['c'],cstr(p['ko'][0]),cstr(p['en'][0]),cstr(p['ko'][1]),cstr(p['en'][1]),mode,p['len'],pts,vs))
src='''// 자동 생성: Tools/generate_presets.py (미리보기의 프리셋 정의와 동일)
#include "Presets.h"

namespace PD
{
    const std::vector<Preset>& getPresets()
    {
        static const std::vector<Preset> presets {
%s
        };
        return presets;
    }
}
'''%'\n'.join(out)
open('Source/Presets.cpp','w').write(src)
print(len(G),'presets', sum(1 for p in G if p['c']=='grit'), sum(1 for p in G if p['c']=='safe'), sum(1 for p in G if p['c']=='near'))
