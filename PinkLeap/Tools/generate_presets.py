# Generates PinkLeap/Source/Presets.cpp from the 3.0 preview's preset list (PR array).
# Usage: python3 Tools/generate_presets.py path/to/preview/index.html Source/Presets.cpp
import json, re, sys

src = open(sys.argv[1], encoding='utf-8').read()
out = sys.argv[2]

kn = src[src.index('const KN=['):]
kn = kn[:kn.index('];')]
KN = {m[0]: float(m[1]) for m in re.findall(r'\["([A-Za-z0-9]+)","[^"]*",-?[\d.]+,-?[\d.]+,(-?[\d.]+)', kn)}
SDEF = json.loads(re.sub(r'(\w+):', r'"\1":', re.search(r'const SDEF=(\{[^}]*\})', src).group(1)))

pr = src[src.index('const PR=[') + len('const PR=['):]
pr = pr[:pr.index(']];') + 1]
rows = []
for line in pr.strip().splitlines():
    line = line.strip().rstrip(',')
    if not line.startswith('['): continue
    line = re.sub(r'J\("([^"]*)"\)', r'{"J":"\1"}', line)
    line = re.sub(r'C\("([^"]*)",(\d)\)', r'{"C":"\1","s":\2}', line)
    line = re.sub(r'([{,])(_?\w+):', r'\1"\2":', line)
    rows.append(json.loads(line))
assert len(rows) == 100, len(rows)

CATS = ['jump', 'grit', 'grain', 'gchop', 'dchop', 'punch', 'hyper', 'lofi', 'vocal', 'glitch']
KNOB_MAP = {'dAmt': 'dAmount', 'rAmt': 'rAmount', 'tClipA': 'tClip', 'grMix': 'gMix', 'grSize': 'gSize', 'grDens': 'gDens',
            'grSpread': 'gSpread', 'grRev': 'gRev', 'grScat': 'gScat', 'grWidth': 'gWidth', 'grEnv': 'gEnv', 'grHum': 'gHum',
            'grFb': 'gFb', 'grDMix': 'gDMix'}
SEG_MAP = {'tSat': 'tSat', 'tClip': 'tClipMode', 'grScale': 'gQuant', 'grSpeed': 'gSpeed', 'grDly': 'gDly', 'fxA': 'fxAType',
           'fxB': 'fxBType', 'cStyle': 'cStyle', 'cChoke': 'cChoke', 'cMode': 'cMode', 'cRate': 'cRate', 'cCells': 'cCells',
           'pClip': 'pClip', 'pBand': 'pBand', 'mode': 'mode', 'keyLock': 'keyLock', 'dir': 'direction'}
STAGES = {
    'pitch': ['dAmt', 'dGlide', 'dMix', 'rAmt', 'rSmooth', 'chaos', 'spike', 'transpose', 'mode', 'keyLock', 'dir', 'rRate'],
    'grit': ['tDrive', 'tDens', 'tClipA', 'tBits', 'tRate', 'tNoise', 'tTone', 'tWiden', 'tComp', 'tMix', 'tSat', 'tClip'],
    'grain': ['grMix', 'grSize', 'grDens', 'grSpread', 'grRev', 'grScat', 'grWidth', 'grEnv', 'grHum', 'grFb', 'grDMix',
              'grPitch', 'grScale', 'grSpeed', 'grDly'],
    'fx': ['fxAAmt', 'fxAMix', 'fxBAmt', 'fxBMix', 'mComp', 'mLow', 'mHigh', 'fxA', 'fxB'],
    'chop': ['cA', 'cD', 'cS', 'cR', 'cLo', 'cHi', 'cQ', 'cMix', 'cFade', 'cStyle', 'cChoke', 'cMode', 'cRate', 'cCells'],
    'punch': ['pTrans', 'pAtt', 'pBody', 'pBTime', 'pSens', 'pDrive', 'pMix', 'pLo', 'pMid', 'pHi', 'pClip', 'pBand'],
    'dly': ['dlyWet', 'dlySpeed', 'dlyTime', 'xover', 'loVol', 'loShape', 'loRamt', 'loRspd', 'hiVol', 'hiShape', 'hiRamt', 'hiRspd'],
}
ON_ID = {'chop': 'onChop', 'grit': 'onGrit', 'grain': 'onGrain', 'fx': 'onFx', 'punch': 'onPunch', 'dly': 'onDly'}
RRATE_HZ = [8.0, 4.0, 2.0, 1.0]          # 1/16 .. 1/2 at 120 BPM
GRPITCH = [12, 12, -12, 7, 0]             # seg index → semitones (index 0 is "0")
GRPITCH[0] = 0

def cstr(s): return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'
def num(v):
    v = float(v)
    return (repr(round(v, 4)) + 'f').replace('.0f', '.0f')

def points(spec):
    if 'J' in spec:
        v = [float(x) for x in spec['J'].split()]
        n = len(v); o = []
        for i, y in enumerate(v):
            if not o or o[-1][1] != y: o.append([i / n * 4.0, y, 2])
        o.append([4.0, v[0], 2])
        return o
    o = []
    for p in spec['C'].split():
        a, b = p.split(':')
        o.append([float(a) * 4.0, float(b), spec['s']])
    return o

lines = ['// 자동 생성: Tools/generate_presets.py (3.0 미리보기의 프리셋 정의와 동일)', '#include "Presets.h"', '', 'namespace PD', '{',
         '    const std::vector<Preset>& getPresets()', '    {', '        static const std::vector<Preset> presets {']
for r in rows:
    cat, ko, en, dko, den, on, vals, curve = r[:8]
    S = dict(SDEF); S.update(r[8] if len(r) > 8 else {})
    V = dict(KN)
    pattern, over = None, {}
    for k, v in vals.items():
        if k == '_c': pattern, over = v[0], v[1]
        elif k in KN: V[k] = v
        elif k in SDEF: S[k] = v
        else: raise SystemExit('unknown key ' + k)
    enabled = ['pitch'] + [k for k in on if on[k]]
    out_vals = []
    for st in enabled:
        if st in ON_ID: out_vals.append((ON_ID[st], 1))
        for key in STAGES[st]:
            if key in KN:
                out_vals.append((KNOB_MAP.get(key, key), V[key]))
            elif key == 'rRate':
                out_vals.append(('rSpeed', RRATE_HZ[S['rRate']]))
            elif key == 'grPitch':
                gp = S['grPitch']
                if gp == 4: out_vals += [('gPitch', 0), ('gSpread', max(12, V['grSpread'])), ('gQuant', 2)]
                else: out_vals.append(('gPitch', GRPITCH[gp]))
            else:
                out_vals.append((SEG_MAP[key], S[key]))
    # de-duplicate (last wins)
    seen = {}
    for k, v in out_vals: seen[k] = v
    mode = S['mode']
    pts = points(curve)
    lines.append('        { %s, %s, %s, %s, %s, %d, 1,' % (cstr(CATS[cat]), cstr(ko), cstr(en), cstr(dko), cstr(den), mode))
    lines.append('          { ' + ', '.join('{%s, %s, %d}' % (num(x), num(y), s) for x, y, s in pts) + ' },')
    lines.append('          { ' + ', '.join('{ "%s", %s }' % (k, num(v)) for k, v in seen.items()) + ' },')
    if pattern:
        ov = ', '.join('{ "%s", %s }' % (k, num(v)) for k, v in over.items())
        lines.append('          %s, { %s } },' % (cstr(pattern), ov))
    else:
        lines.append('          nullptr, {} },')
lines += ['        };', '        return presets;', '    }', '}', '']
open(out, 'w', encoding='utf-8').write('\n'.join(lines))
print('wrote', len(rows), 'presets')
