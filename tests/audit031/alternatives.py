import numpy as np
# Pure delay: midpoint chord magnitude cos(pi*df*tau), phase-deembedded interpolant.
for df in [100e6,250e6,500e6,1e9]:
    tau=250e-12; f=np.arange(0,21e9,df); mid=(f[:-1]+f[1:])/2
    h=np.exp(-2j*np.pi*f*tau); ref=np.exp(-2j*np.pi*mid*tau)
    lin=(h[:-1]+h[1:])/2
    corr=np.exp(-2j*np.pi*mid*tau)*((h*np.exp(2j*np.pi*f*tau))[:-1]+(h*np.exp(2j*np.pi*f*tau))[1:])/2
    print('delay',df/1e9,'GHz: linear max error',max(abs(lin-ref)), 'deembedded max error',max(abs(corr-ref)))
# Analytic threshold window (0.123,0.876) UI, a pair of linear margins.
for spp in [8,16,32,64,128]:
    p=np.arange(spp+1)/spp; margin=np.minimum(p-.123,.876-p); mask=margin>0
    idx=np.flatnonzero(mask); a=idx[0]; b=idx[-1]
    cross=lambda i,j:p[i]-margin[i]*(p[j]-p[i])/(margin[j]-margin[i])
    width=cross(b,b+1)-cross(a-1,a)
    print('width',spp,'sampled',mask.sum()/spp,'interp',width,'truth',.876-.123)
