# Makes the chess problems (mate in 1 and in 2, white moves, exactly one right first move) by playing many simple games.
# usage: python3 problemi.py SEED SECONDS > part.txt      needs: pip install chess
import chess,random,sys,time
random.seed(int(sys.argv[1])); end=time.time()+float(sys.argv[2])
V={1:1,2:3,3:3,4:5,5:9,6:0}
def mates1(b):
    out=[]
    for m in b.legal_moves:
        if b.gives_check(m):
            b.push(m)
            if b.is_checkmate(): out.append(m)
            b.pop()
    return out
def mate2(b,limit=2):
    """first moves that force mate in 2 (no mate in 1 here)"""
    good=[]
    for m in list(b.legal_moves):
        b.push(m); ok=not b.is_stalemate() and b.legal_moves.count()<=14 and not b.is_checkmate()
        if ok:
            r=sorted(b.legal_moves,key=lambda x:-b.is_capture(x))
            for x in r:
                b.push(x); f=mates1(b); b.pop()
                if not f: ok=False; break
        b.pop()
        if ok:
            good.append(m)
            if len(good)>1: break
    return good
def pick(b):
    best=None
    for m in b.legal_moves:
        s=random.random()*1.6
        if b.is_capture(m): s+=V.get(b.piece_type_at(m.to_square) or 1,1)
        if m.promotion: s+=7 if m.promotion==5 else -5
        if b.piece_type_at(m.from_square)==6: s-=.8
        me=b.turn; p=b.piece_type_at(m.from_square); b.push(m)
        if b.is_checkmate(): s+=100
        elif b.is_attacked_by(not me,m.to_square) : s-=V[p]*(.9 if not b.is_attacked_by(me,m.to_square) else .5)
        if b.is_check(): s+=.6
        b.pop()
        if best is None or s>best[0]: best=(s,m)
    return best[1]
seen=set()
while time.time()<end:
    b=chess.Board()
    while not b.is_game_over() and b.fullmove_number<70 and time.time()<end:
        n=len(b.piece_map())
        if n<=22 and b.fullmove_number>8 and len(b.pieces(1,b.turn))>0:
            c=b.copy(stack=False) if b.turn else b.mirror(); c.castling_rights=0; c.ep_square=None
            if c.is_valid() and not c.is_check():
                key=c.board_fen()
                m=mates1(c)
                if len(m)==1 and not m[0].promotion and key not in seen:
                    seen.add(key); print(1,key,m[0].uci(),n,c.legal_moves.count(),c.piece_type_at(m[0].from_square),int(c.is_capture(m[0])),flush=True)
                elif not m and n<=16 and len(c.pieces(5,True))+len(c.pieces(4,True))>0 and c.mirror() and True:
                    d=c.copy(stack=False); d.turn=False
                    if d.is_valid() is not None and sum(1 for x in d.legal_moves if d.piece_type_at(x.from_square)==6)<=3:
                        g=mate2(c)
                        if len(g)==1 and not g[0].promotion and key not in seen:
                            seen.add(key); print(2,key,g[0].uci(),n,c.legal_moves.count(),c.piece_type_at(g[0].from_square),int(c.is_capture(g[0])),int(c.gives_check(g[0])),flush=True)
        b.push(pick(b))
