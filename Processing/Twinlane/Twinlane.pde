// Twinlane for Processing. Needs the oscP5 library: Sketch > Import Library > Manage Libraries > oscP5.
// In Twinlane: Windows > Godot, Processing and OSC > Send and take OSC.
// Its picture goes to Twinlane's video editor by itself: + Program, and choose Processing there.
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
  sendPicture(); // the last line of draw(). In a sketch of your own, this line and everything from "The picture" on is all you need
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

// ---- The picture, straight into Twinlane's video editor (+ Program). Copy from here to the end into any sketch.
String pictureName = "Processing"; // what it is called in Twinlane
PictureSender pictureSender;

void sendPicture() {
  if (pictureSender == null) { pictureSender = new PictureSender(); pictureSender.start(); }
  if (pictureSender.full) return; // Twinlane is still busy with the last one
  loadPixels();
  pictureSender.take(pixels, pixelWidth, pixelHeight);
}

class PictureSender extends Thread {
  volatile boolean full = false;
  int[] px = new int[0];
  int w, h;
  PictureSender() { setDaemon(true); }

  synchronized void take(int[] p, int wide, int high) {
    if (px.length != p.length) px = new int[p.length];
    arrayCopy(p, px);
    w = wide; h = high; full = true;
    notify();
  }

  public void run() {
    while (true) {
      try {
        java.net.Socket s = new java.net.Socket();
        s.connect(new java.net.InetSocketAddress("127.0.0.1", 49321), 2000);
        s.setTcpNoDelay(true);
        java.io.OutputStream out = s.getOutputStream();
        byte[] n = pictureName.getBytes("UTF-8");
        java.nio.ByteBuffer b = numbers(12 + n.length);
        b.put("TWINPIC1".getBytes("US-ASCII")).putInt(n.length).put(n);
        out.write(b.array());
        while (true) {
          synchronized (this) {
            while (!full) wait();
            b = b.capacity() == 12 + px.length * 4 ? b : numbers(12 + px.length * 4);
            b.clear();
            b.putInt(w).putInt(h).putInt(0);
            b.asIntBuffer().put(px);
          }
          out.write(b.array());
          if (s.getInputStream().read() < 0) break;
          full = false;
        }
        s.close();
      } catch (Exception e) { } // Twinlane is not there, or its video editor is not open
      try { Thread.sleep(1500); } catch (Exception e) { }
    }
  }
  java.nio.ByteBuffer numbers(int size) { return java.nio.ByteBuffer.allocate(size).order(java.nio.ByteOrder.LITTLE_ENDIAN); }
}
