// Twinlane for Processing. Needs the oscP5 library: Sketch > Import Library > Manage Libraries > oscP5.
// In Twinlane: Windows > Godot, Processing and OSC > Send and take OSC.
// Every note of a channel makes its circle jump. A mouse click fires the event "hit" in Twinlane, for ChucK, Pure Data, Csound or SuperCollider code.
import oscP5.*;
import netP5.*;

OscP5 osc;
NetAddress twinlane = new NetAddress("127.0.0.1", 49319);
float[] jump = new float[33];   // by channel, from 1
float[] level = new float[33];
String[] name = new String[33];
int beat = 1;
float bpm = 120, seconds = 0;
boolean playing = false;

void setup() {
  size(960, 540);
  osc = new OscP5(this, 49318);
}

void draw() {
  background(beat == 1 && playing ? 28 : 16);
  textAlign(CENTER);
  int n = 0;
  for (int c = 1; c <= 32; c++) if (name[c] != null) n = c;
  for (int c = 1; c <= n; c++) {
    float x = width * (c - 0.5) / n, r = min(60, width / (n + 1.0) / 2);
    jump[c] *= 0.88;
    noStroke();
    fill(90 + 165 * jump[c], 120, 255 - 120 * jump[c]);
    circle(x, height / 2 - 160 * jump[c], r * (1 + 3 * level[c]));
    fill(200);
    text(name[c] == null ? "" + c : name[c], x, height - 40);
  }
  text(nf(seconds, 1, 1) + " s   " + nf(bpm, 1, 1) + " BPM   beat " + beat, width / 2, 30);
}

void mousePressed() {
  OscMessage m = new OscMessage("/twinlane/fire/hit");
  m.add(1.0);
  osc.send(m, twinlane);
}

void oscEvent(OscMessage m) {
  String[] p = split(m.addrPattern(), '/'); // "", twinlane, channel, 3, note
  if (p.length == 5 && p[2].equals("channel")) {
    int c = constrain(int(p[3]), 1, 32);
    if (p[4].equals("note")) jump[c] = m.get(1).floatValue();
    else if (p[4].equals("level")) level[c] = m.get(0).floatValue();
    else if (p[4].equals("name")) name[c] = m.get(0).stringValue();
  } else if (p.length == 3) {
    if (p[2].equals("beat")) beat = m.get(0).intValue();
    else if (p[2].equals("bpm")) bpm = m.get(0).floatValue();
    else if (p[2].equals("seconds")) seconds = m.get(0).floatValue();
    else if (p[2].equals("playing")) playing = m.get(0).intValue() != 0;
  }
}
