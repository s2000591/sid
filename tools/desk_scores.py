"""One key, then an original 12-bar study. Run after compiling tools/trio.cpp."""
import subprocess
from pathlib import Path
for idx,(name,bpm,roots,melody) in enumerate([
    ('Lyhty',118,[50,50,46,48,50,53,55,48,46,53,48,50],
      [[],[],[69,65,62],[67,74],[76,77,74],[72,69],[70,74,79],[76,72],[69,65,70],[72,76,77],[79,76,67],[74]]),
    ('Siru',142,[52,52,55,50,52,57,59,55,57,52,59,52],
      [[],[],[74,70,67],[65,69],[71,79,76],[72,76,81],[78,74],[70,74,79],[81,72],[71,67,76],[78,74,71],[76]]),
    ('Vuoksi',92,[48,48,43,50,45,48,52,50,43,50,48,48],
      [[],[],[71,74],[76,78,69],[73,76],[79,76,74],[71,68,76],[78,81],[79,74,71],[69,76,78],[76,74],[72]])]):
    rows=[f'{idx+4} {bpm} 48']
    def note(at,duration,ch,key):
        rows.append(f'{at} {duration} {ch} {key}')
    note(0,7.95,1,roots[0])
    for bar in range(2,12):
        at=4*bar
        key=roots[bar]
        note(at,3.94,1,key)
        for t in ([0,1.5,2.5] if idx==1 else [0,2]):
            note(at+t,.64 if idx==1 else 1.65,2,key-12+(7 if t==2.5 else 0))
        phrase=melody[bar]
        lengths={1:[4],2:[2.5,1.5],3:[.75,.5,2.75] if bar%2 else [1.5,1,.5]}[len(phrase)]
        for pitch,length in zip(phrase,lengths):
            note(at,length-.05,3,pitch)
            at+=length
    with Path(name+'.f32').open('wb') as out:
        subprocess.run(['./trio'],input=('\n'.join(rows)+'\n').encode(),stdout=out,check=True)
