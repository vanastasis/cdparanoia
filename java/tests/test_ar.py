# SPDX-License-Identifier: GPL-2.0-or-later
"""Synthetic, independently calculated AR v1/v2 and offset window tests."""
import json, pathlib, random, struct, subprocess, sys, tempfile, wave
exe=pathlib.Path(sys.argv[1]).resolve()
rng=random.Random(41)
# Random PCM words, not recorded music.
tracks=[[rng.getrandbits(32) for _ in range(n)] for n in (12000,13000,14000)]
def expected(t,offset):
    lo=2939 if t==0 else 0; hi=len(tracks[t])-(2940 if t==2 else 0)
    flat=sum(tracks,[]);base=sum(map(len,tracks[:t]))
    x=[flat[base+i+offset]*(i+1) for i in range(lo,hi)]
    return {'ar1':f'{sum(x)&0xffffffff:08x}','ar2':f'{sum((p&0xffffffff)+(p>>32) for p in x)&0xffffffff:08x}'}
with tempfile.TemporaryDirectory() as tmp:
    paths=[pathlib.Path(tmp)/f'{n}.wav' for n in range(3)]
    for p,words in zip(paths,tracks):
        with wave.open(str(p),'wb') as w:
            w.setparams((2,2,44100,len(words),'NONE','not compressed'))
            w.writeframes(struct.pack(f'<{len(words)}I',*words))
    for t in range(3):
        for offset in (-667,-6,0,6,667):
            args=[str(exe),str(paths[t]),str(t+1),'3',str(offset),str(paths[t-1]) if t else '-',str(paths[t+1]) if t<2 else '-']
            assert json.loads(subprocess.check_output(args))==expected(t,offset),args
    assert subprocess.run([str(exe),str(paths[1]),'2','3','667','-','-'],capture_output=True).returncode!=0
    paths[0].write_bytes(paths[0].read_bytes()[:-3])
    assert subprocess.run([str(exe),str(paths[0]),'1','3','0','-','-'],capture_output=True).returncode!=0
print('AccurateRip checksum: 15 independent synthetic vectors and malformed input passed')
