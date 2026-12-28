import numpy as np, cv2
r=np.random.default_rng(5); N=2048; im=np.zeros((N,N,3),np.uint8)
xs=np.cumsum(r.integers(90,190,18)); ys=np.cumsum(r.integers(80,170,20))
for q,v in((xs,1),(ys,0)):
    for i,p in enumerate(q):
        big=i%4==1; w=20 if big else 8
        a,b=((int(p),0),(int(p),N)) if v else ((0,int(p)),(N,int(p)))
        cv2.line(im,a,b,(10,34,70) if big else (8,18,34),w)
        for _ in range(420 if big else 130):
            t=int(r.integers(0,N)); o=int(r.integers(-w//2,w//2+1)); c=(int(p)+o,t) if v else (t,int(p)+o)
            cv2.circle(im,c,int(r.integers(1,4)),[(40,130,255),(60,170,255),(30,40,255),(255,240,225)][r.integers(0,4)],-1)
for _ in range(90): # Reklamen
    c=(int(r.integers(0,N)),int(r.integers(0,N))); s=int(r.integers(8,30)); cv2.rectangle(im,c,(c[0]+s,c[1]+int(s*r.uniform(.4,2))),[(230,200,20),(200,40,230),(30,90,255),(240,220,60)][r.integers(0,4)],-1)
g=cv2.resize(cv2.GaussianBlur(cv2.resize(im,(512,512),interpolation=cv2.INTER_AREA),(0,0),9),(N,N)); cv2.imwrite('city.png',cv2.addWeighted(im,1,g,1.3,0))
