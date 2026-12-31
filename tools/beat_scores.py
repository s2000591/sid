"""Original 16-bar studies. Compile tools/trio.cpp as ./trio first."""
import subprocess
from pathlib import Path

def write(name, events, *args):
    with Path(name+'.f32').open('wb') as out:
        subprocess.run(['./trio', *args], input=('\n'.join(events)+'\n').encode(), stdout=out, check=True)

# MIDI notes grouped as bass root and held chord. One SID, three channels.
harmony = {'e':(40,59,62,67), 'd':(38,57,62,66), 'c':(36,55,59,64),
           'a':(45,57,60,64), 'b':(35,54,59,63), 'g':(43,55,59,62),
           'f':(42,57,61,64), 'A':(45,57,61,64), 'h':(35,54,59,62)}
for name, preset, bpm, changes, tune in [
    ('Katkos',0,132,'ecadgecbecdgacbe',[
        [],[],[72,76,81],[78,76,74,69],[71,74,79],[76,71,67,64],[67,72,76],[75,78,71],
        [76,79,83,81],[79,76,72],[74,69,66,74],[79,78,74],[72,69,76,81],[79,76,71],[75,78,81,75],[76]]),
    ('Kaarre',3,116,'hfAedgfAhfdgAehh',[
        [71,74,78],[76,73,69],[69,73,76,81],[79,76,71],[69,74,78],[79,74,71,67],[69,73,76],[81,76,73],
        [74,78,83],[81,76,73,69],[74,69,66],[67,71,74,79],[76,81,73],[71,76,79,76],[78,74,69],[71]])]:
    events=[f'{preset} {bpm} 64']
    def note(s,d,ch,n):
        events.append(f'{s/4:.5f} {d/4:.5f} {ch} {n}')
    for bar,sym in enumerate(changes):
        root,*keys=harmony[sym]
        at=bar*16
        for key in keys: note(at,15.92,1,key)
        for t,d,b in ([(0,5,0),(6,2,12),(8,5,0),(14,1.8,7)] if bar<15 else [(0,15,0)]):
            note(at+t,d,2,root+b)
        notes=tune[bar]
        for j,k in enumerate(notes):
            dur={1:[15],3:[4,3,8],4:[4,2,4,5]}[len(notes)][j]
            note(at,dur-.12,3,k)
            at+=dur
    if preset==0:
        write('KatkosA',events,'clean')
        write('KatkosB',events,'1','dry')
        write('KatkosC',events,'1')
    else:
        write(name,events,'2')
# Five drum voices via MIDI 10, with a blank grid.
events=['0 120 32']
for bar in range(8):
    for kit,steps in [(36,[0,6,10]),(38,[4,12]),(42,[2,6,10,14]),(46,[15]),(45,[7,9,11])][:min(5,bar+1)]:
        for i in steps:events.append(f'{4*bar+i/4} 0.1 10 {kit}')
write('Rumpupoyta',events,'kit')
