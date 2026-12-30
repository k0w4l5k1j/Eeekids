# Chooses 48 + 48 of the problems made by problemi.py, checks each one completely, sorts them from easy to hard.
# usage: python3 scegli.py part*.txt > scacchi_problemi.txt
import chess,sys,random
random.seed(701)
V={1:1,2:3,3:3,4:5,5:9,6:0}
def mates1(b):
    o=[]
    for m in b.legal_moves:
        b.push(m)
        if b.is_checkmate(): o.append(m)
        b.pop()
    return o
def wins2(b,m):
    b.push(m)
    try:
        if b.is_game_over(): return False
        for x in list(b.legal_moves):
            b.push(x); f=mates1(b); b.pop()
            if not f: return False
        return True
    finally: b.pop()
rows=[l.split() for f in sys.argv[1:] for l in open(f)]
random.shuffle(rows)
def ok(b):
    for c in (True,False):
        k=[len(b.pieces(t,c)) for t in range(1,7)]
        if k[4]>1 or max(k[1:4])>2: return False
    s=[sum(V[p.piece_type] for p in b.piece_map().values() if p.color==c) for c in (True,False)]
    return s[1]>=6 and s[0]-s[1]<=10
out=[]
for kind in (1,2):
    used={}; got=[]; piece={}
    for r in rows:
        if int(r[0])!=kind: continue
        b=chess.Board(r[1]+' w - - 0 1')
        if not ok(b): continue
        m=chess.Move.from_uci(r[2]); p=int(r[5]); mv=r[2]; to=mv[2:]
        k=chess.square_name(b.king(False))
        if used.get((p,to),0)>=1 or used.get(k,0)>=4 or piece.get(p,0)>=(11 if kind==1 else 14): continue
        if kind==1: good=mates1(b)==[m]
        else: good=not mates1(b) and [x for x in b.legal_moves if wins2(b,x)]==[m]
        if not good: continue
        used[(p,to)]=1; used[k]=used.get(k,0)+1; piece[p]=piece.get(p,0)+1
        n=len(b.piece_map()); cap=b.is_capture(m); chk=b.gives_check(m)
        got.append((n+int(r[4])/5+(0 if cap else 3)+(0 if chk else 8)+random.random()*3,kind,r[1],mv))
        if len(got)==48: break
    got.sort(); out+=got
    print(kind,len(got),piece,file=sys.stderr)
for _,k,f,m in out: print(k,f,m)
