"""Twinlane's effects that are written in Faust. This turns them into plain C++ (generated.h), which is what gets built: Faust itself is not
   needed to build Twinlane, and is not in it. Run this after changing one:  python3 make.py   (needs faust 2.70 or later)
   Each: enum name, title, group, what it does, send (it rings on by itself), knobs, code. A knob: name, label, lowest, highest, start, how (lin, log,
   or a list of names), unit. In the code, k_name is the knob. The last knob of the program, Mix, is added by Twinlane."""
import subprocess,re,os,math
H=os.path.dirname(os.path.abspath(__file__))
F=[]
FINE={'Amp','Fuzz','Wah','Vibe','Punch','Bands','Analog'} # in double precision: tone stacks and low filters lose too much in single
def fx(*a): F.append(a)
fx('Amp','Guitar amp','Distortion','valve amp with seven voices. Put a Cab after it',False,[
 ('drive','Drive',0,1,.4,'lin','%'),('voice','Voice',0,6,1,['Tweed','Black','Plexi','Lead','Chime','Bass','Crunch'],''),('bass','Bass',0,1,.5,'lin','%'),('mid','Mid',0,1,.5,'lin','%'),('treble','Treble',0,1,.55,'lin','%'),('presence','Presence',0,1,.4,'lin','%'),('level','Level',-24,12,-3,'lin','dB')],'''
ts = library("tonestacks.lib");
g = 10^(k_drive*1.7 + 0.1);
stack = _ <: ts.bassman(t,m,l), ts.twin(t,m,l), ts.mlead(t,m,l), ts.mesa(t,m,l), ts.ac30(t,m,l), ts.ampeg(t,m,l), ts.crunch(t,m,l) : ba.selectn(7, int(k_voice)) with { t = k_treble; m = k_mid; l = k_bass; };
tube(bias, low, x) = x + bias - 0.3*(an.amp_follower_ar(0.004, 0.09, x) : min(1)) : grid : fi.highpass(1, low) with { grid(v) = ba.if(v > 0, ma.tanh(v), v/(1 - 0.55*v)); }; // the grid clips on one side, the plate bends on the other, and the bias sinks as you dig in
power(x) = ma.tanh(x*(1 + k_drive*2) + 0.12) - ma.tanh(0.12);
amp = fi.highpass(1, 80) : *(g*0.7) : tube(0.18, 30) : *(1.2 + 3*k_drive) : fi.lowpass(1, 6500) : tube(-0.12, 45) : *(1.1) : stack : *(6) : power : fi.high_shelf(k_presence*14 - 5, 3200) : fi.dcblocker : *(ba.db2linear(k_level) * 0.3 * (1.9 - 2.4*k_drive + 1.2*k_drive*k_drive));
process = amp, amp;''')
fx('Fuzz','Fuzz','Distortion','thick sustain, with a scooped or full middle',False,[
 ('sustain','Sustain',0,1,.6,'lin','%'),('tone','Tone',0,1,.5,'lin','%'),('scoop','Scoop',0,1,.5,'lin','%'),('gate','Starve',0,1,0,'lin','%'),('level','Level',-24,12,-6,'lin','dB')],'''
clip(x) = ma.tanh(x*1.4 + 0.05*(x > 0)*x);
stage(g) = fi.highpass(1, 90) : *(g) : clip : fi.lowpass(1, 5200);
starve(x) = x * (an.amp_follower_ar(0.001, 0.05, x) : *(60) : -(k_gate*2.5) : max(1 - min(1, k_gate*40)) : min(1));
tone = _ <: fi.lowpass(1, 480)*(1 - k_tone), fi.highpass(1, 1100)*k_tone, fi.resonbp(700, 0.8, 1)*(1 - k_scoop)*0.7 :> _;
fuzz = starve : stage(10^(k_sustain*2 + 0.3)) : stage(3 + 12*k_sustain) : tone : fi.dcblocker : *(0.75*ba.db2linear(k_level));
process = fuzz, fuzz;''')
fx('Wah','Wah','Filter','a wah pedal: by hand, by how hard you play, or by itself',False,[
 ('mode','Moves by',0,2,1,['Pedal','Touch','Itself'],''),('pedal','Pedal',0,1,.5,'lin','%'),('touch','Sense',0,1,.5,'lin','%'),('rate','Rate',.1,10,1.5,'log','Hz'),('voice','Kind',0,1,0,['Classic','Vowel'],''),('range','Range',.2,1,.8,'lin','%')],'''
size = _,_ :> *(0.5) : an.amp_follower_ar(0.004, 0.18) : *(10^(k_touch*1.8)) : min(1);
pos(a) = select3(int(k_mode), k_pedal, a, 0.5 + 0.5*os.osc(k_rate)) * k_range : si.smooth(ba.tau2pole(0.008));
wah(p) = _ <: pedal(p), vowel(p) : select2(int(k_voice));
pedal(p) = _ <: fi.resonbp(f, 6.5 - 3.5*p, 0.8 + 0.6*p), fi.lowpass(2, f)*0.1 :> _ with { f = 420*2^(2.35*p); };
vowel(p) = _ <: fi.resonbp(300 + 700*p, 9, 1), fi.resonbp(900 + 1700*p, 11, 0.8), fi.resonbp(2600, 9, 0.35) :> *(1.6);
process(l, r) = l : wah(p), (r : wah(p)) with { p = pos(size(l, r)); };'''.replace('process(l, r) = l : wah(p), (r : wah(p))','process(l, r) = (l : wah(p)), (r : wah(p))'))
fx('Octaver','Octaver','Pitch','one and two octaves down and one up, for single notes',False,[
 ('down1','Octave down',0,1,.7,'lin','%'),('down2','Two down',0,1,0,'lin','%'),('up','Octave up',0,1,0,'lin','%'),('dry','Dry',0,1,.8,'lin','%'),('tone','Tone',100,3000,700,'log','Hz')],'''
oct(x) = x*k_dry + (n*flip*k_down1 + n*flip2*k_down2 : fi.lowpass(2, k_tone))*1.6 + (abs(x)*2 : fi.dcblockerat(60) : fi.lowpass(2, 4500))*k_up with {
  n = x : fi.lowpass(2, 900);
  s = n : fi.lowpass(3, 260) : fi.dcblocker;
  sq = (s > (hold*0.25)) - (s < (0 - hold*0.25)) : latch; hold = an.amp_follower_ar(0.002, 0.12, s);
  latch(v) = st ~ _ with { st(p) = ba.if(v > 0, 1, ba.if(v < 0, 0, p)); };
  up1 = (sq > 0.5) & (sq' <= 0.5);
  tog(t) = st ~ _ with { st(p) = ba.if(t, 1 - p, p); };
  f1 = tog(up1); up2 = (f1 > 0.5) & (f1' <= 0.5); f2 = tog(up2);
  flip = (f1*2 - 1) : si.smooth(ba.tau2pole(0.0004)); flip2 = (f2*2 - 1) : si.smooth(ba.tau2pole(0.0006));
};
process = oct, oct;''')
fx('Rotary','Rotary speaker','Movement','turning horn and drum that take time to speed up',False,[
 ('speed','Speed',0,2,1,['Stopped','Slow','Fast'],''),('drive','Drive',0,1,.25,'lin','%'),('balance','Horn, drum',0,1,.5,'lin','%'),('width','Width',0,1,.8,'lin','%'),('ramp','Ramp',.2,6,1.6,'log','s')],'''
turn(slow, fast, t) = select3(int(k_speed), 0, slow, fast) : si.smooth(ba.tau2pole(t*k_ramp/2));
horn = os.phasor(1, turn(0.8, 6.6, 0.5)); drum = os.phasor(1, turn(0.66, 5.7, 1.6));
c(p, o) = cos(2*ma.PI*(p + o));
mic(p, o, dep, am, x) = x : de.fdelay4(2048, 40 + ma.SR*dep*(1 + c(p, o))) : *(1 - am*0.5*(1 - c(p, o)));
in(l, r) = (l + r)*0.5 : *(1 + k_drive*7) : ma.tanh : /(1 + k_drive*2);
process(l, r) = out(0.25*k_width), out(0 - 0.25*k_width) with {
  x = in(l, r); h = x : fi.highpass(2, 800); d = x : fi.lowpass(2, 800);
  out(o) = 2*(mic(horn, o, 0.00038, 0.55, h) : fi.lowpass(1, 6500))*(1 - k_balance)*1.2 + 2*mic(0 - drum, o, 0.0002, 0.35, d)*k_balance*1.1;
};''')
fx('Vibe','Vibe','Movement','the uneven throb of a 1968 phaser and its lamp',False,[
 ('rate','Rate',.1,12,1.4,'log','Hz'),('depth','Depth',0,1,.75,'lin','%'),('mode','Mode',0,1,0,['Chorus','Vibrato'],''),('lamp','Lamp',0,1,.6,'lin','%'),('drive','Drive',0,1,.2,'lin','%')],'''
lfo(o) = 0.5 + 0.5*sin(2*ma.PI*(os.phasor(1, k_rate) + o)) : pow(_, 1 + 2*k_lamp) : si.lag_ud(0.004 + 0.02*k_lamp, 0.01 + 0.05*k_lamp);
ap(f) = fi.tf1(0 - a, 1, 0 - a) with { t = tan(ma.PI*min(f, ma.SR*0.4)/ma.SR); a = (1 - t)/(1 + t); };
chain(m) = ap(90*s) : ap(420*s) : ap(1200*s) : ap(3600*s) with { s = 2^((m - 0.35)*4.2*k_depth); };
vibe(o) = *(1 + k_drive*4) : ma.tanh : /(1 + k_drive) <: _*(1 - int(k_mode)), chain(lfo(o)) :> *(0.62 + 0.3*k_mode);
process = vibe(0), vibe(0.06);''')
fx('Spring','Spring reverb','Space and stereo','the tank of a guitar amp: it drips',True,[
 ('length','Length',.5,6,2.4,'log','s'),('drip','Drip',0,1,.6,'lin','%'),('tone','Tone',1000,8000,3600,'log','Hz'),('dwell','Dwell',0,1,.3,'lin','%'),('dry','Dry',0,1,1,'lin','%')],'''
chirp = seq(i, 24, ap(0.55 + 0.12*k_drip)) with { ap(a) = (+ <: (@(3) : *(0 - a)), _) ~ _ : mem_ap(a); mem_ap(a) = _,_ :> _; };
disp = seq(i, 30, fi.allpassnn(1, (0.62*(0.4 + 0.6*k_drip)*1.2)));
tank(ms, x) = (x + _ : de.fdelay(8192, ms*0.001*ma.SR*(1 + 0.0012*os.osc(0.43 + ms*0.01))) : fi.lowpass(1, k_tone) : fi.highpass(1, 120)) ~ *(0 - g) with { g = 0.001^((ms*0.001)/k_length); };
in = _,_ :> *(0.5) : *(1 + k_dwell*8) : ma.tanh : /(1 + k_dwell*3) : fi.highpass(1, 150) : disp;
process = in <: tank(37.3), tank(41.7), tank(33.1) : mix with { mix(a, b, c) = (a + c)*0.26, (b - c)*0.26; };'''.replace('chirp = seq(i, 24, ap(0.55 + 0.12*k_drip)) with { ap(a) = (+ <: (@(3) : *(0 - a)), _) ~ _ : mem_ap(a); mem_ap(a) = _,_ :> _; };\n',''))
fx('Plate','Plate reverb','Space and stereo','a steel plate: dense and bright at once',True,[
 ('decay','Decay',0,.98,.6,'lin','%'),('damp','Damping',0,1,.3,'lin','%'),('pre','Pre-delay',0,200,10,'lin','ms'),('spread','Diffusion',0,1,.8,'lin','%'),('low','Low cut',20,600,120,'log','Hz'),('dry','Dry',0,1,1,'lin','%')],'''
process = par(i, 2, fi.highpass(1, k_low) : de.delay(48000, int(k_pre*0.001*ma.SR))) : re.dattorro_rev(0, 0.9995 - 0.2*k_damp, 0.75*k_spread, 0.625*k_spread, k_decay, 0.7*k_spread, 0.5*k_spread, 0.0005 + 0.6*k_damp*k_damp) : par(i, 2, *(1.1));''')
fx('Hall','Hall','Space and stereo','concert hall with separate low and mid times',True,[
 ('low','Low time',.5,20,4,'log','s'),('mid','Mid time',.3,16,3,'log','s'),('damp','High damp',1500,20000,6000,'log','Hz'),('pre','Pre-delay',10,100,30,'lin','ms'),('dry','Dry',0,1,1,'lin','%')],'''
process = re.zita_rev1_stereo(k_pre, 200, k_damp, k_low, k_mid, 192000) : par(i, 2, *(1.6));''')
fx('Shimmer','Shimmer','Space and stereo','a reverb that climbs: each pass comes back higher',True,[
 ('size','Size',.2,.97,.8,'lin','%'),('amount','Shimmer',0,1,.5,'lin','%'),('pitch','Pitch',-12,24,12,'steps','st'),('tone','Tone',800,12000,5000,'log','Hz'),('dry','Dry',0,1,1,'lin','%')],'''
up = ef.transpose(4096, 1024, k_pitch) : fi.lowpass(2, k_tone) : fi.highpass(1, 160);
rev = re.dattorro_rev(0, 0.9995, 0.75, 0.625, k_size, 0.7, 0.5, 0.12);
loop(a, b, l, r) = l + (a : up : ma.tanh)*k_amount*0.75, r + (b : up : ma.tanh)*k_amount*0.75 : rev;
process = loop ~ (_,_) : par(i, 2, *(1.1));''')
fx('Tape','Tape','Distortion','tape machine: wow, flutter, soft tops, low bump',False,[
 ('drive','Drive',0,1,.4,'lin','%'),('wow','Wow',0,1,.2,'lin','%'),('flutter','Flutter',0,1,.2,'lin','%'),('speed','Speed',0,2,1,['7.5 ips','15 ips','30 ips'],''),('hiss','Hiss',0,1,0,'lin','%'),('level','Level',-12,12,0,'lin','dB')],'''
move = 240 + 150*k_wow*(os.osc(0.55) + 0.6*os.osc(0.83)) + 9*k_flutter*(os.osc(7.3) + 0.7*os.osc(11.1) + 2*(no.noise : fi.lowpass(2, 14)*6)) : *(ma.SR/48000) : max(4);
sat(x) = ma.tanh(x*g + 0.06)/g2 - ma.tanh(0.06)/g2 with { g = 1 + 5*k_drive; g2 = 1 + 2.6*k_drive; };
top = select3(int(k_speed), 7500, 13000, 19000); bump = select3(int(k_speed), 55, 80, 45);
ch(n) = de.fdelay4(4096, move) : fi.high_shelf(3*k_drive, 4000) : sat : fi.high_shelf(-3*k_drive, 4000) : fi.peak_eq(2.5, bump, bump*0.9) : fi.lowpass(1, top) : +(n*0.012*k_hiss*k_hiss) : *(ba.db2linear(k_level));
n2 = no.multinoise(2); process = ch((n2 : _,!)), ch((n2 : !,_));''')
fx('Gate','Noise gate','Dynamics','closes when you stop playing, so that hum and hiss go',False,[
 ('thresh','Threshold',-80,-10,-50,'lin','dB'),('attack','Attack',.1,20,.8,'log','ms'),('hold','Hold',1,500,60,'log','ms'),('release','Release',5,1000,120,'log','ms'),('shut','When shut',-80,0,-80,'lin','dB')],'''
process(l, r) = l*g, r*g with { size = an.amp_follower_ar(0.0003, 0.012, max(abs(l), abs(r))); g = (left ~ _) > 0.0005 : si.lag_ud(k_attack*0.0003, k_release*0.0003) : max(ba.db2linear(k_shut)*(k_shut > -79)); left(p) = select2(size > ba.db2linear(k_thresh), p*ba.tau2pole(k_hold*0.00013), 1.0); };''')
fx('Punch','Punch','Dynamics','more or less of the hit, more or less of what follows it',False,[
 ('hit','Hit',-1,1,.5,'lin','%'),('body','Body',-1,1,0,'lin','%'),('speed','Speed',.3,3,1,'log',''),('level','Level',-12,12,0,'lin','dB')],'''
process(l, r) = l*g, r*g with {
  x = max(abs(l), abs(r)); db(v) = ba.linear2db(max(v, 0.00003));
  fast = an.amp_follower_ar(0.0006*k_speed, 0.03*k_speed, x) : db; slow = an.amp_follower_ar(0.02*k_speed, 0.03*k_speed, x) : db; long = an.amp_follower_ar(0.0006*k_speed, 0.45*k_speed, x) : db;
  g = ((fast - slow)*k_hit*0.9 : max(-24) : min(15)) + ((long - fast)*k_body*0.55 : max(-24) : min(15)) + k_level : ba.db2linear : si.smooth(ba.tau2pole(0.0007));
};''')
fx('Bands','Multiband','Dynamics','three compressors for the lows, the mids and the highs',False,[
 ('amount','Amount',0,1,.5,'lin','%'),('low','Low',-12,12,0,'lin','dB'),('mid','Mid',-12,12,0,'lin','dB'),('high','High',-12,12,0,'lin','dB'),('split1','Low below',60,500,160,'log','Hz'),('split2','High above',1000,9000,2800,'log','Hz'),('speed','Speed',.2,5,1,'log','')],'''
band(i, up, at, rel, l, r) = l*g, r*g with { g = co.RMS_compression_gain_N_chan(0.78*k_amount, -26 - 14*k_amount + i, at*0.001/k_speed, rel*0.001/k_speed, 8, 0, 1, 2, l, r) : _,! : *(ba.db2linear(up + 9*k_amount)); };
split = fi.crossover3LR4(k_split1, k_split2);
process = split, split : route(6, 6, 1,1, 2,3, 3,5, 4,2, 5,4, 6,6) : band(0, k_low, 18, 180), band(-3, k_mid, 8, 110), band(-6, k_high, 2, 60) :> _,_ : par(i, 2, *(1 - 0.15*k_amount));''')
fx('Flanger','Flanger','Movement','two tapes slipping past each other',False,[
 ('rate','Rate',.02,8,.2,'log','Hz'),('depth','Depth',0,1,.7,'lin','%'),('delay','Delay',0,8,.6,'lin','ms'),('feedback','Feedback',-.97,.97,.5,'lin','%'),('spread','Spread',0,1,.4,'lin','%'),('zero','Through zero',0,1,0,['Off','On'],'')],'''
fl(o, x) = (x : @(int(k_zero*0.0025*ma.SR)))*0.7 + 0.7*wet with { lfo = 0.5 + 0.5*sin(2*ma.PI*(os.phasor(1, k_rate) + o)); d = (k_delay*0.001 + k_depth*0.005*lfo)*ma.SR + 2 : si.smooth(ba.tau2pole(0.01)); wet = (x + _ : de.fdelay4(2048, d)) ~ (*(k_feedback) : fi.dcblocker : ma.tanh); };
process = fl(0), fl(0.25*k_spread);''')
fx('Harmony','Harmonizer','Pitch','two more voices at the distances you choose',False,[
 ('one','Voice 1',-24,24,7,'steps','st'),('two','Voice 2',-24,24,-12,'steps','st'),('fine','Detune',0,30,6,'lin','cents'),('level1','Level 1',0,1,.6,'lin','%'),('level2','Level 2',0,1,0,'lin','%'),('delay','Delay',0,300,0,'lin','ms'),('dry','Dry',0,1,.9,'lin','%')],'''
v(n, c) = de.delay(65536, int(k_delay*0.001*ma.SR)) : ef.transpose(2048, 512, n + c*0.01);
process(l, r) = l*k_dry + a*0.85 + b*0.35, r*k_dry + a*0.35 + b*0.85 with { x = (l + r)*0.5; a = v(k_one, k_fine, x)*k_level1; b = v(k_two, 0 - k_fine, x)*k_level2; };''')
fx('Analog','Analog filter','Filter','six filters of old synths',False,[
 ('cutoff','Cutoff',30,16000,1200,'log','Hz'),('reso','Reso',0,1,.4,'lin','%'),('model','Model',0,5,0,['Ladder','Diode','MS low','MS high','OB low','OB band'],''),('env','Touch',-1,1,0,'lin','%'),('drive','Drive',0,1,.2,'lin','%'),('rate','LFO rate',.05,20,1,'log','Hz'),('lfo','LFO',0,1,0,'lin','%')],'''
size = _,_ :> *(0.5) : an.amp_follower_ar(0.003, 0.14) : *(4) : min(1);
fil(f, x) = x*(1 + 5*k_drive) : ma.tanh : /(1 + 1.5*k_drive) <: ve.moogLadder(nf, 0.7 + 22*k_reso^2), ve.diodeLadder(lf, 0.7 + 14*k_reso^2)*0.3, ve.korg35LPF(lf, 0.7 + 8.6*k_reso^2), ve.korg35HPF(lf, 0.7 + 8.6*k_reso^2), ve.oberheimLPF(lf, 0.6 + 9*k_reso^2), ve.oberheimBPF(lf, 0.6 + 9*k_reso^2) : ba.selectn(6, int(k_model)) : ma.tanh with { fc = min(f, min(18000, ma.SR*0.42)) : max(25); nf = fc/(ma.SR/2); lf = log10(fc/20)/3; };
process(l, r) = fil(f, l), fil(f, r) with { f = k_cutoff*2^(k_env*5*size(l, r) + k_lfo*2.5*os.osc(k_rate)) : si.smooth(ba.tau2pole(0.002)); };''')
fx('Shift','Shifter','Pitch','shifts by hertz: clangs, slow phasing, ring',False,[
 ('shift','Shift',-1,1,.1,'lin','Hz3'),('mode','Mode',0,2,0,['Up','Up, down','Ring'],''),('feedback','Feedback',0,.95,.2,'lin','%'),('delay','Delay',1,500,40,'log','ms')],'''
hz = k_shift*k_shift*k_shift*1000;
one(s, x) = (x + _ : fshift) ~ (de.fdelay(65536, k_delay*0.001*ma.SR) : *(k_feedback) : fi.lowpass(1, 9000) : ma.tanh) with {
  fshift(y) = select2(k_mode > 1.5, rr*co_ - ii*si_*s, y*co_*1.4) with { p = os.phasor(1, abs(hz)); co_ = cos(2*ma.PI*p); si_ = sin(2*ma.PI*p)*(0 - ma.signum(hz)); q = y : hilb; rr = q : _,!; ii = q : !,_; }; };
hilb = _ <: (@(1) : bank(0.6923878, 0.9360654322959, 0.9882295226860, 0.9987488452737)), bank(0.4021921162426, 0.8561710882420, 0.9722909545651, 0.9952884791278) with { bank(a, b, c, d) = f(a) : f(b) : f(c) : f(d); f(a) = fi.tf2(a*a, 0, -1, 0, 0 - a*a); };
process = one(1), one(select2(abs(k_mode - 1) < 0.5, 1, -1));''')

def dsp(name,knobs,code):
    s='import("stdfaust.lib");\n'
    for n,l,lo,hi,d,how,u in knobs: s+='k_%s = hslider("%s", %s, %s, %s, 0.00001);\n'%(n,n,d,lo,hi)
    return s+code.strip()+'\n'
out=['// Made by Faust/make.py from the Faust code in it. Do not edit.','#pragma once','#include <algorithm>','#include <cmath>','#include <cstdint>','#include <cstring>','#ifndef FAUSTFLOAT','#define FAUSTFLOAT float','#endif',
'namespace tl::faust {','struct Meta { void declare (const char*, const char*) {} };',
'// Collects where each knob lives, in the order they are asked for.','struct UI { const char* const* names = nullptr; float** zones = nullptr; int n = 0; void openTabBox (const char*) {} void openHorizontalBox (const char*) {} void openVerticalBox (const char*) {} void closeBox() {} void declare (float*, const char*, const char*) {} void add (const char* l, float* z) { for (int i = 0; i < n; ++i) if (std::strcmp (names[i], l) == 0) zones[i] = z; } void addButton (const char* l, float* z) { add (l, z); } void addCheckButton (const char* l, float* z) { add (l, z); } void addVerticalSlider (const char* l, float* z, float, float, float, float) { add (l, z); } void addHorizontalSlider (const char* l, float* z, float, float, float, float) { add (l, z); } void addNumEntry (const char* l, float* z, float, float, float, float) { add (l, z); } void addHorizontalBargraph (const char*, float*, float, float) {} void addVerticalBargraph (const char*, float*, float, float) {} };',
'struct dsp { virtual ~dsp() = default; virtual void instanceInit (int) = 0; virtual void instanceClear() = 0; virtual void buildUserInterface (UI*) = 0; virtual void compute (int, float**, float**) = 0; };',
'struct Knob { const char *id, *label; float lo, hi, start; int kind; const char* unit; int steps; const char* const* names; }; // kind: 0 even, 1 by octaves, 2 choices',
'struct Effect { const char *title, *group, *about; bool send; int knobs; const Knob* knob; dsp* (*make) (int rate); };','']
table=[]
for (en,title,group,about,send,knobs,code) in F:
    p='/tmp/faust_%s.dsp'%en; open(p,'w').write(dsp(en,knobs,code)); r=subprocess.run(['faust','-lang','cpp','-cn','Fx'+en,'-scn','dsp','-single','-ftz','0','-I','/usr/share/faust',p,'-a','/dev/null','-o','/tmp/faust_%s.h'%en],capture_output=True,text=True)
    if r.returncode: raise SystemExit(en+': '+r.stderr[:1500])
    r=subprocess.run(['faust','-lang','cpp','-cn','Fx'+en,'-scn','dsp','-double' if en in FINE else '-single',p],capture_output=True,text=True)
    if r.returncode: raise SystemExit(en+': '+r.stderr[:1500])
    c=r.stdout; i=c.find('#ifndef  __Fx'); i=0 if i<0 else i; body=re.sub(r'^#include[^\n]*\n','',c,flags=re.M); body=re.sub(r'^#(ifndef|define|endif)[^\n]*(FAUSTFLOAT|__Fx|FAUSTCLASS|__cplusplus)?[^\n]*\n','',body,flags=re.M); body=re.sub(r'^#(if|else|elif|undef)[^\n]*\n','',body,flags=re.M)
    for bad in ('virtual Fx%s* clone()'%en,): pass
    out+=['// ---------------- '+title,body.strip().replace('RESTRICT','').replace('FAUSTFLOAT** inputs, FAUSTFLOAT** outputs','float** inputs, float** outputs'),'']
    ks=[]
    for n,l,lo,hi,d,how,u in knobs:
        names='nullptr'; steps=0; kind=0
        if isinstance(how,list): out.append('static const char* const n%s_%s[] { %s };'%(en,n,', '.join('"%s"'%x for x in how))); names='n%s_%s'%(en,n); steps=len(how); kind=2
        elif how=='log': kind=1
        elif how=='steps': steps=int(hi-lo)+1; kind=2
        ks.append('{ "%s", "%s", %sf, %sf, %sf, %d, "%s", %d, %s }'%(n,l,float(lo),float(hi),float(d),kind,u,steps,names))
    out.append('static const Knob k%s[] { %s };'%(en,', '.join(ks))); out.append('')
    table.append('{ "%s", "%s", "%s", %s, %d, k%s, [] (int r) -> dsp* { auto* d = new Fx%s(); d->init (r); return d; } }'%(title,group,about,'true' if send else 'false',len(knobs),en,en))
out+=['static const Effect effects[] {','    '+',\n    '.join(table),'};','} // namespace tl::faust','']
open(H+'/generated.h','w').write('\n'.join(out)); print(len(F),'effects,',os.path.getsize(H+'/generated.h')//1024,'KB'); print(', '.join('fx'+f[0] for f in F))
