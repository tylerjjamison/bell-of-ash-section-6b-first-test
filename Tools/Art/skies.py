# The far view of each world, cut from its picture. Usage: skies.py <art folder> <out folder>
import cv2,os,sys
art,out=sys.argv[1:3];os.makedirs(out,exist_ok=True)
for n,w,x0,y0,x1,y1,k in(('sky2',2,112,0,1180,492,1920),('sky5',5,150,0,1180,398,1800),('sky6',6,0,0,1344,505,2048),('apse',1,700,335,905,520,512),('clouds',1,690,0,800,118,512)):
    p=f'{art}/up/world{w}.png';s=2 if os.path.exists(p) else 1;a=cv2.imread(p if s>1 else f'{art}/pics/world{w}.png')[y0*s:y1*s,x0*s:x1*s];h=round(k*a.shape[0]/a.shape[1]);cv2.imwrite(f'{out}/{n}.webp',cv2.resize(a,(k,h),interpolation=cv2.INTER_AREA if a.shape[1]>k else cv2.INTER_CUBIC),[cv2.IMWRITE_WEBP_QUALITY,76]);print(n,k,h,os.path.getsize(f'{out}/{n}.webp')//1024)
