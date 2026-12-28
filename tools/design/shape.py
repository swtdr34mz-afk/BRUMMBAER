# Eigene Bassform, liegend (Hals nach links). Einheit: 1 = 10 cm grob. Erst nur Silhouette pruefen.
import numpy as np
# Punkte im Uhrzeigersinn; r = Eckenradius
BODY=[(-2.55,.62,.25),(-3.55,2.15,.16),(-2.95,2.42,.14),(-1.1,1.42,1.2),(1.35,1.62,1.0),(3.55,2.30,.16),(3.95,1.75,.2),(3.02,.15,.9),(3.62,-1.75,.18),(2.75,-2.28,.22),(.35,-1.50,1.3),(-1.55,-2.02,.18),(-2.05,-1.72,.2),(-1.62,-.72,.35),(-2.2,-.60,.2)]
CUT1=[(1.55,1.12,.12),(3.12,1.72,.08),(2.52,.62,.16)]           # Durchbruch hinten oben
CUT2=[(-2.25,1.28,.07),(-2.98,1.98,.06),(-1.62,1.22,.08)]        # Horn
def rounded(P,n=14):
    P=[np.array(p[:2]+(p[2],),float) for p in P];out=[];N=len(P)
    for i in range(N):
        a,b,c=P[i-1][:2],P[i][:2],P[(i+1)%N][:2];r=P[i][2]
        u=(a-b)/np.linalg.norm(a-b);v=(c-b)/np.linalg.norm(c-b);th=np.arccos(np.clip(u@v,-1,1))
        d=min(r/np.tan(th/2),.46*np.linalg.norm(a-b),.46*np.linalg.norm(c-b))
        A,C=b+u*d,b+v*d
        for t in np.linspace(0,1,n): out.append(tuple((1-t)**2*A+2*t*(1-t)*b+t*t*C))
    return out
if __name__=='__main__':
    import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as p
    f,a=p.subplots(figsize=(10,6))
    for q,c in((BODY,'#334'),(CUT1,'w'),(CUT2,'w')): a.fill(*zip(*rounded(q)),color=c)
    a.fill([-7,-.9,-.9,-7],[-.36,-.42,.42,.36],color='#a75'); a.set_aspect('equal'); f.savefig('shape.png')
