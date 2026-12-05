"""Chapter 24 arithmetic; printed precision is the criterion before evaluation."""
import math,csv,sys
cases=[
('reflection-signed-dB',-20,0,lambda:20*math.log10(.1)),
('insertion-signed-dB',-6.02,2,lambda:20*math.log10(.5)),
('coupling-signed-dB',-40,0,lambda:20*math.log10(.01)),
('tdr-positive-ohm',122.22,2,lambda:100*1.1/.9),
('tdr-negative-ohm',81.82,2,lambda:100*.9/1.1),
('ild-linear-ramp-rms-dB',.577,3,lambda:math.sqrt(1/3)),
('rss-mV',5,0,lambda:math.hypot(3,4)),
('rss-contribution-percent',36,0,lambda:100*9/25),
('eye-ui-ps',222.22,2,lambda:1e12/4.5e9),
('eye-dt-ps',6.944,3,lambda:1e12/(32*4.5e9)),
('eye-bin-MHz',17.578125,6,lambda:32*4.5e9/8192/1e6),
('eye-frame-ns',56.889,3,lambda:8192e9/(32*4.5e9)),
('eye-width-ps',166.67,2,lambda:24/32*1e12/4.5e9)]
w=csv.writer(sys.stdout);w.writerow(['doc_case','printed','independent','absolute_error','round_half_unit_tolerance','verdict'])
for id,prt,n,fn in cases:
 x=fn();limit=.5*10**(-n);w.writerow([id,prt,x,abs(x-prt),limit,'PASS' if abs(x-prt)<=limit else 'FAIL'])
