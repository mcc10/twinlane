// Made by Faust/make.py from the Faust code in it. Do not edit.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#ifndef FAUSTFLOAT
#define FAUSTFLOAT float
#endif
namespace tl::faust {
struct Meta { void declare (const char*, const char*) {} };
// Collects where each knob lives, in the order they are asked for.
struct UI { const char* const* names = nullptr; float** zones = nullptr; int n = 0; void openTabBox (const char*) {} void openHorizontalBox (const char*) {} void openVerticalBox (const char*) {} void closeBox() {} void declare (float*, const char*, const char*) {} void add (const char* l, float* z) { for (int i = 0; i < n; ++i) if (std::strcmp (names[i], l) == 0) zones[i] = z; } void addButton (const char* l, float* z) { add (l, z); } void addCheckButton (const char* l, float* z) { add (l, z); } void addVerticalSlider (const char* l, float* z, float, float, float, float) { add (l, z); } void addHorizontalSlider (const char* l, float* z, float, float, float, float) { add (l, z); } void addNumEntry (const char* l, float* z, float, float, float, float) { add (l, z); } void addHorizontalBargraph (const char*, float*, float, float) {} void addVerticalBargraph (const char*, float*, float, float) {} };
struct dsp { virtual ~dsp() = default; virtual void instanceInit (int) = 0; virtual void instanceClear() = 0; virtual void buildUserInterface (UI*) = 0; virtual void compute (int, float**, float**) = 0; };
struct Knob { const char *id, *label; float lo, hi, start; int kind; const char* unit; int steps; const char* const* names; }; // kind: 0 even, 1 by octaves, 2 choices
struct Effect { const char *title, *group, *about; bool send; int knobs; const Knob* knob; dsp* (*make) (int rate); };

// ---------------- Guitar amp
/* ------------------------------------------------------------
name: "faust_Amp"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxAmp -es 1 -mcd 16 -mdd 1024 -mdy 33 -double -ftz 0
------------------------------------------------------------ */



/* link with : "" */




static double FxAmp_faustpower2_f(double value) {
	return value * value;
}
static double FxAmp_faustpower3_f(double value) {
	return value * value * value;
}

class FxAmp : public dsp {
	
 private:
	
	int fSampleRate;
	double fConst2;
	double fConst3;
	double fConst4;
	double fConst5;
	double fConst6;
	double fConst7;
	FAUSTFLOAT fHslider0;
	FAUSTFLOAT fHslider1;
	FAUSTFLOAT fHslider2;
	double fConst8;
	double fConst9;
	double fConst10;
	double fVec0[2];
	double fConst11;
	double fConst12;
	double fConst13;
	double fRec9[2];
	FAUSTFLOAT fHslider3;
	double fConst14;
	double fConst15;
	double fRec8[2];
	double fVec1[2];
	double fConst16;
	double fConst17;
	double fConst18;
	double fRec7[2];
	double fVec2[2];
	double fConst20;
	double fConst21;
	double fRec6[2];
	double fRec5[2];
	double fVec3[2];
	double fConst22;
	double fConst23;
	double fConst24;
	double fRec4[2];
	double fRec3[4];
	FAUSTFLOAT fHslider4;
	double fConst25;
	double fRec10[4];
	double fRec11[4];
	double fRec12[4];
	double fRec13[4];
	double fRec14[4];
	double fRec15[4];
	double fVec4[2];
	double fConst26;
	double fConst27;
	double fRec2[2];
	double fRec1[3];
	FAUSTFLOAT fHslider5;
	double fRec17[2];
	double fRec16[3];
	double fVec5[2];
	double fRec0[2];
	FAUSTFLOAT fHslider6;
	double fVec6[2];
	double fRec27[2];
	double fRec26[2];
	double fVec7[2];
	double fRec25[2];
	double fVec8[2];
	double fRec24[2];
	double fRec23[2];
	double fVec9[2];
	double fRec22[2];
	double fRec21[4];
	double fRec28[4];
	double fRec29[4];
	double fRec30[4];
	double fRec31[4];
	double fRec32[4];
	double fRec33[4];
	double fVec10[2];
	double fRec20[2];
	double fRec19[3];
	double fRec35[2];
	double fRec34[3];
	double fVec11[2];
	double fRec18[2];
	
 public:
	FxAmp() {}

	void metadata(Meta* m) { 
		m->declare("analyzers.lib/amp_follower_ar:author", "Jonatan Liljedahl, revised by Romain Michon");
		m->declare("analyzers.lib/name", "Faust Analyzer Library");
		m->declare("analyzers.lib/version", "1.2.0");
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/tabulateNd", "Copyright (C) 2023 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/version", "1.12.0");
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxAmp -es 1 -mcd 16 -mdd 1024 -mdy 33 -double -ftz 0");
		m->declare("filename", "faust_Amp.dsp");
		m->declare("filters.lib/dcblocker:author", "Julius O. Smith III");
		m->declare("filters.lib/dcblocker:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/dcblocker:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/filterbank:author", "Julius O. Smith III");
		m->declare("filters.lib/filterbank:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/filterbank:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/fir:author", "Julius O. Smith III");
		m->declare("filters.lib/fir:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/fir:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/highpass:author", "Julius O. Smith III");
		m->declare("filters.lib/highpass:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/highshelf:author", "Julius O. Smith III");
		m->declare("filters.lib/highshelf:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/highshelf:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/iir:author", "Julius O. Smith III");
		m->declare("filters.lib/iir:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/iir:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/lowpass0_highpass1", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass0_highpass1:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/name", "Faust Filters Library");
		m->declare("filters.lib/pole:author", "Julius O. Smith III");
		m->declare("filters.lib/pole:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/pole:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf1:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf1s:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1s:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1s:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf2:author", "Julius O. Smith III");
		m->declare("filters.lib/tf2:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf2:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf2s:author", "Julius O. Smith III");
		m->declare("filters.lib/tf2s:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf2s:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/version", "1.3.0");
		m->declare("filters.lib/zero:author", "Julius O. Smith III");
		m->declare("filters.lib/zero:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/zero:license", "MIT-style STK-4.3 license");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("name", "faust_Amp");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
		m->declare("signals.lib/name", "Faust Signal Routing Library");
		m->declare("signals.lib/onePoleSwitching:author", "Jonatan Liljedahl, revised by Dario Sanfilippo");
		m->declare("signals.lib/onePoleSwitching:licence", "STK-4.3");
		m->declare("signals.lib/version", "1.5.0");
		m->declare("tonestacks.lib/author", "Guitarix project (<http://guitarix.sourceforge.net/>)");
		m->declare("tonestacks.lib/copyright", "Guitarix project");
		m->declare("tonestacks.lib/license", "LGPL");
		m->declare("tonestacks.lib/name", "Faust Tonestack Emulation Library");
		m->declare("tonestacks.lib/version", "1.28.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		double fConst0 = std::min<double>(1.92e+05, std::max<double>(1.0, double(fSampleRate)));
		double fConst1 = std::tan(10053.096491487338 / fConst0);
		fConst2 = 1.0 / FxAmp_faustpower2_f(fConst1);
		fConst3 = 2.0 * (1.0 - fConst2);
		fConst4 = 1.0 / fConst1;
		fConst5 = (fConst4 + -1.0000000000000004) / fConst1 + 1.0;
		fConst6 = 1.0 / ((fConst4 + 1.0000000000000004) / fConst1 + 1.0);
		fConst7 = tanh(0.12);
		fConst8 = 2.0 * fConst0;
		fConst9 = FxAmp_faustpower2_f(fConst8);
		fConst10 = FxAmp_faustpower3_f(fConst8);
		fConst11 = 1.0 / std::tan(251.32741228718345 / fConst0);
		fConst12 = 1.0 - fConst11;
		fConst13 = 1.0 / (fConst11 + 1.0);
		fConst14 = std::exp(-(11.11111111111111 / fConst0));
		fConst15 = std::exp(-(2.5e+02 / fConst0));
		fConst16 = 1.0 / std::tan(94.24777960769379 / fConst0);
		fConst17 = 1.0 - fConst16;
		fConst18 = 1.0 / (fConst16 + 1.0);
		double fConst19 = 1.0 / std::tan(20420.352248333656 / fConst0);
		fConst20 = 1.0 - fConst19;
		fConst21 = 1.0 / (fConst19 + 1.0);
		fConst22 = 1.0 / std::tan(141.3716694115407 / fConst0);
		fConst23 = 1.0 - fConst22;
		fConst24 = 1.0 / (fConst22 + 1.0);
		fConst25 = 3.0 * fConst10;
		fConst26 = 1.0 - fConst4;
		fConst27 = 1.0 / (fConst4 + 1.0);
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(1.0);
		fHslider1 = FAUSTFLOAT(0.5);
		fHslider2 = FAUSTFLOAT(0.5);
		fHslider3 = FAUSTFLOAT(0.4);
		fHslider4 = FAUSTFLOAT(0.55);
		fHslider5 = FAUSTFLOAT(0.4);
		fHslider6 = FAUSTFLOAT(-3.0);
	}
	
	virtual void instanceClear() {
		for (int l0 = 0; l0 < 2; l0 = l0 + 1) {
			fVec0[l0] = 0.0;
		}
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			fRec9[l1] = 0.0;
		}
		for (int l2 = 0; l2 < 2; l2 = l2 + 1) {
			fRec8[l2] = 0.0;
		}
		for (int l3 = 0; l3 < 2; l3 = l3 + 1) {
			fVec1[l3] = 0.0;
		}
		for (int l4 = 0; l4 < 2; l4 = l4 + 1) {
			fRec7[l4] = 0.0;
		}
		for (int l5 = 0; l5 < 2; l5 = l5 + 1) {
			fVec2[l5] = 0.0;
		}
		for (int l6 = 0; l6 < 2; l6 = l6 + 1) {
			fRec6[l6] = 0.0;
		}
		for (int l7 = 0; l7 < 2; l7 = l7 + 1) {
			fRec5[l7] = 0.0;
		}
		for (int l8 = 0; l8 < 2; l8 = l8 + 1) {
			fVec3[l8] = 0.0;
		}
		for (int l9 = 0; l9 < 2; l9 = l9 + 1) {
			fRec4[l9] = 0.0;
		}
		for (int l10 = 0; l10 < 4; l10 = l10 + 1) {
			fRec3[l10] = 0.0;
		}
		for (int l11 = 0; l11 < 4; l11 = l11 + 1) {
			fRec10[l11] = 0.0;
		}
		for (int l12 = 0; l12 < 4; l12 = l12 + 1) {
			fRec11[l12] = 0.0;
		}
		for (int l13 = 0; l13 < 4; l13 = l13 + 1) {
			fRec12[l13] = 0.0;
		}
		for (int l14 = 0; l14 < 4; l14 = l14 + 1) {
			fRec13[l14] = 0.0;
		}
		for (int l15 = 0; l15 < 4; l15 = l15 + 1) {
			fRec14[l15] = 0.0;
		}
		for (int l16 = 0; l16 < 4; l16 = l16 + 1) {
			fRec15[l16] = 0.0;
		}
		for (int l17 = 0; l17 < 2; l17 = l17 + 1) {
			fVec4[l17] = 0.0;
		}
		for (int l18 = 0; l18 < 2; l18 = l18 + 1) {
			fRec2[l18] = 0.0;
		}
		for (int l19 = 0; l19 < 3; l19 = l19 + 1) {
			fRec1[l19] = 0.0;
		}
		for (int l20 = 0; l20 < 2; l20 = l20 + 1) {
			fRec17[l20] = 0.0;
		}
		for (int l21 = 0; l21 < 3; l21 = l21 + 1) {
			fRec16[l21] = 0.0;
		}
		for (int l22 = 0; l22 < 2; l22 = l22 + 1) {
			fVec5[l22] = 0.0;
		}
		for (int l23 = 0; l23 < 2; l23 = l23 + 1) {
			fRec0[l23] = 0.0;
		}
		for (int l24 = 0; l24 < 2; l24 = l24 + 1) {
			fVec6[l24] = 0.0;
		}
		for (int l25 = 0; l25 < 2; l25 = l25 + 1) {
			fRec27[l25] = 0.0;
		}
		for (int l26 = 0; l26 < 2; l26 = l26 + 1) {
			fRec26[l26] = 0.0;
		}
		for (int l27 = 0; l27 < 2; l27 = l27 + 1) {
			fVec7[l27] = 0.0;
		}
		for (int l28 = 0; l28 < 2; l28 = l28 + 1) {
			fRec25[l28] = 0.0;
		}
		for (int l29 = 0; l29 < 2; l29 = l29 + 1) {
			fVec8[l29] = 0.0;
		}
		for (int l30 = 0; l30 < 2; l30 = l30 + 1) {
			fRec24[l30] = 0.0;
		}
		for (int l31 = 0; l31 < 2; l31 = l31 + 1) {
			fRec23[l31] = 0.0;
		}
		for (int l32 = 0; l32 < 2; l32 = l32 + 1) {
			fVec9[l32] = 0.0;
		}
		for (int l33 = 0; l33 < 2; l33 = l33 + 1) {
			fRec22[l33] = 0.0;
		}
		for (int l34 = 0; l34 < 4; l34 = l34 + 1) {
			fRec21[l34] = 0.0;
		}
		for (int l35 = 0; l35 < 4; l35 = l35 + 1) {
			fRec28[l35] = 0.0;
		}
		for (int l36 = 0; l36 < 4; l36 = l36 + 1) {
			fRec29[l36] = 0.0;
		}
		for (int l37 = 0; l37 < 4; l37 = l37 + 1) {
			fRec30[l37] = 0.0;
		}
		for (int l38 = 0; l38 < 4; l38 = l38 + 1) {
			fRec31[l38] = 0.0;
		}
		for (int l39 = 0; l39 < 4; l39 = l39 + 1) {
			fRec32[l39] = 0.0;
		}
		for (int l40 = 0; l40 < 4; l40 = l40 + 1) {
			fRec33[l40] = 0.0;
		}
		for (int l41 = 0; l41 < 2; l41 = l41 + 1) {
			fVec10[l41] = 0.0;
		}
		for (int l42 = 0; l42 < 2; l42 = l42 + 1) {
			fRec20[l42] = 0.0;
		}
		for (int l43 = 0; l43 < 3; l43 = l43 + 1) {
			fRec19[l43] = 0.0;
		}
		for (int l44 = 0; l44 < 2; l44 = l44 + 1) {
			fRec35[l44] = 0.0;
		}
		for (int l45 = 0; l45 < 3; l45 = l45 + 1) {
			fRec34[l45] = 0.0;
		}
		for (int l46 = 0; l46 < 2; l46 = l46 + 1) {
			fVec11[l46] = 0.0;
		}
		for (int l47 = 0; l47 < 2; l47 = l47 + 1) {
			fRec18[l47] = 0.0;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxAmp* clone() {
		return new FxAmp();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Amp");
		ui_interface->addHorizontalSlider("bass", &fHslider1, FAUSTFLOAT(0.5), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("drive", &fHslider3, FAUSTFLOAT(0.4), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("level", &fHslider6, FAUSTFLOAT(-3.0), FAUSTFLOAT(-24.0), FAUSTFLOAT(12.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("mid", &fHslider2, FAUSTFLOAT(0.5), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("presence", &fHslider5, FAUSTFLOAT(0.4), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("treble", &fHslider4, FAUSTFLOAT(0.55), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("voice", &fHslider0, FAUSTFLOAT(1.0), FAUSTFLOAT(0.0), FAUSTFLOAT(6.0), FAUSTFLOAT(1e-05));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		int iSlow0 = int(double(fHslider0));
		int iSlow1 = iSlow0 >= 4;
		int iSlow2 = iSlow0 >= 2;
		int iSlow3 = iSlow0 >= 1;
		double fSlow4 = std::exp(3.4 * (double(fHslider1) + -1.0));
		double fSlow5 = double(fHslider2);
		double fSlow6 = 2.5312500000000006e-07 * fSlow5;
		double fSlow7 = fConst9 * (fSlow5 * (1.0125e-05 * fSlow4 + -2.75625e-07 - fSlow6) + 2.4210000000000004e-05 * fSlow4 + 7.4525e-07);
		double fSlow8 = 1.4000000000000001e-09 * fSlow4;
		double fSlow9 = 7.650000000000002e-10 * fSlow4 - 1.9125000000000002e-11 * fSlow5;
		double fSlow10 = fConst10 * (fSlow5 * (fSlow9 + -1.5875000000000007e-11) + fSlow8 + 3.500000000000001e-11);
		double fSlow11 = 0.02025 * fSlow4;
		double fSlow12 = 0.0005 * fSlow5;
		double fSlow13 = fConst8 * (fSlow12 + fSlow11 + 0.0028087500000000005);
		double fSlow14 = fSlow13 + fSlow10 + (-1.0 - fSlow7);
		double fSlow15 = fSlow13 + fSlow7;
		double fSlow16 = fSlow15 - 3.0 * (fSlow10 + 1.0);
		double fSlow17 = fSlow7 - (fSlow13 + 3.0 * (1.0 - fSlow10));
		double fSlow18 = 1.0 / (-1.0 - (fSlow15 + fSlow10));
		double fSlow19 = double(fHslider3);
		double fSlow20 = 0.7 * std::pow(1e+01, 1.7 * fSlow19 + 0.1);
		double fSlow21 = 3.0 * fSlow19 + 1.2;
		double fSlow22 = 1.0 - fSlow5;
		double fSlow23 = double(fHslider4);
		double fSlow24 = fSlow5 * (fSlow9 + 1.9125000000000002e-11) + fSlow23 * (fSlow8 + 3.500000000000001e-11 * fSlow22);
		double fSlow25 = fConst10 * fSlow24;
		double fSlow26 = fConst9 * (1.4e-07 * fSlow23 + fSlow5 * (2.8437500000000003e-07 - fSlow6) + fSlow4 * (1.0125e-05 * fSlow5 + 1.8100000000000002e-06) + 4.525e-08);
		double fSlow27 = 6.25e-05 * fSlow23;
		double fSlow28 = fConst8 * (fSlow11 + fSlow12 + fSlow27 + 0.00050625);
		double fSlow29 = fSlow28 + fSlow26;
		double fSlow30 = fSlow29 + fSlow25;
		double fSlow31 = fSlow28 + fSlow25 - fSlow26;
		double fSlow32 = fConst25 * fSlow24;
		double fSlow33 = fSlow29 - fSlow32;
		double fSlow34 = fSlow26 + fSlow32 - fSlow28;
		double fSlow35 = 4.7056400000000006e-07 * fSlow5;
		double fSlow36 = fConst9 * (fSlow5 * (1.1764100000000001e-05 * fSlow4 + -4.215336e-06 - fSlow35) + 0.00011869100000000002 * fSlow4 + 5.188640000000001e-06);
		double fSlow37 = 3.525e-09 * fSlow4;
		double fSlow38 = 4.935e-10 * fSlow4 - 1.974e-11 * fSlow5;
		double fSlow39 = fConst10 * (fSlow5 * (fSlow38 + -1.2126e-10) + fSlow37 + 1.41e-10);
		double fSlow40 = 0.02503 * fSlow4;
		double fSlow41 = 0.00047000000000000004 * fSlow5;
		double fSlow42 = fConst8 * (fSlow41 + fSlow40 + 0.0157312);
		double fSlow43 = fSlow42 + fSlow39 + (-1.0 - fSlow36);
		double fSlow44 = fSlow42 + fSlow36;
		double fSlow45 = fSlow44 - 3.0 * (fSlow39 + 1.0);
		double fSlow46 = fSlow36 - (fSlow42 + 3.0 * (1.0 - fSlow39));
		double fSlow47 = 1.0 / (-1.0 - (fSlow44 + fSlow39));
		double fSlow48 = fSlow5 * (fSlow38 + 1.974e-11) + fSlow23 * (fSlow37 + 1.41e-10 * fSlow22);
		double fSlow49 = fConst10 * fSlow48;
		double fSlow50 = fConst9 * (4.410000000000001e-07 * fSlow23 + fSlow5 * (4.846640000000001e-07 - fSlow35) + fSlow4 * (1.1764100000000001e-05 * fSlow5 + 1.1910000000000001e-06) + 4.764000000000001e-08);
		double fSlow51 = fConst8 * (fSlow40 + fSlow41 + 3e-05 * fSlow23 + 0.0010012);
		double fSlow52 = fSlow51 + fSlow50;
		double fSlow53 = fSlow52 + fSlow49;
		double fSlow54 = fSlow51 + fSlow49 - fSlow50;
		double fSlow55 = fConst25 * fSlow48;
		double fSlow56 = fSlow52 - fSlow55;
		double fSlow57 = fSlow50 + fSlow55 - fSlow51;
		int iSlow58 = iSlow0 >= 3;
		double fSlow59 = 3.0937500000000006e-07 * fSlow5;
		double fSlow60 = fConst9 * (fSlow5 * (1.2375000000000003e-05 * fSlow4 + -2.1175000000000003e-08 - fSlow59) + 1.9448000000000004e-05 * fSlow4 + 6.677000000000001e-07);
		double fSlow61 = 1.9965000000000003e-09 * fSlow4;
		double fSlow62 = 1.7121500000000001e-09 * fSlow4 - 4.2803750000000003e-11 * fSlow5;
		double fSlow63 = fConst10 * (fSlow5 * (fSlow62 + -7.108750000000004e-12) + fSlow61 + 4.991250000000001e-11);
		double fSlow64 = 0.022500000000000003 * fSlow4;
		double fSlow65 = 0.00055 * fSlow5;
		double fSlow66 = fConst8 * (fSlow65 + fSlow64 + 0.0021395000000000003);
		double fSlow67 = fSlow66 + fSlow63 + (-1.0 - fSlow60);
		double fSlow68 = fSlow66 + fSlow60;
		double fSlow69 = fSlow68 - 3.0 * (fSlow63 + 1.0);
		double fSlow70 = fSlow60 - (fSlow66 + 3.0 * (1.0 - fSlow63));
		double fSlow71 = 1.0 / (-1.0 - (fSlow68 + fSlow63));
		double fSlow72 = fSlow5 * (fSlow62 + 4.2803750000000003e-11) + fSlow23 * (fSlow61 + 4.991250000000001e-11 * fSlow22);
		double fSlow73 = fConst10 * fSlow72;
		double fSlow74 = fConst9 * (1.815e-07 * fSlow23 + fSlow5 * (3.781250000000001e-07 - fSlow59) + fSlow4 * (1.2375000000000003e-05 * fSlow5 + 3.4760000000000007e-06) + 8.690000000000002e-08);
		double fSlow75 = fConst8 * (fSlow64 + fSlow65 + 0.000125 * fSlow23 + 0.0005625000000000001);
		double fSlow76 = fSlow75 + fSlow74;
		double fSlow77 = fSlow76 + fSlow73;
		double fSlow78 = fSlow75 + fSlow73 - fSlow74;
		double fSlow79 = fConst25 * fSlow72;
		double fSlow80 = fSlow76 - fSlow79;
		double fSlow81 = fSlow74 + fSlow79 - fSlow75;
		double fSlow82 = 2.9448437500000003e-06 * fSlow5;
		double fSlow83 = fConst9 * (fSlow5 * (2.9448437500000007e-05 * fSlow4 + -8.731718750000001e-06 - fSlow82) + 0.00011998125000000002 * fSlow4 + 1.2916875000000002e-05);
		double fSlow84 = 7.343750000000001e-09 * fSlow4;
		double fSlow85 = 2.5703125000000004e-09 * fSlow4 - 2.5703125000000003e-10 * fSlow5;
		double fSlow86 = fConst10 * (fSlow5 * (fSlow85 + -4.773437500000001e-10) + fSlow84 + 7.343750000000001e-10);
		double fSlow87 = 0.0250625 * fSlow4;
		double fSlow88 = 0.001175 * fSlow5;
		double fSlow89 = fConst8 * (fSlow88 + fSlow87 + 0.01726875);
		double fSlow90 = fSlow89 + fSlow86 + (-1.0 - fSlow83);
		double fSlow91 = fSlow89 + fSlow83;
		double fSlow92 = fSlow91 - 3.0 * (fSlow86 + 1.0);
		double fSlow93 = fSlow83 - (fSlow89 + 3.0 * (1.0 - fSlow86));
		double fSlow94 = 1.0 / (-1.0 - (fSlow91 + fSlow86));
		double fSlow95 = fSlow5 * (fSlow85 + 2.5703125000000003e-10) + fSlow23 * (fSlow84 + 7.343750000000001e-10 * fSlow22);
		double fSlow96 = fConst10 * fSlow95;
		double fSlow97 = fConst9 * (9.187500000000001e-07 * fSlow23 + fSlow5 * (3.0182812500000004e-06 - fSlow82) + fSlow4 * (2.9448437500000007e-05 * fSlow5 + 2.48125e-06) + 2.48125e-07);
		double fSlow98 = fConst8 * (fSlow87 + fSlow27 + fSlow88 + 0.0025062500000000002);
		double fSlow99 = fSlow98 + fSlow97;
		double fSlow100 = fSlow99 + fSlow96;
		double fSlow101 = fSlow98 + fSlow96 - fSlow97;
		double fSlow102 = fConst25 * fSlow95;
		double fSlow103 = fSlow99 - fSlow102;
		double fSlow104 = fSlow97 + fSlow102 - fSlow98;
		int iSlow105 = iSlow0 >= 6;
		int iSlow106 = iSlow0 >= 5;
		double fSlow107 = 4.851e-08 * fSlow5;
		double fSlow108 = fConst9 * (fSlow5 * (4.8510000000000015e-06 * fSlow4 + -4.2449000000000006e-07 - fSlow107) + 4.972000000000001e-05 * fSlow4 + 7.172000000000001e-07);
		double fSlow109 = 2.4200000000000003e-09 * fSlow4;
		double fSlow110 = 2.6620000000000007e-10 * fSlow4 - 2.662e-12 * fSlow5;
		double fSlow111 = fConst10 * (fSlow5 * (fSlow110 + -2.1538000000000003e-11) + fSlow109 + 2.4200000000000004e-11);
		double fSlow112 = 0.022050000000000004 * fSlow4;
		double fSlow113 = 0.00022 * fSlow5;
		double fSlow114 = fConst8 * (fSlow113 + fSlow112 + 0.0046705);
		double fSlow115 = fSlow114 + fSlow111 + (-1.0 - fSlow108);
		double fSlow116 = fSlow114 + fSlow108;
		double fSlow117 = fSlow116 - 3.0 * (fSlow111 + 1.0);
		double fSlow118 = fSlow108 - (fSlow114 + 3.0 * (1.0 - fSlow111));
		double fSlow119 = 1.0 / (-1.0 - (fSlow116 + fSlow111));
		double fSlow120 = fSlow5 * (fSlow110 + 2.662e-12) + fSlow23 * (fSlow109 + 2.4200000000000004e-11 * fSlow22);
		double fSlow121 = fConst10 * fSlow120;
		double fSlow122 = fConst9 * (2.2000000000000004e-07 * fSlow23 + fSlow5 * (5.951000000000001e-08 - fSlow107) + fSlow4 * (4.8510000000000015e-06 * fSlow5 + 1.32e-06) + 1.32e-08);
		double fSlow123 = fConst8 * (fSlow112 + fSlow113 + 5e-05 * fSlow23 + 0.00022050000000000002);
		double fSlow124 = fSlow123 + fSlow122;
		double fSlow125 = fSlow124 + fSlow121;
		double fSlow126 = fSlow123 + fSlow121 - fSlow122;
		double fSlow127 = fConst25 * fSlow120;
		double fSlow128 = fSlow124 - fSlow127;
		double fSlow129 = fSlow122 + fSlow127 - fSlow123;
		double fSlow130 = 3.0896250000000005e-07 * fSlow5;
		double fSlow131 = fConst9 * (fSlow5 * (1.2358500000000002e-05 * fSlow4 + -1.361249999999999e-08 - fSlow130) + 1.8734760000000003e-05 * fSlow4 + 6.338090000000001e-07);
		double fSlow132 = 1.8198400000000004e-09 * fSlow4;
		double fSlow133 = 1.6037340000000005e-09 * fSlow4 - 4.0093350000000015e-11 * fSlow5;
		double fSlow134 = fConst10 * (fSlow5 * (fSlow133 + -5.40265e-12) + fSlow132 + 4.5496000000000015e-11);
		double fSlow135 = 0.022470000000000004 * fSlow4;
		double fSlow136 = fConst8 * (fSlow65 + fSlow135 + 0.00208725);
		double fSlow137 = fSlow136 + fSlow134 + (-1.0 - fSlow131);
		double fSlow138 = fSlow136 + fSlow131;
		double fSlow139 = fSlow138 - 3.0 * (fSlow134 + 1.0);
		double fSlow140 = fSlow131 - (fSlow136 + 3.0 * (1.0 - fSlow134));
		double fSlow141 = 1.0 / (-1.0 - (fSlow138 + fSlow134));
		double fSlow142 = fSlow5 * (fSlow133 + 4.0093350000000015e-11) + fSlow23 * (fSlow132 + 4.5496000000000015e-11 * fSlow22);
		double fSlow143 = fConst10 * fSlow142;
		double fSlow144 = fConst9 * (1.6544000000000003e-07 * fSlow23 + fSlow5 * (3.735875000000001e-07 - fSlow130) + fSlow4 * (1.2358500000000002e-05 * fSlow5 + 3.24676e-06) + 8.1169e-08);
		double fSlow145 = fConst8 * (fSlow135 + fSlow65 + 0.00011750000000000001 * fSlow23 + 0.0005617500000000001);
		double fSlow146 = fSlow145 + fSlow144;
		double fSlow147 = fSlow146 + fSlow143;
		double fSlow148 = fSlow145 + fSlow143 - fSlow144;
		double fSlow149 = fConst25 * fSlow142;
		double fSlow150 = fSlow146 - fSlow149;
		double fSlow151 = fSlow144 + fSlow149 - fSlow145;
		double fSlow152 = 2.2193400000000003e-07 * fSlow5;
		double fSlow153 = fConst9 * (fSlow5 * (4.882548000000001e-06 * fSlow4 + -1.964318e-06 - fSlow152) + 4.9553415999999996e-05 * fSlow4 + 2.7073879999999998e-06);
		double fSlow154 = 2.3521432000000003e-09 * fSlow4;
		double fSlow155 = 3.4212992000000004e-10 * fSlow4 - 1.5551360000000004e-11 * fSlow5;
		double fSlow156 = fConst10 * (fSlow5 * (fSlow155 + -9.136424e-11) + fSlow154 + 1.0691560000000001e-10);
		double fSlow157 = 0.0103884 * fSlow4;
		double fSlow158 = fConst8 * (fSlow41 + fSlow157 + 0.009920600000000002);
		double fSlow159 = fSlow158 + fSlow156 + (-1.0 - fSlow153);
		double fSlow160 = fSlow158 + fSlow153;
		double fSlow161 = fSlow160 - 3.0 * (fSlow156 + 1.0);
		double fSlow162 = fSlow153 - (fSlow158 + 3.0 * (1.0 - fSlow156));
		double fSlow163 = 1.0 / (-1.0 - (fSlow160 + fSlow156));
		double fSlow164 = fSlow5 * (fSlow155 + 1.5551360000000004e-11) + fSlow23 * (fSlow154 + 1.0691560000000001e-10 * fSlow22);
		double fSlow165 = fConst10 * fSlow164;
		double fSlow166 = fConst9 * (4.5496e-07 * fSlow23 + fSlow5 * (2.4468200000000005e-07 - fSlow152) + fSlow4 * (4.882548000000001e-06 * fSlow5 + 9.55416e-07) + 4.3428e-08);
		double fSlow167 = fConst8 * (fSlow157 + fSlow41 + 4.84e-05 * fSlow23 + 0.00047220000000000004);
		double fSlow168 = fSlow167 + fSlow166;
		double fSlow169 = fSlow168 + fSlow165;
		double fSlow170 = fSlow167 + fSlow165 - fSlow166;
		double fSlow171 = fConst25 * fSlow164;
		double fSlow172 = fSlow168 - fSlow171;
		double fSlow173 = fSlow166 + fSlow171 - fSlow167;
		double fSlow174 = 6.0 * (2.0 * fSlow19 + 1.0);
		double fSlow175 = fConst2 * std::pow(1e+01, 0.05 * (14.0 * double(fHslider5) + -5.0));
		double fSlow176 = 0.3 * std::pow(1e+01, 0.05 * double(fHslider6)) * (fSlow19 * (1.2 * fSlow19 + -2.4) + 1.9);
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			double fTemp0 = double(input0[i0]);
			fVec0[0] = fTemp0;
			fRec9[0] = -(fConst13 * (fConst12 * fRec9[1] - fConst11 * (fTemp0 - fVec0[1])));
			double fTemp1 = fSlow20 * fRec9[0];
			double fTemp2 = std::fabs(fTemp1);
			double fTemp3 = ((fTemp2 > fRec8[1]) ? fConst15 : fConst14);
			fRec8[0] = fTemp2 * (1.0 - fTemp3) + fRec8[1] * fTemp3;
			double fTemp4 = fTemp1 + (0.18 - 0.3 * std::min<double>(1.0, fRec8[0]));
			double fTemp5 = ((fTemp4 > 0.0) ? tanh(fTemp4) : fTemp4 / (1.0 - 0.55 * fTemp4));
			fVec1[0] = fTemp5;
			fRec7[0] = -(fConst18 * (fConst17 * fRec7[1] - fConst16 * (fTemp5 - fVec1[1])));
			double fTemp6 = fSlow21 * fRec7[0];
			fVec2[0] = fTemp6;
			fRec6[0] = -(fConst21 * (fConst20 * fRec6[1] - (fTemp6 + fVec2[1])));
			double fTemp7 = std::fabs(fRec6[0]);
			double fTemp8 = ((fTemp7 > fRec5[1]) ? fConst15 : fConst14);
			fRec5[0] = fTemp7 * (1.0 - fTemp8) + fRec5[1] * fTemp8;
			double fTemp9 = fRec6[0] + (-0.12 - 0.3 * std::min<double>(1.0, fRec5[0]));
			double fTemp10 = ((fTemp9 > 0.0) ? tanh(fTemp9) : fTemp9 / (1.0 - 0.55 * fTemp9));
			fVec3[0] = fTemp10;
			fRec4[0] = -(fConst24 * (fConst23 * fRec4[1] - fConst22 * (fTemp10 - fVec3[1])));
			double fTemp11 = 1.1 * fRec4[0];
			fRec3[0] = fTemp11 - fSlow18 * (fSlow17 * fRec3[1] + fSlow16 * fRec3[2] + fSlow14 * fRec3[3]);
			fRec10[0] = fTemp11 - fSlow47 * (fSlow46 * fRec10[1] + fSlow45 * fRec10[2] + fSlow43 * fRec10[3]);
			fRec11[0] = fTemp11 - fSlow71 * (fSlow70 * fRec11[1] + fSlow69 * fRec11[2] + fSlow67 * fRec11[3]);
			fRec12[0] = fTemp11 - fSlow94 * (fSlow93 * fRec12[1] + fSlow92 * fRec12[2] + fSlow90 * fRec12[3]);
			fRec13[0] = fTemp11 - fSlow119 * (fSlow118 * fRec13[1] + fSlow117 * fRec13[2] + fSlow115 * fRec13[3]);
			fRec14[0] = fTemp11 - fSlow141 * (fSlow140 * fRec14[1] + fSlow139 * fRec14[2] + fSlow137 * fRec14[3]);
			fRec15[0] = fTemp11 - fSlow163 * (fSlow162 * fRec15[1] + fSlow161 * fRec15[2] + fSlow159 * fRec15[3]);
			double fTemp12 = tanh(fSlow174 * ((iSlow1) ? ((iSlow105) ? fSlow163 * (fSlow173 * fRec15[1] + fSlow172 * fRec15[2] + fSlow170 * fRec15[3] - fSlow169 * fRec15[0]) : ((iSlow106) ? fSlow141 * (fSlow151 * fRec14[1] + fSlow150 * fRec14[2] + fSlow148 * fRec14[3] - fSlow147 * fRec14[0]) : fSlow119 * (fSlow129 * fRec13[1] + fSlow128 * fRec13[2] + fSlow126 * fRec13[3] - fSlow125 * fRec13[0]))) : ((iSlow2) ? ((iSlow58) ? fSlow94 * (fSlow104 * fRec12[1] + fSlow103 * fRec12[2] + fSlow101 * fRec12[3] - fSlow100 * fRec12[0]) : fSlow71 * (fSlow81 * fRec11[1] + fSlow80 * fRec11[2] + fSlow78 * fRec11[3] - fSlow77 * fRec11[0])) : ((iSlow3) ? fSlow47 * (fSlow57 * fRec10[1] + fSlow56 * fRec10[2] + fSlow54 * fRec10[3] - fSlow53 * fRec10[0]) : fSlow18 * (fSlow34 * fRec3[1] + fSlow33 * fRec3[2] + fSlow31 * fRec3[3] - fSlow30 * fRec3[0])))) + 0.12) - fConst7;
			fVec4[0] = fTemp12;
			fRec2[0] = -(fConst27 * (fConst26 * fRec2[1] - fConst4 * (fTemp12 - fVec4[1])));
			fRec1[0] = fRec2[0] - fConst6 * (fConst5 * fRec1[2] + fConst3 * fRec1[1]);
			fRec17[0] = -(fConst27 * (fConst26 * fRec17[1] - (fTemp12 + fVec4[1])));
			fRec16[0] = fRec17[0] - fConst6 * (fConst5 * fRec16[2] + fConst3 * fRec16[1]);
			double fTemp13 = fRec16[2] + fRec16[0] + 2.0 * fRec16[1] + fSlow175 * (fRec1[2] + (fRec1[0] - 2.0 * fRec1[1]));
			fVec5[0] = fTemp13;
			fRec0[0] = 0.995 * fRec0[1] + fConst6 * (fTemp13 - fVec5[1]);
			output0[i0] = FAUSTFLOAT(fSlow176 * fRec0[0]);
			double fTemp14 = double(input1[i0]);
			fVec6[0] = fTemp14;
			fRec27[0] = -(fConst13 * (fConst12 * fRec27[1] - fConst11 * (fTemp14 - fVec6[1])));
			double fTemp15 = fSlow20 * fRec27[0];
			double fTemp16 = std::fabs(fTemp15);
			double fTemp17 = ((fTemp16 > fRec26[1]) ? fConst15 : fConst14);
			fRec26[0] = fTemp16 * (1.0 - fTemp17) + fRec26[1] * fTemp17;
			double fTemp18 = fTemp15 + (0.18 - 0.3 * std::min<double>(1.0, fRec26[0]));
			double fTemp19 = ((fTemp18 > 0.0) ? tanh(fTemp18) : fTemp18 / (1.0 - 0.55 * fTemp18));
			fVec7[0] = fTemp19;
			fRec25[0] = -(fConst18 * (fConst17 * fRec25[1] - fConst16 * (fTemp19 - fVec7[1])));
			double fTemp20 = fSlow21 * fRec25[0];
			fVec8[0] = fTemp20;
			fRec24[0] = -(fConst21 * (fConst20 * fRec24[1] - (fTemp20 + fVec8[1])));
			double fTemp21 = std::fabs(fRec24[0]);
			double fTemp22 = ((fTemp21 > fRec23[1]) ? fConst15 : fConst14);
			fRec23[0] = fTemp21 * (1.0 - fTemp22) + fRec23[1] * fTemp22;
			double fTemp23 = fRec24[0] + (-0.12 - 0.3 * std::min<double>(1.0, fRec23[0]));
			double fTemp24 = ((fTemp23 > 0.0) ? tanh(fTemp23) : fTemp23 / (1.0 - 0.55 * fTemp23));
			fVec9[0] = fTemp24;
			fRec22[0] = -(fConst24 * (fConst23 * fRec22[1] - fConst22 * (fTemp24 - fVec9[1])));
			double fTemp25 = 1.1 * fRec22[0];
			fRec21[0] = fTemp25 - fSlow18 * (fSlow17 * fRec21[1] + fSlow16 * fRec21[2] + fSlow14 * fRec21[3]);
			fRec28[0] = fTemp25 - fSlow47 * (fSlow46 * fRec28[1] + fSlow45 * fRec28[2] + fSlow43 * fRec28[3]);
			fRec29[0] = fTemp25 - fSlow71 * (fSlow70 * fRec29[1] + fSlow69 * fRec29[2] + fSlow67 * fRec29[3]);
			fRec30[0] = fTemp25 - fSlow94 * (fSlow93 * fRec30[1] + fSlow92 * fRec30[2] + fSlow90 * fRec30[3]);
			fRec31[0] = fTemp25 - fSlow119 * (fSlow118 * fRec31[1] + fSlow117 * fRec31[2] + fSlow115 * fRec31[3]);
			fRec32[0] = fTemp25 - fSlow141 * (fSlow140 * fRec32[1] + fSlow139 * fRec32[2] + fSlow137 * fRec32[3]);
			fRec33[0] = fTemp25 - fSlow163 * (fSlow162 * fRec33[1] + fSlow161 * fRec33[2] + fSlow159 * fRec33[3]);
			double fTemp26 = tanh(fSlow174 * ((iSlow1) ? ((iSlow105) ? fSlow163 * (fSlow173 * fRec33[1] + fSlow172 * fRec33[2] + fSlow170 * fRec33[3] - fSlow169 * fRec33[0]) : ((iSlow106) ? fSlow141 * (fSlow151 * fRec32[1] + fSlow150 * fRec32[2] + fSlow148 * fRec32[3] - fSlow147 * fRec32[0]) : fSlow119 * (fSlow129 * fRec31[1] + fSlow128 * fRec31[2] + fSlow126 * fRec31[3] - fSlow125 * fRec31[0]))) : ((iSlow2) ? ((iSlow58) ? fSlow94 * (fSlow104 * fRec30[1] + fSlow103 * fRec30[2] + fSlow101 * fRec30[3] - fSlow100 * fRec30[0]) : fSlow71 * (fSlow81 * fRec29[1] + fSlow80 * fRec29[2] + fSlow78 * fRec29[3] - fSlow77 * fRec29[0])) : ((iSlow3) ? fSlow47 * (fSlow57 * fRec28[1] + fSlow56 * fRec28[2] + fSlow54 * fRec28[3] - fSlow53 * fRec28[0]) : fSlow18 * (fSlow34 * fRec21[1] + fSlow33 * fRec21[2] + fSlow31 * fRec21[3] - fSlow30 * fRec21[0])))) + 0.12) - fConst7;
			fVec10[0] = fTemp26;
			fRec20[0] = -(fConst27 * (fConst26 * fRec20[1] - fConst4 * (fTemp26 - fVec10[1])));
			fRec19[0] = fRec20[0] - fConst6 * (fConst5 * fRec19[2] + fConst3 * fRec19[1]);
			fRec35[0] = -(fConst27 * (fConst26 * fRec35[1] - (fTemp26 + fVec10[1])));
			fRec34[0] = fRec35[0] - fConst6 * (fConst5 * fRec34[2] + fConst3 * fRec34[1]);
			double fTemp27 = fRec34[2] + fRec34[0] + 2.0 * fRec34[1] + fSlow175 * (fRec19[2] + (fRec19[0] - 2.0 * fRec19[1]));
			fVec11[0] = fTemp27;
			fRec18[0] = 0.995 * fRec18[1] + fConst6 * (fTemp27 - fVec11[1]);
			output1[i0] = FAUSTFLOAT(fSlow176 * fRec18[0]);
			fVec0[1] = fVec0[0];
			fRec9[1] = fRec9[0];
			fRec8[1] = fRec8[0];
			fVec1[1] = fVec1[0];
			fRec7[1] = fRec7[0];
			fVec2[1] = fVec2[0];
			fRec6[1] = fRec6[0];
			fRec5[1] = fRec5[0];
			fVec3[1] = fVec3[0];
			fRec4[1] = fRec4[0];
			for (int j0 = 3; j0 > 0; j0 = j0 - 1) {
				fRec3[j0] = fRec3[j0 - 1];
			}
			for (int j1 = 3; j1 > 0; j1 = j1 - 1) {
				fRec10[j1] = fRec10[j1 - 1];
			}
			for (int j2 = 3; j2 > 0; j2 = j2 - 1) {
				fRec11[j2] = fRec11[j2 - 1];
			}
			for (int j3 = 3; j3 > 0; j3 = j3 - 1) {
				fRec12[j3] = fRec12[j3 - 1];
			}
			for (int j4 = 3; j4 > 0; j4 = j4 - 1) {
				fRec13[j4] = fRec13[j4 - 1];
			}
			for (int j5 = 3; j5 > 0; j5 = j5 - 1) {
				fRec14[j5] = fRec14[j5 - 1];
			}
			for (int j6 = 3; j6 > 0; j6 = j6 - 1) {
				fRec15[j6] = fRec15[j6 - 1];
			}
			fVec4[1] = fVec4[0];
			fRec2[1] = fRec2[0];
			fRec1[2] = fRec1[1];
			fRec1[1] = fRec1[0];
			fRec17[1] = fRec17[0];
			fRec16[2] = fRec16[1];
			fRec16[1] = fRec16[0];
			fVec5[1] = fVec5[0];
			fRec0[1] = fRec0[0];
			fVec6[1] = fVec6[0];
			fRec27[1] = fRec27[0];
			fRec26[1] = fRec26[0];
			fVec7[1] = fVec7[0];
			fRec25[1] = fRec25[0];
			fVec8[1] = fVec8[0];
			fRec24[1] = fRec24[0];
			fRec23[1] = fRec23[0];
			fVec9[1] = fVec9[0];
			fRec22[1] = fRec22[0];
			for (int j7 = 3; j7 > 0; j7 = j7 - 1) {
				fRec21[j7] = fRec21[j7 - 1];
			}
			for (int j8 = 3; j8 > 0; j8 = j8 - 1) {
				fRec28[j8] = fRec28[j8 - 1];
			}
			for (int j9 = 3; j9 > 0; j9 = j9 - 1) {
				fRec29[j9] = fRec29[j9 - 1];
			}
			for (int j10 = 3; j10 > 0; j10 = j10 - 1) {
				fRec30[j10] = fRec30[j10 - 1];
			}
			for (int j11 = 3; j11 > 0; j11 = j11 - 1) {
				fRec31[j11] = fRec31[j11 - 1];
			}
			for (int j12 = 3; j12 > 0; j12 = j12 - 1) {
				fRec32[j12] = fRec32[j12 - 1];
			}
			for (int j13 = 3; j13 > 0; j13 = j13 - 1) {
				fRec33[j13] = fRec33[j13 - 1];
			}
			fVec10[1] = fVec10[0];
			fRec20[1] = fRec20[0];
			fRec19[2] = fRec19[1];
			fRec19[1] = fRec19[0];
			fRec35[1] = fRec35[0];
			fRec34[2] = fRec34[1];
			fRec34[1] = fRec34[0];
			fVec11[1] = fVec11[0];
			fRec18[1] = fRec18[0];
		}
	}

};

static const char* const nAmp_voice[] { "Tweed", "Black", "Plexi", "Lead", "Chime", "Bass", "Crunch" };
static const Knob kAmp[] { { "drive", "Drive", 0.0f, 1.0f, 0.4f, 0, "%", 0, nullptr }, { "voice", "Voice", 0.0f, 6.0f, 1.0f, 2, "", 7, nAmp_voice }, { "bass", "Bass", 0.0f, 1.0f, 0.5f, 0, "%", 0, nullptr }, { "mid", "Mid", 0.0f, 1.0f, 0.5f, 0, "%", 0, nullptr }, { "treble", "Treble", 0.0f, 1.0f, 0.55f, 0, "%", 0, nullptr }, { "presence", "Presence", 0.0f, 1.0f, 0.4f, 0, "%", 0, nullptr }, { "level", "Level", -24.0f, 12.0f, -3.0f, 0, "dB", 0, nullptr } };

// ---------------- Fuzz
/* ------------------------------------------------------------
name: "faust_Fuzz"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxFuzz -es 1 -mcd 16 -mdd 1024 -mdy 33 -double -ftz 0
------------------------------------------------------------ */



/* link with : "" */




static double FxFuzz_faustpower2_f(double value) {
	return value * value;
}

class FxFuzz : public dsp {
	
 private:
	
	int fSampleRate;
	double fConst2;
	double fConst4;
	double fConst6;
	FAUSTFLOAT fHslider0;
	double fConst7;
	double fConst8;
	double fRec6[2];
	double fVec0[2];
	double fConst9;
	double fConst10;
	double fConst11;
	double fRec5[2];
	FAUSTFLOAT fHslider1;
	double fVec1[2];
	double fConst13;
	double fConst14;
	double fRec4[2];
	double fRec3[2];
	double fVec2[2];
	double fRec2[2];
	double fRec1[3];
	FAUSTFLOAT fHslider2;
	double fConst15;
	double fConst16;
	double fConst17;
	double fConst18;
	double fRec7[2];
	FAUSTFLOAT fHslider3;
	double fConst20;
	double fConst21;
	double fRec8[2];
	double fVec3[2];
	double fRec0[2];
	FAUSTFLOAT fHslider4;
	double fRec15[2];
	double fVec4[2];
	double fRec14[2];
	double fVec5[2];
	double fRec13[2];
	double fRec12[2];
	double fVec6[2];
	double fRec11[2];
	double fRec10[3];
	double fRec16[2];
	double fRec17[2];
	double fVec7[2];
	double fRec9[2];
	
 public:
	FxFuzz() {}

	void metadata(Meta* m) { 
		m->declare("analyzers.lib/amp_follower_ar:author", "Jonatan Liljedahl, revised by Romain Michon");
		m->declare("analyzers.lib/name", "Faust Analyzer Library");
		m->declare("analyzers.lib/version", "1.2.0");
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/tabulateNd", "Copyright (C) 2023 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/version", "1.12.0");
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxFuzz -es 1 -mcd 16 -mdd 1024 -mdy 33 -double -ftz 0");
		m->declare("filename", "faust_Fuzz.dsp");
		m->declare("filters.lib/dcblocker:author", "Julius O. Smith III");
		m->declare("filters.lib/dcblocker:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/dcblocker:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/fir:author", "Julius O. Smith III");
		m->declare("filters.lib/fir:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/fir:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/highpass:author", "Julius O. Smith III");
		m->declare("filters.lib/highpass:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/iir:author", "Julius O. Smith III");
		m->declare("filters.lib/iir:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/iir:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/lowpass0_highpass1", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass0_highpass1:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/name", "Faust Filters Library");
		m->declare("filters.lib/pole:author", "Julius O. Smith III");
		m->declare("filters.lib/pole:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/pole:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/resonbp:author", "Julius O. Smith III");
		m->declare("filters.lib/resonbp:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/resonbp:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf1:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf1s:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1s:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1s:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf2:author", "Julius O. Smith III");
		m->declare("filters.lib/tf2:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf2:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf2s:author", "Julius O. Smith III");
		m->declare("filters.lib/tf2s:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf2s:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/version", "1.3.0");
		m->declare("filters.lib/zero:author", "Julius O. Smith III");
		m->declare("filters.lib/zero:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/zero:license", "MIT-style STK-4.3 license");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("name", "faust_Fuzz");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
		m->declare("signals.lib/name", "Faust Signal Routing Library");
		m->declare("signals.lib/onePoleSwitching:author", "Jonatan Liljedahl, revised by Dario Sanfilippo");
		m->declare("signals.lib/onePoleSwitching:licence", "STK-4.3");
		m->declare("signals.lib/version", "1.5.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		double fConst0 = std::min<double>(1.92e+05, std::max<double>(1.0, double(fSampleRate)));
		double fConst1 = std::tan(2199.114857512855 / fConst0);
		fConst2 = 2.0 * (1.0 - 1.0 / FxFuzz_faustpower2_f(fConst1));
		double fConst3 = 1.0 / fConst1;
		fConst4 = (fConst3 + -1.25) / fConst1 + 1.0;
		double fConst5 = (fConst3 + 1.25) / fConst1 + 1.0;
		fConst6 = 1.0 / fConst5;
		fConst7 = std::exp(-(2e+01 / fConst0));
		fConst8 = std::exp(-(1e+03 / fConst0));
		fConst9 = 1.0 / std::tan(282.7433388230814 / fConst0);
		fConst10 = 1.0 - fConst9;
		fConst11 = 1.0 / (fConst9 + 1.0);
		double fConst12 = 1.0 / std::tan(16336.281798666923 / fConst0);
		fConst13 = 1.0 - fConst12;
		fConst14 = 1.0 / (fConst12 + 1.0);
		fConst15 = 0.7 / (fConst1 * fConst5);
		fConst16 = 1.0 / std::tan(3455.7519189487725 / fConst0);
		fConst17 = 1.0 - fConst16;
		fConst18 = 1.0 / (fConst16 + 1.0);
		double fConst19 = 1.0 / std::tan(1507.9644737231006 / fConst0);
		fConst20 = 1.0 - fConst19;
		fConst21 = 1.0 / (fConst19 + 1.0);
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(0.0);
		fHslider1 = FAUSTFLOAT(0.6);
		fHslider2 = FAUSTFLOAT(0.5);
		fHslider3 = FAUSTFLOAT(0.5);
		fHslider4 = FAUSTFLOAT(-6.0);
	}
	
	virtual void instanceClear() {
		for (int l0 = 0; l0 < 2; l0 = l0 + 1) {
			fRec6[l0] = 0.0;
		}
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			fVec0[l1] = 0.0;
		}
		for (int l2 = 0; l2 < 2; l2 = l2 + 1) {
			fRec5[l2] = 0.0;
		}
		for (int l3 = 0; l3 < 2; l3 = l3 + 1) {
			fVec1[l3] = 0.0;
		}
		for (int l4 = 0; l4 < 2; l4 = l4 + 1) {
			fRec4[l4] = 0.0;
		}
		for (int l5 = 0; l5 < 2; l5 = l5 + 1) {
			fRec3[l5] = 0.0;
		}
		for (int l6 = 0; l6 < 2; l6 = l6 + 1) {
			fVec2[l6] = 0.0;
		}
		for (int l7 = 0; l7 < 2; l7 = l7 + 1) {
			fRec2[l7] = 0.0;
		}
		for (int l8 = 0; l8 < 3; l8 = l8 + 1) {
			fRec1[l8] = 0.0;
		}
		for (int l9 = 0; l9 < 2; l9 = l9 + 1) {
			fRec7[l9] = 0.0;
		}
		for (int l10 = 0; l10 < 2; l10 = l10 + 1) {
			fRec8[l10] = 0.0;
		}
		for (int l11 = 0; l11 < 2; l11 = l11 + 1) {
			fVec3[l11] = 0.0;
		}
		for (int l12 = 0; l12 < 2; l12 = l12 + 1) {
			fRec0[l12] = 0.0;
		}
		for (int l13 = 0; l13 < 2; l13 = l13 + 1) {
			fRec15[l13] = 0.0;
		}
		for (int l14 = 0; l14 < 2; l14 = l14 + 1) {
			fVec4[l14] = 0.0;
		}
		for (int l15 = 0; l15 < 2; l15 = l15 + 1) {
			fRec14[l15] = 0.0;
		}
		for (int l16 = 0; l16 < 2; l16 = l16 + 1) {
			fVec5[l16] = 0.0;
		}
		for (int l17 = 0; l17 < 2; l17 = l17 + 1) {
			fRec13[l17] = 0.0;
		}
		for (int l18 = 0; l18 < 2; l18 = l18 + 1) {
			fRec12[l18] = 0.0;
		}
		for (int l19 = 0; l19 < 2; l19 = l19 + 1) {
			fVec6[l19] = 0.0;
		}
		for (int l20 = 0; l20 < 2; l20 = l20 + 1) {
			fRec11[l20] = 0.0;
		}
		for (int l21 = 0; l21 < 3; l21 = l21 + 1) {
			fRec10[l21] = 0.0;
		}
		for (int l22 = 0; l22 < 2; l22 = l22 + 1) {
			fRec16[l22] = 0.0;
		}
		for (int l23 = 0; l23 < 2; l23 = l23 + 1) {
			fRec17[l23] = 0.0;
		}
		for (int l24 = 0; l24 < 2; l24 = l24 + 1) {
			fVec7[l24] = 0.0;
		}
		for (int l25 = 0; l25 < 2; l25 = l25 + 1) {
			fRec9[l25] = 0.0;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxFuzz* clone() {
		return new FxFuzz();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Fuzz");
		ui_interface->addHorizontalSlider("gate", &fHslider0, FAUSTFLOAT(0.0), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("level", &fHslider4, FAUSTFLOAT(-6.0), FAUSTFLOAT(-24.0), FAUSTFLOAT(12.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("scoop", &fHslider2, FAUSTFLOAT(0.5), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("sustain", &fHslider1, FAUSTFLOAT(0.6), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("tone", &fHslider3, FAUSTFLOAT(0.5), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		double fSlow0 = double(fHslider0);
		double fSlow1 = 1.0 - std::min<double>(1.0, 4e+01 * fSlow0);
		double fSlow2 = 2.5 * fSlow0;
		double fSlow3 = double(fHslider1);
		double fSlow4 = std::pow(1e+01, 2.0 * fSlow3 + 0.3);
		double fSlow5 = 12.0 * fSlow3 + 3.0;
		double fSlow6 = fConst15 * (1.0 - double(fHslider2));
		double fSlow7 = double(fHslider3);
		double fSlow8 = 1.0 - fSlow7;
		double fSlow9 = 0.75 * std::pow(1e+01, 0.05 * double(fHslider4));
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			double fTemp0 = double(input0[i0]);
			double fTemp1 = std::fabs(fTemp0);
			double fTemp2 = ((fTemp1 > fRec6[1]) ? fConst8 : fConst7);
			fRec6[0] = fTemp1 * (1.0 - fTemp2) + fRec6[1] * fTemp2;
			double fTemp3 = fTemp0 * std::min<double>(1.0, std::max<double>(fSlow1, 6e+01 * fRec6[0] - fSlow2));
			fVec0[0] = fTemp3;
			fRec5[0] = -(fConst11 * (fConst10 * fRec5[1] - fConst9 * (fTemp3 - fVec0[1])));
			double fTemp4 = tanh(fSlow4 * fRec5[0] * (0.05 * double((fSlow4 * fRec5[0]) > 0.0) + 1.4));
			fVec1[0] = fTemp4;
			fRec4[0] = -(fConst14 * (fConst13 * fRec4[1] - (fTemp4 + fVec1[1])));
			fRec3[0] = -(fConst11 * (fConst10 * fRec3[1] - fConst9 * (fRec4[0] - fRec4[1])));
			double fTemp5 = tanh(fSlow5 * fRec3[0] * (0.05 * double((fSlow5 * fRec3[0]) > 0.0) + 1.4));
			fVec2[0] = fTemp5;
			fRec2[0] = -(fConst14 * (fConst13 * fRec2[1] - (fTemp5 + fVec2[1])));
			fRec1[0] = fRec2[0] - fConst6 * (fConst4 * fRec1[2] + fConst2 * fRec1[1]);
			double fTemp6 = fSlow6 * (fRec1[0] - fRec1[2]);
			fRec7[0] = -(fConst18 * (fConst17 * fRec7[1] - fConst16 * (fRec2[0] - fRec2[1])));
			double fTemp7 = fSlow7 * fRec7[0];
			fRec8[0] = -(fConst21 * (fConst20 * fRec8[1] - (fRec2[0] + fRec2[1])));
			double fTemp8 = fSlow8 * fRec8[0];
			fVec3[0] = fTemp8 + fTemp7 + fTemp6;
			fRec0[0] = fTemp6 + fTemp7 + 0.995 * fRec0[1] + fTemp8 - fVec3[1];
			output0[i0] = FAUSTFLOAT(fSlow9 * fRec0[0]);
			double fTemp9 = double(input1[i0]);
			double fTemp10 = std::fabs(fTemp9);
			double fTemp11 = ((fTemp10 > fRec15[1]) ? fConst8 : fConst7);
			fRec15[0] = fTemp10 * (1.0 - fTemp11) + fRec15[1] * fTemp11;
			double fTemp12 = fTemp9 * std::min<double>(1.0, std::max<double>(fSlow1, 6e+01 * fRec15[0] - fSlow2));
			fVec4[0] = fTemp12;
			fRec14[0] = -(fConst11 * (fConst10 * fRec14[1] - fConst9 * (fTemp12 - fVec4[1])));
			double fTemp13 = tanh(fSlow4 * fRec14[0] * (0.05 * double((fSlow4 * fRec14[0]) > 0.0) + 1.4));
			fVec5[0] = fTemp13;
			fRec13[0] = -(fConst14 * (fConst13 * fRec13[1] - (fTemp13 + fVec5[1])));
			fRec12[0] = -(fConst11 * (fConst10 * fRec12[1] - fConst9 * (fRec13[0] - fRec13[1])));
			double fTemp14 = tanh(fSlow5 * fRec12[0] * (0.05 * double((fSlow5 * fRec12[0]) > 0.0) + 1.4));
			fVec6[0] = fTemp14;
			fRec11[0] = -(fConst14 * (fConst13 * fRec11[1] - (fTemp14 + fVec6[1])));
			fRec10[0] = fRec11[0] - fConst6 * (fConst4 * fRec10[2] + fConst2 * fRec10[1]);
			double fTemp15 = fSlow6 * (fRec10[0] - fRec10[2]);
			fRec16[0] = -(fConst18 * (fConst17 * fRec16[1] - fConst16 * (fRec11[0] - fRec11[1])));
			double fTemp16 = fSlow7 * fRec16[0];
			fRec17[0] = -(fConst21 * (fConst20 * fRec17[1] - (fRec11[0] + fRec11[1])));
			double fTemp17 = fSlow8 * fRec17[0];
			fVec7[0] = fTemp17 + fTemp16 + fTemp15;
			fRec9[0] = fTemp15 + fTemp16 + 0.995 * fRec9[1] + fTemp17 - fVec7[1];
			output1[i0] = FAUSTFLOAT(fSlow9 * fRec9[0]);
			fRec6[1] = fRec6[0];
			fVec0[1] = fVec0[0];
			fRec5[1] = fRec5[0];
			fVec1[1] = fVec1[0];
			fRec4[1] = fRec4[0];
			fRec3[1] = fRec3[0];
			fVec2[1] = fVec2[0];
			fRec2[1] = fRec2[0];
			fRec1[2] = fRec1[1];
			fRec1[1] = fRec1[0];
			fRec7[1] = fRec7[0];
			fRec8[1] = fRec8[0];
			fVec3[1] = fVec3[0];
			fRec0[1] = fRec0[0];
			fRec15[1] = fRec15[0];
			fVec4[1] = fVec4[0];
			fRec14[1] = fRec14[0];
			fVec5[1] = fVec5[0];
			fRec13[1] = fRec13[0];
			fRec12[1] = fRec12[0];
			fVec6[1] = fVec6[0];
			fRec11[1] = fRec11[0];
			fRec10[2] = fRec10[1];
			fRec10[1] = fRec10[0];
			fRec16[1] = fRec16[0];
			fRec17[1] = fRec17[0];
			fVec7[1] = fVec7[0];
			fRec9[1] = fRec9[0];
		}
	}

};

static const Knob kFuzz[] { { "sustain", "Sustain", 0.0f, 1.0f, 0.6f, 0, "%", 0, nullptr }, { "tone", "Tone", 0.0f, 1.0f, 0.5f, 0, "%", 0, nullptr }, { "scoop", "Scoop", 0.0f, 1.0f, 0.5f, 0, "%", 0, nullptr }, { "gate", "Starve", 0.0f, 1.0f, 0.0f, 0, "%", 0, nullptr }, { "level", "Level", -24.0f, 12.0f, -6.0f, 0, "dB", 0, nullptr } };

// ---------------- Wah
/* ------------------------------------------------------------
name: "faust_Wah"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxWah -es 1 -mcd 16 -mdd 1024 -mdy 33 -double -ftz 0
------------------------------------------------------------ */







class FxWahSIG0 {
	
  private:
	
	int iVec1[2];
	int iRec1[2];
	
  public:
	
	int getNumInputsFxWahSIG0() {
		return 0;
	}
	int getNumOutputsFxWahSIG0() {
		return 1;
	}
	
	void instanceInitFxWahSIG0(int sample_rate) {
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			iVec1[l1] = 0;
		}
		for (int l2 = 0; l2 < 2; l2 = l2 + 1) {
			iRec1[l2] = 0;
		}
	}
	
	void fillFxWahSIG0(int count, double* table) {
		for (int i1 = 0; i1 < count; i1 = i1 + 1) {
			iVec1[0] = 1;
			iRec1[0] = (iVec1[1] + iRec1[1]) % 65536;
			table[i1] = std::sin(9.587379924285257e-05 * double(iRec1[0]));
			iVec1[1] = iVec1[0];
			iRec1[1] = iRec1[0];
		}
	}

};

static FxWahSIG0* newFxWahSIG0() { return (FxWahSIG0*)new FxWahSIG0(); }
static void deleteFxWahSIG0(FxWahSIG0* dsp) { delete dsp; }

static double ftbl0FxWahSIG0[65536];
static double FxWah_faustpower2_f(double value) {
	return value * value;
}

class FxWah : public dsp {
	
 private:
	
	FAUSTFLOAT fHslider0;
	int iVec0[2];
	int fSampleRate;
	double fConst1;
	FAUSTFLOAT fHslider1;
	FAUSTFLOAT fHslider2;
	double fConst2;
	double fRec2[2];
	double fConst3;
	double fConst4;
	double fRec3[2];
	FAUSTFLOAT fHslider3;
	FAUSTFLOAT fHslider4;
	FAUSTFLOAT fHslider5;
	double fConst5;
	double fRec0[2];
	double fConst6;
	double fRec4[3];
	double fRec5[3];
	double fConst8;
	double fConst10;
	double fConst12;
	double fRec6[3];
	double fConst13;
	double fConst14;
	double fRec7[3];
	double fRec8[3];
	double fRec9[3];
	double fRec10[3];
	double fRec11[3];
	double fRec12[3];
	double fRec13[3];
	
 public:
	FxWah() {}

	void metadata(Meta* m) { 
		m->declare("analyzers.lib/amp_follower_ar:author", "Jonatan Liljedahl, revised by Romain Michon");
		m->declare("analyzers.lib/name", "Faust Analyzer Library");
		m->declare("analyzers.lib/version", "1.2.0");
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/tabulateNd", "Copyright (C) 2023 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/version", "1.12.0");
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxWah -es 1 -mcd 16 -mdd 1024 -mdy 33 -double -ftz 0");
		m->declare("filename", "faust_Wah.dsp");
		m->declare("filters.lib/fir:author", "Julius O. Smith III");
		m->declare("filters.lib/fir:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/fir:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/iir:author", "Julius O. Smith III");
		m->declare("filters.lib/iir:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/iir:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/lowpass0_highpass1", "MIT-style STK-4.3 license");
		m->declare("filters.lib/lowpass0_highpass1:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/name", "Faust Filters Library");
		m->declare("filters.lib/resonbp:author", "Julius O. Smith III");
		m->declare("filters.lib/resonbp:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/resonbp:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf2:author", "Julius O. Smith III");
		m->declare("filters.lib/tf2:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf2:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf2s:author", "Julius O. Smith III");
		m->declare("filters.lib/tf2s:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf2s:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/version", "1.3.0");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("name", "faust_Wah");
		m->declare("oscillators.lib/name", "Faust Oscillator Library");
		m->declare("oscillators.lib/version", "1.5.0");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
		m->declare("signals.lib/name", "Faust Signal Routing Library");
		m->declare("signals.lib/onePoleSwitching:author", "Jonatan Liljedahl, revised by Dario Sanfilippo");
		m->declare("signals.lib/onePoleSwitching:licence", "STK-4.3");
		m->declare("signals.lib/version", "1.5.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
		FxWahSIG0* sig0 = newFxWahSIG0();
		sig0->instanceInitFxWahSIG0(sample_rate);
		sig0->fillFxWahSIG0(65536, ftbl0FxWahSIG0);
		deleteFxWahSIG0(sig0);
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		double fConst0 = std::min<double>(1.92e+05, std::max<double>(1.0, double(fSampleRate)));
		fConst1 = std::exp(-(125.0 / fConst0));
		fConst2 = 1.0 / fConst0;
		fConst3 = std::exp(-(5.555555555555555 / fConst0));
		fConst4 = std::exp(-(2.5e+02 / fConst0));
		fConst5 = 1.0 - fConst1;
		fConst6 = 1319.4689145077132 / fConst0;
		double fConst7 = std::tan(8168.140899333462 / fConst0);
		fConst8 = 2.0 * (1.0 - 1.0 / FxWah_faustpower2_f(fConst7));
		double fConst9 = 1.0 / fConst7;
		fConst10 = (fConst9 + -0.1111111111111111) / fConst7 + 1.0;
		double fConst11 = (fConst9 + 0.1111111111111111) / fConst7 + 1.0;
		fConst12 = 1.0 / fConst11;
		fConst13 = 0.35 / (fConst7 * fConst11);
		fConst14 = 3.141592653589793 / fConst0;
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(0.0);
		fHslider1 = FAUSTFLOAT(1.0);
		fHslider2 = FAUSTFLOAT(1.5);
		fHslider3 = FAUSTFLOAT(0.5);
		fHslider4 = FAUSTFLOAT(0.5);
		fHslider5 = FAUSTFLOAT(0.8);
	}
	
	virtual void instanceClear() {
		for (int l0 = 0; l0 < 2; l0 = l0 + 1) {
			iVec0[l0] = 0;
		}
		for (int l3 = 0; l3 < 2; l3 = l3 + 1) {
			fRec2[l3] = 0.0;
		}
		for (int l4 = 0; l4 < 2; l4 = l4 + 1) {
			fRec3[l4] = 0.0;
		}
		for (int l5 = 0; l5 < 2; l5 = l5 + 1) {
			fRec0[l5] = 0.0;
		}
		for (int l6 = 0; l6 < 3; l6 = l6 + 1) {
			fRec4[l6] = 0.0;
		}
		for (int l7 = 0; l7 < 3; l7 = l7 + 1) {
			fRec5[l7] = 0.0;
		}
		for (int l8 = 0; l8 < 3; l8 = l8 + 1) {
			fRec6[l8] = 0.0;
		}
		for (int l9 = 0; l9 < 3; l9 = l9 + 1) {
			fRec7[l9] = 0.0;
		}
		for (int l10 = 0; l10 < 3; l10 = l10 + 1) {
			fRec8[l10] = 0.0;
		}
		for (int l11 = 0; l11 < 3; l11 = l11 + 1) {
			fRec9[l11] = 0.0;
		}
		for (int l12 = 0; l12 < 3; l12 = l12 + 1) {
			fRec10[l12] = 0.0;
		}
		for (int l13 = 0; l13 < 3; l13 = l13 + 1) {
			fRec11[l13] = 0.0;
		}
		for (int l14 = 0; l14 < 3; l14 = l14 + 1) {
			fRec12[l14] = 0.0;
		}
		for (int l15 = 0; l15 < 3; l15 = l15 + 1) {
			fRec13[l15] = 0.0;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxWah* clone() {
		return new FxWah();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Wah");
		ui_interface->addHorizontalSlider("mode", &fHslider1, FAUSTFLOAT(1.0), FAUSTFLOAT(0.0), FAUSTFLOAT(2.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("pedal", &fHslider4, FAUSTFLOAT(0.5), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("range", &fHslider5, FAUSTFLOAT(0.8), FAUSTFLOAT(0.2), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("rate", &fHslider2, FAUSTFLOAT(1.5), FAUSTFLOAT(0.1), FAUSTFLOAT(1e+01), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("touch", &fHslider3, FAUSTFLOAT(0.5), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("voice", &fHslider0, FAUSTFLOAT(0.0), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		int iSlow0 = int(double(fHslider0));
		int iSlow1 = int(double(fHslider1));
		int iSlow2 = iSlow1 == 0;
		int iSlow3 = iSlow1 == 1;
		double fSlow4 = fConst2 * double(fHslider2);
		double fSlow5 = std::pow(1e+01, 1.8 * double(fHslider3));
		double fSlow6 = double(fHslider4);
		double fSlow7 = fConst5 * double(fHslider5);
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			iVec0[0] = 1;
			double fTemp0 = ((1 - iVec0[1]) ? 0.0 : fSlow4 + fRec2[1]);
			fRec2[0] = fTemp0 - std::floor(fTemp0);
			double fTemp1 = double(input1[i0]);
			double fTemp2 = double(input0[i0]);
			double fTemp3 = std::fabs(0.5 * (fTemp2 + fTemp1));
			double fTemp4 = ((fTemp3 > fRec3[1]) ? fConst4 : fConst3);
			fRec3[0] = fTemp3 * (1.0 - fTemp4) + fRec3[1] * fTemp4;
			fRec0[0] = fSlow7 * ((iSlow2) ? fSlow6 : ((iSlow3) ? std::min<double>(1.0, fSlow5 * fRec3[0]) : 0.5 * (ftbl0FxWahSIG0[std::max<int>(0, std::min<int>(int(65536.0 * fRec2[0]), 65535))] + 1.0))) + fConst1 * fRec0[1];
			double fTemp5 = std::tan(fConst6 * std::pow(2.0, 2.35 * fRec0[0]));
			double fTemp6 = 1.0 / fTemp5;
			double fTemp7 = (fTemp6 + 1.414213562373095) / fTemp5 + 1.0;
			double fTemp8 = 1.0 - 1.0 / FxWah_faustpower2_f(fTemp5);
			double fTemp9 = (fTemp6 + -1.414213562373095) / fTemp5 + 1.0;
			fRec4[0] = fTemp2 - (fRec4[2] * fTemp9 + 2.0 * fTemp8 * fRec4[1]) / fTemp7;
			double fTemp10 = 1.0 / (6.5 - 3.5 * fRec0[0]);
			double fTemp11 = (fTemp10 + fTemp6) / fTemp5 + 1.0;
			double fTemp12 = fTemp5 * fTemp11;
			double fTemp13 = (fTemp6 - fTemp10) / fTemp5 + 1.0;
			fRec5[0] = fTemp2 - (fRec5[2] * fTemp13 + 2.0 * fRec5[1] * fTemp8) / fTemp11;
			double fTemp14 = 0.6 * fRec0[0] + 0.8;
			fRec6[0] = fTemp2 - fConst12 * (fConst10 * fRec6[2] + fConst8 * fRec6[1]);
			double fTemp15 = std::tan(fConst14 * (1.7e+03 * fRec0[0] + 9e+02));
			double fTemp16 = 1.0 / fTemp15;
			double fTemp17 = (fTemp16 + 0.09090909090909091) / fTemp15 + 1.0;
			double fTemp18 = fTemp15 * fTemp17;
			double fTemp19 = 1.0 - 1.0 / FxWah_faustpower2_f(fTemp15);
			double fTemp20 = (fTemp16 + -0.09090909090909091) / fTemp15 + 1.0;
			fRec7[0] = fTemp2 - (fRec7[2] * fTemp20 + 2.0 * fRec7[1] * fTemp19) / fTemp17;
			double fTemp21 = std::tan(fConst14 * (7e+02 * fRec0[0] + 3e+02));
			double fTemp22 = 1.0 / fTemp21;
			double fTemp23 = (fTemp22 + 0.1111111111111111) / fTemp21 + 1.0;
			double fTemp24 = fTemp21 * fTemp23;
			double fTemp25 = 1.0 - 1.0 / FxWah_faustpower2_f(fTemp21);
			double fTemp26 = (fTemp22 + -0.1111111111111111) / fTemp21 + 1.0;
			fRec8[0] = fTemp2 - (fRec8[2] * fTemp26 + 2.0 * fRec8[1] * fTemp25) / fTemp23;
			output0[i0] = FAUSTFLOAT(((iSlow0) ? 1.6 * ((fRec8[0] - fRec8[2]) / fTemp24 + 0.8 * ((fRec7[0] - fRec7[2]) / fTemp18) + fConst13 * (fRec6[0] - fRec6[2])) : fTemp14 * (fRec5[0] - fRec5[2]) / fTemp12 + 0.1 * ((fRec4[2] + fRec4[0] + 2.0 * fRec4[1]) / fTemp7)));
			fRec9[0] = fTemp1 - (fTemp9 * fRec9[2] + 2.0 * fTemp8 * fRec9[1]) / fTemp7;
			fRec10[0] = fTemp1 - (fTemp13 * fRec10[2] + 2.0 * fTemp8 * fRec10[1]) / fTemp11;
			fRec11[0] = fTemp1 - fConst12 * (fConst10 * fRec11[2] + fConst8 * fRec11[1]);
			fRec12[0] = fTemp1 - (fTemp20 * fRec12[2] + 2.0 * fTemp19 * fRec12[1]) / fTemp17;
			fRec13[0] = fTemp1 - (fTemp26 * fRec13[2] + 2.0 * fTemp25 * fRec13[1]) / fTemp23;
			output1[i0] = FAUSTFLOAT(((iSlow0) ? 1.6 * ((fRec13[0] - fRec13[2]) / fTemp24 + 0.8 * ((fRec12[0] - fRec12[2]) / fTemp18) + fConst13 * (fRec11[0] - fRec11[2])) : fTemp14 * (fRec10[0] - fRec10[2]) / fTemp12 + 0.1 * ((fRec9[2] + fRec9[0] + 2.0 * fRec9[1]) / fTemp7)));
			iVec0[1] = iVec0[0];
			fRec2[1] = fRec2[0];
			fRec3[1] = fRec3[0];
			fRec0[1] = fRec0[0];
			fRec4[2] = fRec4[1];
			fRec4[1] = fRec4[0];
			fRec5[2] = fRec5[1];
			fRec5[1] = fRec5[0];
			fRec6[2] = fRec6[1];
			fRec6[1] = fRec6[0];
			fRec7[2] = fRec7[1];
			fRec7[1] = fRec7[0];
			fRec8[2] = fRec8[1];
			fRec8[1] = fRec8[0];
			fRec9[2] = fRec9[1];
			fRec9[1] = fRec9[0];
			fRec10[2] = fRec10[1];
			fRec10[1] = fRec10[0];
			fRec11[2] = fRec11[1];
			fRec11[1] = fRec11[0];
			fRec12[2] = fRec12[1];
			fRec12[1] = fRec12[0];
			fRec13[2] = fRec13[1];
			fRec13[1] = fRec13[0];
		}
	}

};

static const char* const nWah_mode[] { "Pedal", "Touch", "Itself" };
static const char* const nWah_voice[] { "Classic", "Vowel" };
static const Knob kWah[] { { "mode", "Moves by", 0.0f, 2.0f, 1.0f, 2, "", 3, nWah_mode }, { "pedal", "Pedal", 0.0f, 1.0f, 0.5f, 0, "%", 0, nullptr }, { "touch", "Sense", 0.0f, 1.0f, 0.5f, 0, "%", 0, nullptr }, { "rate", "Rate", 0.1f, 10.0f, 1.5f, 1, "Hz", 0, nullptr }, { "voice", "Kind", 0.0f, 1.0f, 0.0f, 2, "", 2, nWah_voice }, { "range", "Range", 0.2f, 1.0f, 0.8f, 0, "%", 0, nullptr } };

// ---------------- Octaver
/* ------------------------------------------------------------
name: "faust_Octaver"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxOctaver -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0
------------------------------------------------------------ */







static float FxOctaver_faustpower2_f(float value) {
	return value * value;
}

class FxOctaver : public dsp {
	
 private:
	
	int fSampleRate;
	float fConst2;
	float fConst4;
	float fConst5;
	float fVec0[2];
	float fConst7;
	float fConst8;
	float fRec1[2];
	float fRec0[3];
	FAUSTFLOAT fHslider0;
	FAUSTFLOAT fHslider1;
	float fConst9;
	float fConst10;
	float fConst12;
	float fConst14;
	float fConst15;
	float fConst17;
	float fConst19;
	float fConst20;
	float fRec11[3];
	float fVec1[2];
	float fConst21;
	float fConst22;
	float fRec10[2];
	float fRec9[3];
	float fVec2[2];
	float fRec8[2];
	float fConst23;
	float fConst24;
	float fRec7[2];
	int iRec6[2];
	int iRec5[2];
	int iRec4[2];
	float fConst25;
	float fRec3[2];
	FAUSTFLOAT fHslider2;
	float fConst26;
	float fConst27;
	float fRec12[2];
	FAUSTFLOAT fHslider3;
	float fRec2[3];
	FAUSTFLOAT fHslider4;
	float fVec3[2];
	float fRec14[2];
	float fRec13[3];
	float fRec24[3];
	float fVec4[2];
	float fRec23[2];
	float fRec22[3];
	float fVec5[2];
	float fRec21[2];
	float fRec20[2];
	int iRec19[2];
	int iRec18[2];
	int iRec17[2];
	float fRec16[2];
	float fRec25[2];
	float fRec15[3];
	
 public:
	FxOctaver() {}

	void metadata(Meta* m) { 
		m->declare("analyzers.lib/amp_follower_ar:author", "Jonatan Liljedahl, revised by Romain Michon");
		m->declare("analyzers.lib/name", "Faust Analyzer Library");
		m->declare("analyzers.lib/version", "1.2.0");
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/tabulateNd", "Copyright (C) 2023 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/version", "1.12.0");
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxOctaver -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0");
		m->declare("filename", "faust_Octaver.dsp");
		m->declare("filters.lib/dcblocker:author", "Julius O. Smith III");
		m->declare("filters.lib/dcblocker:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/dcblocker:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/dcblockerat:author", "Julius O. Smith III");
		m->declare("filters.lib/dcblockerat:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/dcblockerat:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/fir:author", "Julius O. Smith III");
		m->declare("filters.lib/fir:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/fir:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/iir:author", "Julius O. Smith III");
		m->declare("filters.lib/iir:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/iir:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/lowpass0_highpass1", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass0_highpass1:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/name", "Faust Filters Library");
		m->declare("filters.lib/pole:author", "Julius O. Smith III");
		m->declare("filters.lib/pole:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/pole:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf1:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf1s:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1s:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1s:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf2:author", "Julius O. Smith III");
		m->declare("filters.lib/tf2:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf2:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf2s:author", "Julius O. Smith III");
		m->declare("filters.lib/tf2s:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf2s:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/version", "1.3.0");
		m->declare("filters.lib/zero:author", "Julius O. Smith III");
		m->declare("filters.lib/zero:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/zero:license", "MIT-style STK-4.3 license");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("name", "faust_Octaver");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
		m->declare("signals.lib/name", "Faust Signal Routing Library");
		m->declare("signals.lib/onePoleSwitching:author", "Jonatan Liljedahl, revised by Dario Sanfilippo");
		m->declare("signals.lib/onePoleSwitching:licence", "STK-4.3");
		m->declare("signals.lib/version", "1.5.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		float fConst0 = std::min<float>(1.92e+05f, std::max<float>(1.0f, float(fSampleRate)));
		float fConst1 = std::tan(14137.167f / fConst0);
		fConst2 = 2.0f * (1.0f - 1.0f / FxOctaver_faustpower2_f(fConst1));
		float fConst3 = 1.0f / fConst1;
		fConst4 = (fConst3 + -1.4142135f) / fConst1 + 1.0f;
		fConst5 = 1.0f / ((fConst3 + 1.4142135f) / fConst1 + 1.0f);
		float fConst6 = 188.49556f / fConst0;
		fConst7 = 1.0f - fConst6;
		fConst8 = 1.0f / (fConst6 + 1.0f);
		fConst9 = 3.1415927f / fConst0;
		fConst10 = std::exp(-(1666.6666f / fConst0));
		float fConst11 = std::tan(816.8141f / fConst0);
		fConst12 = 2.0f * (1.0f - 1.0f / FxOctaver_faustpower2_f(fConst11));
		float fConst13 = 1.0f / fConst11;
		fConst14 = (fConst13 + -1.0f) / fConst11 + 1.0f;
		fConst15 = 1.0f / ((fConst13 + 1.0f) / fConst11 + 1.0f);
		float fConst16 = std::tan(2827.4333f / fConst0);
		fConst17 = 2.0f * (1.0f - 1.0f / FxOctaver_faustpower2_f(fConst16));
		float fConst18 = 1.0f / fConst16;
		fConst19 = (fConst18 + -1.4142135f) / fConst16 + 1.0f;
		fConst20 = 1.0f / ((fConst18 + 1.4142135f) / fConst16 + 1.0f);
		fConst21 = 1.0f - fConst13;
		fConst22 = 1.0f / (fConst13 + 1.0f);
		fConst23 = std::exp(-(8.333333f / fConst0));
		fConst24 = std::exp(-(5e+02f / fConst0));
		fConst25 = 1.0f - fConst10;
		fConst26 = std::exp(-(2.5e+03f / fConst0));
		fConst27 = 1.0f - fConst26;
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(0.0f);
		fHslider1 = FAUSTFLOAT(7e+02f);
		fHslider2 = FAUSTFLOAT(0.0f);
		fHslider3 = FAUSTFLOAT(0.7f);
		fHslider4 = FAUSTFLOAT(0.8f);
	}
	
	virtual void instanceClear() {
		for (int l0 = 0; l0 < 2; l0 = l0 + 1) {
			fVec0[l0] = 0.0f;
		}
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			fRec1[l1] = 0.0f;
		}
		for (int l2 = 0; l2 < 3; l2 = l2 + 1) {
			fRec0[l2] = 0.0f;
		}
		for (int l3 = 0; l3 < 3; l3 = l3 + 1) {
			fRec11[l3] = 0.0f;
		}
		for (int l4 = 0; l4 < 2; l4 = l4 + 1) {
			fVec1[l4] = 0.0f;
		}
		for (int l5 = 0; l5 < 2; l5 = l5 + 1) {
			fRec10[l5] = 0.0f;
		}
		for (int l6 = 0; l6 < 3; l6 = l6 + 1) {
			fRec9[l6] = 0.0f;
		}
		for (int l7 = 0; l7 < 2; l7 = l7 + 1) {
			fVec2[l7] = 0.0f;
		}
		for (int l8 = 0; l8 < 2; l8 = l8 + 1) {
			fRec8[l8] = 0.0f;
		}
		for (int l9 = 0; l9 < 2; l9 = l9 + 1) {
			fRec7[l9] = 0.0f;
		}
		for (int l10 = 0; l10 < 2; l10 = l10 + 1) {
			iRec6[l10] = 0;
		}
		for (int l11 = 0; l11 < 2; l11 = l11 + 1) {
			iRec5[l11] = 0;
		}
		for (int l12 = 0; l12 < 2; l12 = l12 + 1) {
			iRec4[l12] = 0;
		}
		for (int l13 = 0; l13 < 2; l13 = l13 + 1) {
			fRec3[l13] = 0.0f;
		}
		for (int l14 = 0; l14 < 2; l14 = l14 + 1) {
			fRec12[l14] = 0.0f;
		}
		for (int l15 = 0; l15 < 3; l15 = l15 + 1) {
			fRec2[l15] = 0.0f;
		}
		for (int l16 = 0; l16 < 2; l16 = l16 + 1) {
			fVec3[l16] = 0.0f;
		}
		for (int l17 = 0; l17 < 2; l17 = l17 + 1) {
			fRec14[l17] = 0.0f;
		}
		for (int l18 = 0; l18 < 3; l18 = l18 + 1) {
			fRec13[l18] = 0.0f;
		}
		for (int l19 = 0; l19 < 3; l19 = l19 + 1) {
			fRec24[l19] = 0.0f;
		}
		for (int l20 = 0; l20 < 2; l20 = l20 + 1) {
			fVec4[l20] = 0.0f;
		}
		for (int l21 = 0; l21 < 2; l21 = l21 + 1) {
			fRec23[l21] = 0.0f;
		}
		for (int l22 = 0; l22 < 3; l22 = l22 + 1) {
			fRec22[l22] = 0.0f;
		}
		for (int l23 = 0; l23 < 2; l23 = l23 + 1) {
			fVec5[l23] = 0.0f;
		}
		for (int l24 = 0; l24 < 2; l24 = l24 + 1) {
			fRec21[l24] = 0.0f;
		}
		for (int l25 = 0; l25 < 2; l25 = l25 + 1) {
			fRec20[l25] = 0.0f;
		}
		for (int l26 = 0; l26 < 2; l26 = l26 + 1) {
			iRec19[l26] = 0;
		}
		for (int l27 = 0; l27 < 2; l27 = l27 + 1) {
			iRec18[l27] = 0;
		}
		for (int l28 = 0; l28 < 2; l28 = l28 + 1) {
			iRec17[l28] = 0;
		}
		for (int l29 = 0; l29 < 2; l29 = l29 + 1) {
			fRec16[l29] = 0.0f;
		}
		for (int l30 = 0; l30 < 2; l30 = l30 + 1) {
			fRec25[l30] = 0.0f;
		}
		for (int l31 = 0; l31 < 3; l31 = l31 + 1) {
			fRec15[l31] = 0.0f;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxOctaver* clone() {
		return new FxOctaver();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Octaver");
		ui_interface->addHorizontalSlider("down1", &fHslider3, FAUSTFLOAT(0.7f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("down2", &fHslider2, FAUSTFLOAT(0.0f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("dry", &fHslider4, FAUSTFLOAT(0.8f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("tone", &fHslider1, FAUSTFLOAT(7e+02f), FAUSTFLOAT(1e+02f), FAUSTFLOAT(3e+03f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("up", &fHslider0, FAUSTFLOAT(0.0f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		float fSlow0 = fConst5 * float(fHslider0);
		float fSlow1 = std::tan(fConst9 * float(fHslider1));
		float fSlow2 = 2.0f * (1.0f - 1.0f / FxOctaver_faustpower2_f(fSlow1));
		float fSlow3 = 1.0f / fSlow1;
		float fSlow4 = (fSlow3 + -1.4142135f) / fSlow1 + 1.0f;
		float fSlow5 = (fSlow3 + 1.4142135f) / fSlow1 + 1.0f;
		float fSlow6 = 1.0f / fSlow5;
		float fSlow7 = float(fHslider2);
		float fSlow8 = float(fHslider3);
		float fSlow9 = 1.6f / fSlow5;
		float fSlow10 = float(fHslider4);
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			float fTemp0 = float(input0[i0]);
			float fTemp1 = std::fabs(fTemp0);
			fVec0[0] = fTemp1;
			fRec1[0] = fConst8 * (fConst7 * fRec1[1] + 2.0f * (fTemp1 - fVec0[1]));
			fRec0[0] = fRec1[0] - fConst5 * (fConst4 * fRec0[2] + fConst2 * fRec0[1]);
			fRec11[0] = fTemp0 - fConst20 * (fConst19 * fRec11[2] + fConst17 * fRec11[1]);
			float fTemp2 = fRec11[2] + fRec11[0] + 2.0f * fRec11[1];
			fVec1[0] = fTemp2;
			fRec10[0] = -(fConst22 * (fConst21 * fRec10[1] - fConst20 * (fTemp2 + fVec1[1])));
			fRec9[0] = fRec10[0] - fConst15 * (fConst14 * fRec9[2] + fConst12 * fRec9[1]);
			float fTemp3 = fRec9[2] + fRec9[0] + 2.0f * fRec9[1];
			fVec2[0] = fTemp3;
			fRec8[0] = 0.995f * fRec8[1] + fConst15 * (fTemp3 - fVec2[1]);
			float fTemp4 = std::fabs(fRec8[0]);
			float fTemp5 = ((fTemp4 > fRec7[1]) ? fConst24 : fConst23);
			fRec7[0] = fTemp4 * (1.0f - fTemp5) + fRec7[1] * fTemp5;
			float fTemp6 = 0.25f * fRec7[0];
			int iTemp7 = (fRec8[0] > fTemp6) - (fRec8[0] < -fTemp6);
			iRec6[0] = ((iTemp7 > 0) ? 1 : ((iTemp7 < 0) ? 0 : iRec6[1]));
			iRec5[0] = (((float(iRec6[0]) > 0.5f) & (float(iRec6[1]) <= 0.5f)) ? 1 - iRec5[1] : iRec5[1]);
			iRec4[0] = (((float(iRec5[0]) > 0.5f) & (float(iRec5[1]) <= 0.5f)) ? 1 - iRec4[1] : iRec4[1]);
			fRec3[0] = fConst25 * float(2 * iRec4[0] + -1) + fConst10 * fRec3[1];
			fRec12[0] = fConst27 * float(2 * iRec5[0] + -1) + fConst26 * fRec12[1];
			fRec2[0] = fConst20 * fTemp2 * (fSlow8 * fRec12[0] + fSlow7 * fRec3[0]) - fSlow6 * (fSlow4 * fRec2[2] + fSlow2 * fRec2[1]);
			output0[i0] = FAUSTFLOAT(fSlow10 * fTemp0 + fSlow9 * (fRec2[2] + fRec2[0] + 2.0f * fRec2[1]) + fSlow0 * (fRec0[2] + fRec0[0] + 2.0f * fRec0[1]));
			float fTemp8 = float(input1[i0]);
			float fTemp9 = std::fabs(fTemp8);
			fVec3[0] = fTemp9;
			fRec14[0] = fConst8 * (fConst7 * fRec14[1] + 2.0f * (fTemp9 - fVec3[1]));
			fRec13[0] = fRec14[0] - fConst5 * (fConst4 * fRec13[2] + fConst2 * fRec13[1]);
			fRec24[0] = fTemp8 - fConst20 * (fConst19 * fRec24[2] + fConst17 * fRec24[1]);
			float fTemp10 = fRec24[2] + fRec24[0] + 2.0f * fRec24[1];
			fVec4[0] = fTemp10;
			fRec23[0] = -(fConst22 * (fConst21 * fRec23[1] - fConst20 * (fTemp10 + fVec4[1])));
			fRec22[0] = fRec23[0] - fConst15 * (fConst14 * fRec22[2] + fConst12 * fRec22[1]);
			float fTemp11 = fRec22[2] + fRec22[0] + 2.0f * fRec22[1];
			fVec5[0] = fTemp11;
			fRec21[0] = 0.995f * fRec21[1] + fConst15 * (fTemp11 - fVec5[1]);
			float fTemp12 = std::fabs(fRec21[0]);
			float fTemp13 = ((fTemp12 > fRec20[1]) ? fConst24 : fConst23);
			fRec20[0] = fTemp12 * (1.0f - fTemp13) + fRec20[1] * fTemp13;
			float fTemp14 = 0.25f * fRec20[0];
			int iTemp15 = (fRec21[0] > fTemp14) - (fRec21[0] < -fTemp14);
			iRec19[0] = ((iTemp15 > 0) ? 1 : ((iTemp15 < 0) ? 0 : iRec19[1]));
			iRec18[0] = (((float(iRec19[0]) > 0.5f) & (float(iRec19[1]) <= 0.5f)) ? 1 - iRec18[1] : iRec18[1]);
			iRec17[0] = (((float(iRec18[0]) > 0.5f) & (float(iRec18[1]) <= 0.5f)) ? 1 - iRec17[1] : iRec17[1]);
			fRec16[0] = fConst25 * float(2 * iRec17[0] + -1) + fConst10 * fRec16[1];
			fRec25[0] = fConst27 * float(2 * iRec18[0] + -1) + fConst26 * fRec25[1];
			fRec15[0] = fConst20 * fTemp10 * (fSlow8 * fRec25[0] + fSlow7 * fRec16[0]) - fSlow6 * (fSlow4 * fRec15[2] + fSlow2 * fRec15[1]);
			output1[i0] = FAUSTFLOAT(fSlow10 * fTemp8 + fSlow9 * (fRec15[2] + fRec15[0] + 2.0f * fRec15[1]) + fSlow0 * (fRec13[2] + fRec13[0] + 2.0f * fRec13[1]));
			fVec0[1] = fVec0[0];
			fRec1[1] = fRec1[0];
			fRec0[2] = fRec0[1];
			fRec0[1] = fRec0[0];
			fRec11[2] = fRec11[1];
			fRec11[1] = fRec11[0];
			fVec1[1] = fVec1[0];
			fRec10[1] = fRec10[0];
			fRec9[2] = fRec9[1];
			fRec9[1] = fRec9[0];
			fVec2[1] = fVec2[0];
			fRec8[1] = fRec8[0];
			fRec7[1] = fRec7[0];
			iRec6[1] = iRec6[0];
			iRec5[1] = iRec5[0];
			iRec4[1] = iRec4[0];
			fRec3[1] = fRec3[0];
			fRec12[1] = fRec12[0];
			fRec2[2] = fRec2[1];
			fRec2[1] = fRec2[0];
			fVec3[1] = fVec3[0];
			fRec14[1] = fRec14[0];
			fRec13[2] = fRec13[1];
			fRec13[1] = fRec13[0];
			fRec24[2] = fRec24[1];
			fRec24[1] = fRec24[0];
			fVec4[1] = fVec4[0];
			fRec23[1] = fRec23[0];
			fRec22[2] = fRec22[1];
			fRec22[1] = fRec22[0];
			fVec5[1] = fVec5[0];
			fRec21[1] = fRec21[0];
			fRec20[1] = fRec20[0];
			iRec19[1] = iRec19[0];
			iRec18[1] = iRec18[0];
			iRec17[1] = iRec17[0];
			fRec16[1] = fRec16[0];
			fRec25[1] = fRec25[0];
			fRec15[2] = fRec15[1];
			fRec15[1] = fRec15[0];
		}
	}

};

static const Knob kOctaver[] { { "down1", "Octave down", 0.0f, 1.0f, 0.7f, 0, "%", 0, nullptr }, { "down2", "Two down", 0.0f, 1.0f, 0.0f, 0, "%", 0, nullptr }, { "up", "Octave up", 0.0f, 1.0f, 0.0f, 0, "%", 0, nullptr }, { "dry", "Dry", 0.0f, 1.0f, 0.8f, 0, "%", 0, nullptr }, { "tone", "Tone", 100.0f, 3000.0f, 700.0f, 1, "Hz", 0, nullptr } };

// ---------------- Rotary speaker
/* ------------------------------------------------------------
name: "faust_Rotary"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxRotary -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0
------------------------------------------------------------ */



/* link with : "" */




static float FxRotary_faustpower2_f(float value) {
	return value * value;
}

class FxRotary : public dsp {
	
 private:
	
	int iVec0[2];
	FAUSTFLOAT fHslider0;
	int fSampleRate;
	float fConst1;
	FAUSTFLOAT fHslider1;
	float fRec1[2];
	float fRec0[2];
	FAUSTFLOAT fHslider2;
	float fConst4;
	float fConst6;
	float fConst8;
	FAUSTFLOAT fHslider3;
	float fRec2[3];
	int IOTA0;
	float fVec1[128];
	float fConst9;
	FAUSTFLOAT fHslider4;
	float fConst10;
	float fRec5[2];
	float fRec4[2];
	float fVec2[256];
	float fConst11;
	float fVec3[2];
	float fConst12;
	float fConst14;
	float fConst15;
	float fRec3[2];
	float fVec4[2];
	float fRec6[2];
	
 public:
	FxRotary() {}

	void metadata(Meta* m) { 
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/tabulateNd", "Copyright (C) 2023 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/version", "1.12.0");
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxRotary -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0");
		m->declare("delays.lib/fdelay4:author", "Julius O. Smith III");
		m->declare("delays.lib/fdelayltv:author", "Julius O. Smith III");
		m->declare("delays.lib/name", "Faust Delay Library");
		m->declare("delays.lib/version", "1.1.0");
		m->declare("filename", "faust_Rotary.dsp");
		m->declare("filters.lib/fir:author", "Julius O. Smith III");
		m->declare("filters.lib/fir:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/fir:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/highpass:author", "Julius O. Smith III");
		m->declare("filters.lib/highpass:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/iir:author", "Julius O. Smith III");
		m->declare("filters.lib/iir:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/iir:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/lowpass0_highpass1", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass0_highpass1:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/name", "Faust Filters Library");
		m->declare("filters.lib/tf1:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf1s:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1s:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1s:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf2:author", "Julius O. Smith III");
		m->declare("filters.lib/tf2:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf2:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf2s:author", "Julius O. Smith III");
		m->declare("filters.lib/tf2s:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf2s:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/version", "1.3.0");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("name", "faust_Rotary");
		m->declare("oscillators.lib/name", "Faust Oscillator Library");
		m->declare("oscillators.lib/version", "1.5.0");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
		m->declare("signals.lib/name", "Faust Signal Routing Library");
		m->declare("signals.lib/version", "1.5.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		float fConst0 = std::min<float>(1.92e+05f, std::max<float>(1.0f, float(fSampleRate)));
		fConst1 = 1.0f / fConst0;
		float fConst2 = std::tan(2513.2742f / fConst0);
		float fConst3 = FxRotary_faustpower2_f(fConst2);
		fConst4 = 2.0f * (1.0f - 1.0f / fConst3);
		float fConst5 = 1.0f / fConst2;
		fConst6 = (fConst5 + -1.4142135f) / fConst2 + 1.0f;
		float fConst7 = (fConst5 + 1.4142135f) / fConst2 + 1.0f;
		fConst8 = 1.0f / fConst7;
		fConst9 = 0.0002f * fConst0;
		fConst10 = 2.2f / fConst7;
		fConst11 = 0.00038f * fConst0;
		fConst12 = 1.0f / (fConst3 * fConst7);
		float fConst13 = 1.0f / std::tan(20420.352f / fConst0);
		fConst14 = 1.0f - fConst13;
		fConst15 = 1.0f / (fConst13 + 1.0f);
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(1.6f);
		fHslider1 = FAUSTFLOAT(1.0f);
		fHslider2 = FAUSTFLOAT(0.8f);
		fHslider3 = FAUSTFLOAT(0.25f);
		fHslider4 = FAUSTFLOAT(0.5f);
	}
	
	virtual void instanceClear() {
		for (int l0 = 0; l0 < 2; l0 = l0 + 1) {
			iVec0[l0] = 0;
		}
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			fRec1[l1] = 0.0f;
		}
		for (int l2 = 0; l2 < 2; l2 = l2 + 1) {
			fRec0[l2] = 0.0f;
		}
		for (int l3 = 0; l3 < 3; l3 = l3 + 1) {
			fRec2[l3] = 0.0f;
		}
		IOTA0 = 0;
		for (int l4 = 0; l4 < 128; l4 = l4 + 1) {
			fVec1[l4] = 0.0f;
		}
		for (int l5 = 0; l5 < 2; l5 = l5 + 1) {
			fRec5[l5] = 0.0f;
		}
		for (int l6 = 0; l6 < 2; l6 = l6 + 1) {
			fRec4[l6] = 0.0f;
		}
		for (int l7 = 0; l7 < 256; l7 = l7 + 1) {
			fVec2[l7] = 0.0f;
		}
		for (int l8 = 0; l8 < 2; l8 = l8 + 1) {
			fVec3[l8] = 0.0f;
		}
		for (int l9 = 0; l9 < 2; l9 = l9 + 1) {
			fRec3[l9] = 0.0f;
		}
		for (int l10 = 0; l10 < 2; l10 = l10 + 1) {
			fVec4[l10] = 0.0f;
		}
		for (int l11 = 0; l11 < 2; l11 = l11 + 1) {
			fRec6[l11] = 0.0f;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxRotary* clone() {
		return new FxRotary();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Rotary");
		ui_interface->addHorizontalSlider("balance", &fHslider4, FAUSTFLOAT(0.5f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("drive", &fHslider3, FAUSTFLOAT(0.25f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("ramp", &fHslider0, FAUSTFLOAT(1.6f), FAUSTFLOAT(0.2f), FAUSTFLOAT(6.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("speed", &fHslider1, FAUSTFLOAT(1.0f), FAUSTFLOAT(0.0f), FAUSTFLOAT(2.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("width", &fHslider2, FAUSTFLOAT(0.8f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		float fSlow0 = float(fHslider0);
		float fSlow1 = 0.8f * fSlow0;
		int iSlow2 = std::fabs(fSlow1) < 1.1920929e-07f;
		float fSlow3 = ((iSlow2) ? 0.0f : std::exp(-(fConst1 / ((iSlow2) ? 1.0f : fSlow1))));
		int iSlow4 = int(float(fHslider1));
		int iSlow5 = iSlow4 == 0;
		int iSlow6 = iSlow4 == 1;
		float fSlow7 = ((iSlow5) ? 0.0f : ((iSlow6) ? 0.66f : 5.7f)) * (1.0f - fSlow3);
		float fSlow8 = 0.25f * float(fHslider2);
		float fSlow9 = float(fHslider3);
		float fSlow10 = 0.5f * (7.0f * fSlow9 + 1.0f);
		float fSlow11 = 1.0f / (2.0f * fSlow9 + 1.0f);
		float fSlow12 = float(fHslider4);
		float fSlow13 = fConst10 * fSlow12;
		float fSlow14 = 0.25f * fSlow0;
		int iSlow15 = std::fabs(fSlow14) < 1.1920929e-07f;
		float fSlow16 = ((iSlow15) ? 0.0f : std::exp(-(fConst1 / ((iSlow15) ? 1.0f : fSlow14))));
		float fSlow17 = ((iSlow5) ? 0.0f : ((iSlow6) ? 0.8f : 6.6f)) * (1.0f - fSlow16);
		float fSlow18 = 2.4f * (1.0f - fSlow12);
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			iVec0[0] = 1;
			int iTemp0 = 1 - iVec0[1];
			fRec1[0] = fSlow7 + fSlow3 * fRec1[1];
			float fTemp1 = ((iTemp0) ? 0.0f : fRec0[1] + fConst1 * fRec1[0]);
			fRec0[0] = fTemp1 - std::floor(fTemp1);
			float fTemp2 = std::cos(6.2831855f * (fSlow8 - fRec0[0]));
			fRec2[0] = fSlow11 * tanhf(fSlow10 * (float(input0[i0]) + float(input1[i0]))) - fConst8 * (fConst6 * fRec2[2] + fConst4 * fRec2[1]);
			float fTemp3 = 2.0f * fRec2[1];
			float fTemp4 = fRec2[2] + fRec2[0] + fTemp3;
			fVec1[IOTA0 & 127] = fTemp4;
			float fTemp5 = fConst9 * (fTemp2 + 1.0f);
			float fTemp6 = fTemp5 + 38.500004f;
			int iTemp7 = int(fTemp6);
			float fTemp8 = std::floor(fTemp6);
			float fTemp9 = fTemp5 + (37.0f - fTemp8);
			float fTemp10 = fTemp5 + (38.0f - fTemp8);
			float fTemp11 = fTemp5 + (39.0f - fTemp8);
			float fTemp12 = fTemp5 + (4e+01f - fTemp8);
			float fTemp13 = fTemp12 * fTemp11;
			float fTemp14 = fTemp13 * fTemp10;
			fRec5[0] = fSlow17 + fSlow16 * fRec5[1];
			float fTemp15 = ((iTemp0) ? 0.0f : fRec4[1] + fConst1 * fRec5[0]);
			fRec4[0] = fTemp15 - std::floor(fTemp15);
			float fTemp16 = std::cos(6.2831855f * (fSlow8 + fRec4[0]));
			float fTemp17 = fRec2[2] + (fRec2[0] - fTemp3);
			fVec2[IOTA0 & 255] = fTemp17;
			float fTemp18 = fConst11 * (fTemp16 + 1.0f);
			float fTemp19 = fTemp18 + 38.500004f;
			int iTemp20 = int(fTemp19);
			float fTemp21 = std::floor(fTemp19);
			float fTemp22 = fTemp18 + (37.0f - fTemp21);
			float fTemp23 = fTemp18 + (38.0f - fTemp21);
			float fTemp24 = fTemp18 + (39.0f - fTemp21);
			float fTemp25 = fTemp18 + (4e+01f - fTemp21);
			float fTemp26 = fTemp25 * fTemp24;
			float fTemp27 = fTemp26 * fTemp23;
			float fTemp28 = ((fTemp18 + (36.0f - fTemp21)) * (fTemp22 * (fTemp23 * (0.041666668f * fVec2[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp20))) & 255] * fTemp24 - 0.16666667f * fTemp25 * fVec2[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp20 + 1))) & 255]) + 0.25f * fTemp26 * fVec2[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp20 + 2))) & 255]) - 0.16666667f * fTemp27 * fVec2[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp20 + 3))) & 255]) + 0.041666668f * fTemp27 * fTemp22 * fVec2[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp20 + 4))) & 255]) * (1.0f - 0.275f * (1.0f - fTemp16));
			fVec3[0] = fTemp28;
			fRec3[0] = -(fConst15 * (fConst14 * fRec3[1] - fConst12 * (fTemp28 + fVec3[1])));
			output0[i0] = FAUSTFLOAT(fSlow18 * fRec3[0] + fSlow13 * ((fTemp5 + (36.0f - fTemp8)) * (fTemp9 * (fTemp10 * (0.041666668f * fVec1[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp7))) & 127] * fTemp11 - 0.16666667f * fTemp12 * fVec1[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp7 + 1))) & 127]) + 0.25f * fTemp13 * fVec1[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp7 + 2))) & 127]) - 0.16666667f * fTemp14 * fVec1[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp7 + 3))) & 127]) + 0.041666668f * fTemp14 * fTemp9 * fVec1[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp7 + 4))) & 127]) * (1.0f - 0.175f * (1.0f - fTemp2)));
			float fTemp29 = std::cos(-(6.2831855f * (fSlow8 + fRec0[0])));
			float fTemp30 = fConst9 * (fTemp29 + 1.0f);
			float fTemp31 = fTemp30 + 38.500004f;
			int iTemp32 = int(fTemp31);
			float fTemp33 = std::floor(fTemp31);
			float fTemp34 = fTemp30 + (4e+01f - fTemp33);
			float fTemp35 = fTemp30 + (39.0f - fTemp33);
			float fTemp36 = fTemp30 + (38.0f - fTemp33);
			float fTemp37 = fTemp30 + (37.0f - fTemp33);
			float fTemp38 = std::cos(6.2831855f * (fRec4[0] - fSlow8));
			float fTemp39 = fConst11 * (fTemp38 + 1.0f);
			float fTemp40 = fTemp39 + 38.500004f;
			int iTemp41 = int(fTemp40);
			float fTemp42 = std::floor(fTemp40);
			float fTemp43 = fTemp39 + (37.0f - fTemp42);
			float fTemp44 = fTemp39 + (38.0f - fTemp42);
			float fTemp45 = fTemp39 + (39.0f - fTemp42);
			float fTemp46 = fTemp39 + (4e+01f - fTemp42);
			float fTemp47 = fTemp46 * fTemp45;
			float fTemp48 = fTemp47 * fTemp44;
			float fTemp49 = ((fTemp39 + (36.0f - fTemp42)) * (fTemp43 * (fTemp44 * (0.041666668f * fVec2[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp41))) & 255] * fTemp45 - 0.16666667f * fTemp46 * fVec2[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp41 + 1))) & 255]) + 0.25f * fTemp47 * fVec2[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp41 + 2))) & 255]) - 0.16666667f * fTemp48 * fVec2[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp41 + 3))) & 255]) + 0.041666668f * fTemp48 * fTemp43 * fVec2[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp41 + 4))) & 255]) * (1.0f - 0.275f * (1.0f - fTemp38));
			fVec4[0] = fTemp49;
			fRec6[0] = -(fConst15 * (fConst14 * fRec6[1] - fConst12 * (fTemp49 + fVec4[1])));
			output1[i0] = FAUSTFLOAT(fSlow18 * fRec6[0] + fSlow13 * ((fTemp30 + (36.0f - fTemp33)) * (fTemp37 * (fTemp36 * (0.041666668f * fVec1[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp32))) & 127] * fTemp35 - 0.16666667f * fTemp34 * fVec1[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp32 + 1))) & 127]) + 0.25f * fTemp35 * fTemp34 * fVec1[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp32 + 2))) & 127]) - 0.16666667f * fTemp36 * fTemp35 * fTemp34 * fVec1[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp32 + 3))) & 127]) + 0.041666668f * fTemp37 * fTemp36 * fTemp35 * fTemp34 * fVec1[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp32 + 4))) & 127]) * (1.0f - 0.175f * (1.0f - fTemp29)));
			iVec0[1] = iVec0[0];
			fRec1[1] = fRec1[0];
			fRec0[1] = fRec0[0];
			fRec2[2] = fRec2[1];
			fRec2[1] = fRec2[0];
			IOTA0 = IOTA0 + 1;
			fRec5[1] = fRec5[0];
			fRec4[1] = fRec4[0];
			fVec3[1] = fVec3[0];
			fRec3[1] = fRec3[0];
			fVec4[1] = fVec4[0];
			fRec6[1] = fRec6[0];
		}
	}

};

static const char* const nRotary_speed[] { "Stopped", "Slow", "Fast" };
static const Knob kRotary[] { { "speed", "Speed", 0.0f, 2.0f, 1.0f, 2, "", 3, nRotary_speed }, { "drive", "Drive", 0.0f, 1.0f, 0.25f, 0, "%", 0, nullptr }, { "balance", "Horn, drum", 0.0f, 1.0f, 0.5f, 0, "%", 0, nullptr }, { "width", "Width", 0.0f, 1.0f, 0.8f, 0, "%", 0, nullptr }, { "ramp", "Ramp", 0.2f, 6.0f, 1.6f, 1, "s", 0, nullptr } };

// ---------------- Vibe
/* ------------------------------------------------------------
name: "faust_Vibe"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxVibe -es 1 -mcd 16 -mdd 1024 -mdy 33 -double -ftz 0
------------------------------------------------------------ */



/* link with : "" */





class FxVibe : public dsp {
	
 private:
	
	FAUSTFLOAT fHslider0;
	FAUSTFLOAT fHslider1;
	int iVec0[2];
	FAUSTFLOAT fHslider2;
	int fSampleRate;
	double fConst1;
	double fRec2[2];
	FAUSTFLOAT fHslider3;
	double fRec1[2];
	FAUSTFLOAT fHslider4;
	double fConst2;
	double fConst3;
	double fVec1[2];
	double fRec5[2];
	double fRec4[2];
	double fRec3[2];
	double fRec0[2];
	double fRec7[2];
	double fVec2[2];
	double fRec10[2];
	double fRec9[2];
	double fRec8[2];
	double fRec6[2];
	
 public:
	FxVibe() {}

	void metadata(Meta* m) { 
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/tabulateNd", "Copyright (C) 2023 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/version", "1.12.0");
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxVibe -es 1 -mcd 16 -mdd 1024 -mdy 33 -double -ftz 0");
		m->declare("filename", "faust_Vibe.dsp");
		m->declare("filters.lib/lowpass0_highpass1", "MIT-style STK-4.3 license");
		m->declare("filters.lib/name", "Faust Filters Library");
		m->declare("filters.lib/tf1:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/version", "1.3.0");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("name", "faust_Vibe");
		m->declare("oscillators.lib/name", "Faust Oscillator Library");
		m->declare("oscillators.lib/version", "1.5.0");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
		m->declare("signals.lib/name", "Faust Signal Routing Library");
		m->declare("signals.lib/onePoleSwitching:author", "Jonatan Liljedahl, revised by Dario Sanfilippo");
		m->declare("signals.lib/onePoleSwitching:licence", "STK-4.3");
		m->declare("signals.lib/version", "1.5.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		double fConst0 = std::min<double>(1.92e+05, std::max<double>(1.0, double(fSampleRate)));
		fConst1 = 1.0 / fConst0;
		fConst2 = 0.4 * fConst0;
		fConst3 = 3.141592653589793 / fConst0;
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(0.2);
		fHslider1 = FAUSTFLOAT(0.0);
		fHslider2 = FAUSTFLOAT(1.4);
		fHslider3 = FAUSTFLOAT(0.6);
		fHslider4 = FAUSTFLOAT(0.75);
	}
	
	virtual void instanceClear() {
		for (int l0 = 0; l0 < 2; l0 = l0 + 1) {
			iVec0[l0] = 0;
		}
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			fRec2[l1] = 0.0;
		}
		for (int l2 = 0; l2 < 2; l2 = l2 + 1) {
			fRec1[l2] = 0.0;
		}
		for (int l3 = 0; l3 < 2; l3 = l3 + 1) {
			fVec1[l3] = 0.0;
		}
		for (int l4 = 0; l4 < 2; l4 = l4 + 1) {
			fRec5[l4] = 0.0;
		}
		for (int l5 = 0; l5 < 2; l5 = l5 + 1) {
			fRec4[l5] = 0.0;
		}
		for (int l6 = 0; l6 < 2; l6 = l6 + 1) {
			fRec3[l6] = 0.0;
		}
		for (int l7 = 0; l7 < 2; l7 = l7 + 1) {
			fRec0[l7] = 0.0;
		}
		for (int l8 = 0; l8 < 2; l8 = l8 + 1) {
			fRec7[l8] = 0.0;
		}
		for (int l9 = 0; l9 < 2; l9 = l9 + 1) {
			fVec2[l9] = 0.0;
		}
		for (int l10 = 0; l10 < 2; l10 = l10 + 1) {
			fRec10[l10] = 0.0;
		}
		for (int l11 = 0; l11 < 2; l11 = l11 + 1) {
			fRec9[l11] = 0.0;
		}
		for (int l12 = 0; l12 < 2; l12 = l12 + 1) {
			fRec8[l12] = 0.0;
		}
		for (int l13 = 0; l13 < 2; l13 = l13 + 1) {
			fRec6[l13] = 0.0;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxVibe* clone() {
		return new FxVibe();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Vibe");
		ui_interface->addHorizontalSlider("depth", &fHslider4, FAUSTFLOAT(0.75), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("drive", &fHslider0, FAUSTFLOAT(0.2), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("lamp", &fHslider3, FAUSTFLOAT(0.6), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("mode", &fHslider1, FAUSTFLOAT(0.0), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("rate", &fHslider2, FAUSTFLOAT(1.4), FAUSTFLOAT(0.1), FAUSTFLOAT(12.0), FAUSTFLOAT(1e-05));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		double fSlow0 = double(fHslider0);
		double fSlow1 = 4.0 * fSlow0 + 1.0;
		double fSlow2 = fSlow0 + 1.0;
		double fSlow3 = double(fHslider1);
		double fSlow4 = double(1 - int(fSlow3)) / fSlow2;
		double fSlow5 = fConst1 * double(fHslider2);
		double fSlow6 = double(fHslider3);
		double fSlow7 = 2.0 * fSlow6 + 1.0;
		double fSlow8 = 0.05 * fSlow6 + 0.01;
		int iSlow9 = std::fabs(fSlow8) < 2.220446049250313e-16;
		double fSlow10 = ((iSlow9) ? 0.0 : std::exp(-(fConst1 / ((iSlow9) ? 1.0 : fSlow8))));
		double fSlow11 = 0.02 * fSlow6 + 0.004;
		int iSlow12 = std::fabs(fSlow11) < 2.220446049250313e-16;
		double fSlow13 = ((iSlow12) ? 0.0 : std::exp(-(fConst1 / ((iSlow12) ? 1.0 : fSlow11))));
		double fSlow14 = 4.2 * double(fHslider4);
		double fSlow15 = 1.0 / fSlow2;
		double fSlow16 = 0.3 * fSlow3 + 0.62;
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			double fTemp0 = tanh(fSlow1 * double(input0[i0]));
			iVec0[0] = 1;
			double fTemp1 = ((1 - iVec0[1]) ? 0.0 : fSlow5 + fRec2[1]);
			fRec2[0] = fTemp1 - std::floor(fTemp1);
			double fTemp2 = std::pow(0.5 * (std::sin(6.283185307179586 * fRec2[0]) + 1.0), fSlow7);
			double fTemp3 = ((fTemp2 > fRec1[1]) ? fSlow13 : fSlow10);
			fRec1[0] = fTemp2 * (1.0 - fTemp3) + fRec1[1] * fTemp3;
			double fTemp4 = std::pow(2.0, fSlow14 * (fRec1[0] + -0.35));
			double fTemp5 = std::tan(fConst3 * std::min<double>(3.6e+03 * fTemp4, fConst2));
			double fTemp6 = std::tan(fConst3 * std::min<double>(1.2e+03 * fTemp4, fConst2));
			double fTemp7 = std::tan(fConst3 * std::min<double>(4.2e+02 * fTemp4, fConst2));
			double fTemp8 = std::tan(fConst3 * std::min<double>(9e+01 * fTemp4, fConst2));
			double fTemp9 = fSlow15 * fTemp0;
			fVec1[0] = fTemp9;
			fRec5[0] = fVec1[1] + (1.0 - fTemp8) * (fRec5[1] - fTemp9) / (fTemp8 + 1.0);
			fRec4[0] = fRec5[1] + (1.0 - fTemp7) * (fRec4[1] - fRec5[0]) / (fTemp7 + 1.0);
			fRec3[0] = fRec4[1] + (1.0 - fTemp6) * (fRec3[1] - fRec4[0]) / (fTemp6 + 1.0);
			fRec0[0] = fRec3[1] + (1.0 - fTemp5) * (fRec0[1] - fRec3[0]) / (fTemp5 + 1.0);
			output0[i0] = FAUSTFLOAT(fSlow16 * (fRec0[0] + fSlow4 * fTemp0));
			double fTemp10 = tanh(fSlow1 * double(input1[i0]));
			double fTemp11 = std::pow(0.5 * (std::sin(6.283185307179586 * (fRec2[0] + 0.06)) + 1.0), fSlow7);
			double fTemp12 = ((fTemp11 > fRec7[1]) ? fSlow13 : fSlow10);
			fRec7[0] = fTemp11 * (1.0 - fTemp12) + fRec7[1] * fTemp12;
			double fTemp13 = std::pow(2.0, fSlow14 * (fRec7[0] + -0.35));
			double fTemp14 = std::tan(fConst3 * std::min<double>(3.6e+03 * fTemp13, fConst2));
			double fTemp15 = std::tan(fConst3 * std::min<double>(1.2e+03 * fTemp13, fConst2));
			double fTemp16 = std::tan(fConst3 * std::min<double>(4.2e+02 * fTemp13, fConst2));
			double fTemp17 = std::tan(fConst3 * std::min<double>(9e+01 * fTemp13, fConst2));
			double fTemp18 = fSlow15 * fTemp10;
			fVec2[0] = fTemp18;
			fRec10[0] = fVec2[1] + (1.0 - fTemp17) * (fRec10[1] - fTemp18) / (fTemp17 + 1.0);
			fRec9[0] = fRec10[1] + (1.0 - fTemp16) * (fRec9[1] - fRec10[0]) / (fTemp16 + 1.0);
			fRec8[0] = fRec9[1] + (1.0 - fTemp15) * (fRec8[1] - fRec9[0]) / (fTemp15 + 1.0);
			fRec6[0] = fRec8[1] + (1.0 - fTemp14) * (fRec6[1] - fRec8[0]) / (fTemp14 + 1.0);
			output1[i0] = FAUSTFLOAT(fSlow16 * (fRec6[0] + fSlow4 * fTemp10));
			iVec0[1] = iVec0[0];
			fRec2[1] = fRec2[0];
			fRec1[1] = fRec1[0];
			fVec1[1] = fVec1[0];
			fRec5[1] = fRec5[0];
			fRec4[1] = fRec4[0];
			fRec3[1] = fRec3[0];
			fRec0[1] = fRec0[0];
			fRec7[1] = fRec7[0];
			fVec2[1] = fVec2[0];
			fRec10[1] = fRec10[0];
			fRec9[1] = fRec9[0];
			fRec8[1] = fRec8[0];
			fRec6[1] = fRec6[0];
		}
	}

};

static const char* const nVibe_mode[] { "Chorus", "Vibrato" };
static const Knob kVibe[] { { "rate", "Rate", 0.1f, 12.0f, 1.4f, 1, "Hz", 0, nullptr }, { "depth", "Depth", 0.0f, 1.0f, 0.75f, 0, "%", 0, nullptr }, { "mode", "Mode", 0.0f, 1.0f, 0.0f, 2, "", 2, nVibe_mode }, { "lamp", "Lamp", 0.0f, 1.0f, 0.6f, 0, "%", 0, nullptr }, { "drive", "Drive", 0.0f, 1.0f, 0.2f, 0, "%", 0, nullptr } };

// ---------------- Spring reverb
/* ------------------------------------------------------------
name: "faust_Spring"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxSpring -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0
------------------------------------------------------------ */



/* link with : "" */




class FxSpringSIG0 {
	
  private:
	
	int iVec3[2];
	int iRec34[2];
	
  public:
	
	int getNumInputsFxSpringSIG0() {
		return 0;
	}
	int getNumOutputsFxSpringSIG0() {
		return 1;
	}
	
	void instanceInitFxSpringSIG0(int sample_rate) {
		for (int l34 = 0; l34 < 2; l34 = l34 + 1) {
			iVec3[l34] = 0;
		}
		for (int l35 = 0; l35 < 2; l35 = l35 + 1) {
			iRec34[l35] = 0;
		}
	}
	
	void fillFxSpringSIG0(int count, float* table) {
		for (int i1 = 0; i1 < count; i1 = i1 + 1) {
			iVec3[0] = 1;
			iRec34[0] = (iVec3[1] + iRec34[1]) % 65536;
			table[i1] = std::sin(9.58738e-05f * float(iRec34[0]));
			iVec3[1] = iVec3[0];
			iRec34[1] = iRec34[0];
		}
	}

};

static FxSpringSIG0* newFxSpringSIG0() { return (FxSpringSIG0*)new FxSpringSIG0(); }
static void deleteFxSpringSIG0(FxSpringSIG0* dsp) { delete dsp; }

static float ftbl0FxSpringSIG0[65536];

class FxSpring : public dsp {
	
 private:
	
	int iVec0[2];
	FAUSTFLOAT fHslider0;
	FAUSTFLOAT fHslider1;
	FAUSTFLOAT fHslider2;
	float fVec1[2];
	int fSampleRate;
	float fConst1;
	float fConst2;
	float fConst3;
	float fRec33[2];
	float fRec32[2];
	float fRec31[2];
	float fRec30[2];
	float fRec29[2];
	float fRec28[2];
	float fRec27[2];
	float fRec26[2];
	float fRec25[2];
	float fRec24[2];
	float fRec23[2];
	float fRec22[2];
	float fRec21[2];
	float fRec20[2];
	float fRec19[2];
	float fRec18[2];
	float fRec17[2];
	float fRec16[2];
	float fRec15[2];
	float fRec14[2];
	float fRec13[2];
	float fRec12[2];
	float fRec11[2];
	float fRec10[2];
	float fRec9[2];
	float fRec8[2];
	float fRec7[2];
	float fRec6[2];
	float fRec5[2];
	float fRec4[2];
	float fRec3[2];
	int IOTA0;
	float fVec2[8192];
	float fConst4;
	float fRec35[2];
	float fConst5;
	float fVec4[2];
	FAUSTFLOAT fHslider3;
	float fConst6;
	float fRec2[2];
	float fConst7;
	float fConst8;
	float fConst9;
	float fRec1[2];
	float fRec0[2];
	float fVec5[8192];
	float fConst10;
	float fRec39[2];
	float fConst11;
	float fVec6[2];
	float fRec38[2];
	float fRec37[2];
	float fRec36[2];
	float fVec7[8192];
	float fConst12;
	float fRec43[2];
	float fConst13;
	float fVec8[2];
	float fRec42[2];
	float fRec41[2];
	float fRec40[2];
	
 public:
	FxSpring() {}

	void metadata(Meta* m) { 
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/tabulateNd", "Copyright (C) 2023 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/version", "1.12.0");
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxSpring -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0");
		m->declare("delays.lib/name", "Faust Delay Library");
		m->declare("delays.lib/version", "1.1.0");
		m->declare("filename", "faust_Spring.dsp");
		m->declare("filters.lib/allpassnn:author", "Julius O. Smith III");
		m->declare("filters.lib/allpassnn:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/allpassnn:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/highpass:author", "Julius O. Smith III");
		m->declare("filters.lib/highpass:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass0_highpass1", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass0_highpass1:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/name", "Faust Filters Library");
		m->declare("filters.lib/tf1:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf1s:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1s:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1s:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/version", "1.3.0");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("name", "faust_Spring");
		m->declare("oscillators.lib/name", "Faust Oscillator Library");
		m->declare("oscillators.lib/version", "1.5.0");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
		FxSpringSIG0* sig0 = newFxSpringSIG0();
		sig0->instanceInitFxSpringSIG0(sample_rate);
		sig0->fillFxSpringSIG0(65536, ftbl0FxSpringSIG0);
		deleteFxSpringSIG0(sig0);
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		float fConst0 = std::min<float>(1.92e+05f, std::max<float>(1.0f, float(fSampleRate)));
		fConst1 = 1.0f / std::tan(471.2389f / fConst0);
		fConst2 = 1.0f - fConst1;
		fConst3 = 1.0f / (fConst1 + 1.0f);
		fConst4 = 0.761f / fConst0;
		fConst5 = 0.0331f * fConst0;
		fConst6 = 3.1415927f / fConst0;
		fConst7 = 1.0f / std::tan(376.99112f / fConst0);
		fConst8 = 1.0f - fConst7;
		fConst9 = 1.0f / (fConst7 + 1.0f);
		fConst10 = 0.803f / fConst0;
		fConst11 = 0.0373f * fConst0;
		fConst12 = 0.847f / fConst0;
		fConst13 = 0.0417f * fConst0;
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(2.4f);
		fHslider1 = FAUSTFLOAT(0.6f);
		fHslider2 = FAUSTFLOAT(0.3f);
		fHslider3 = FAUSTFLOAT(3.6e+03f);
	}
	
	virtual void instanceClear() {
		for (int l0 = 0; l0 < 2; l0 = l0 + 1) {
			iVec0[l0] = 0;
		}
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			fVec1[l1] = 0.0f;
		}
		for (int l2 = 0; l2 < 2; l2 = l2 + 1) {
			fRec33[l2] = 0.0f;
		}
		for (int l3 = 0; l3 < 2; l3 = l3 + 1) {
			fRec32[l3] = 0.0f;
		}
		for (int l4 = 0; l4 < 2; l4 = l4 + 1) {
			fRec31[l4] = 0.0f;
		}
		for (int l5 = 0; l5 < 2; l5 = l5 + 1) {
			fRec30[l5] = 0.0f;
		}
		for (int l6 = 0; l6 < 2; l6 = l6 + 1) {
			fRec29[l6] = 0.0f;
		}
		for (int l7 = 0; l7 < 2; l7 = l7 + 1) {
			fRec28[l7] = 0.0f;
		}
		for (int l8 = 0; l8 < 2; l8 = l8 + 1) {
			fRec27[l8] = 0.0f;
		}
		for (int l9 = 0; l9 < 2; l9 = l9 + 1) {
			fRec26[l9] = 0.0f;
		}
		for (int l10 = 0; l10 < 2; l10 = l10 + 1) {
			fRec25[l10] = 0.0f;
		}
		for (int l11 = 0; l11 < 2; l11 = l11 + 1) {
			fRec24[l11] = 0.0f;
		}
		for (int l12 = 0; l12 < 2; l12 = l12 + 1) {
			fRec23[l12] = 0.0f;
		}
		for (int l13 = 0; l13 < 2; l13 = l13 + 1) {
			fRec22[l13] = 0.0f;
		}
		for (int l14 = 0; l14 < 2; l14 = l14 + 1) {
			fRec21[l14] = 0.0f;
		}
		for (int l15 = 0; l15 < 2; l15 = l15 + 1) {
			fRec20[l15] = 0.0f;
		}
		for (int l16 = 0; l16 < 2; l16 = l16 + 1) {
			fRec19[l16] = 0.0f;
		}
		for (int l17 = 0; l17 < 2; l17 = l17 + 1) {
			fRec18[l17] = 0.0f;
		}
		for (int l18 = 0; l18 < 2; l18 = l18 + 1) {
			fRec17[l18] = 0.0f;
		}
		for (int l19 = 0; l19 < 2; l19 = l19 + 1) {
			fRec16[l19] = 0.0f;
		}
		for (int l20 = 0; l20 < 2; l20 = l20 + 1) {
			fRec15[l20] = 0.0f;
		}
		for (int l21 = 0; l21 < 2; l21 = l21 + 1) {
			fRec14[l21] = 0.0f;
		}
		for (int l22 = 0; l22 < 2; l22 = l22 + 1) {
			fRec13[l22] = 0.0f;
		}
		for (int l23 = 0; l23 < 2; l23 = l23 + 1) {
			fRec12[l23] = 0.0f;
		}
		for (int l24 = 0; l24 < 2; l24 = l24 + 1) {
			fRec11[l24] = 0.0f;
		}
		for (int l25 = 0; l25 < 2; l25 = l25 + 1) {
			fRec10[l25] = 0.0f;
		}
		for (int l26 = 0; l26 < 2; l26 = l26 + 1) {
			fRec9[l26] = 0.0f;
		}
		for (int l27 = 0; l27 < 2; l27 = l27 + 1) {
			fRec8[l27] = 0.0f;
		}
		for (int l28 = 0; l28 < 2; l28 = l28 + 1) {
			fRec7[l28] = 0.0f;
		}
		for (int l29 = 0; l29 < 2; l29 = l29 + 1) {
			fRec6[l29] = 0.0f;
		}
		for (int l30 = 0; l30 < 2; l30 = l30 + 1) {
			fRec5[l30] = 0.0f;
		}
		for (int l31 = 0; l31 < 2; l31 = l31 + 1) {
			fRec4[l31] = 0.0f;
		}
		for (int l32 = 0; l32 < 2; l32 = l32 + 1) {
			fRec3[l32] = 0.0f;
		}
		IOTA0 = 0;
		for (int l33 = 0; l33 < 8192; l33 = l33 + 1) {
			fVec2[l33] = 0.0f;
		}
		for (int l36 = 0; l36 < 2; l36 = l36 + 1) {
			fRec35[l36] = 0.0f;
		}
		for (int l37 = 0; l37 < 2; l37 = l37 + 1) {
			fVec4[l37] = 0.0f;
		}
		for (int l38 = 0; l38 < 2; l38 = l38 + 1) {
			fRec2[l38] = 0.0f;
		}
		for (int l39 = 0; l39 < 2; l39 = l39 + 1) {
			fRec1[l39] = 0.0f;
		}
		for (int l40 = 0; l40 < 2; l40 = l40 + 1) {
			fRec0[l40] = 0.0f;
		}
		for (int l41 = 0; l41 < 8192; l41 = l41 + 1) {
			fVec5[l41] = 0.0f;
		}
		for (int l42 = 0; l42 < 2; l42 = l42 + 1) {
			fRec39[l42] = 0.0f;
		}
		for (int l43 = 0; l43 < 2; l43 = l43 + 1) {
			fVec6[l43] = 0.0f;
		}
		for (int l44 = 0; l44 < 2; l44 = l44 + 1) {
			fRec38[l44] = 0.0f;
		}
		for (int l45 = 0; l45 < 2; l45 = l45 + 1) {
			fRec37[l45] = 0.0f;
		}
		for (int l46 = 0; l46 < 2; l46 = l46 + 1) {
			fRec36[l46] = 0.0f;
		}
		for (int l47 = 0; l47 < 8192; l47 = l47 + 1) {
			fVec7[l47] = 0.0f;
		}
		for (int l48 = 0; l48 < 2; l48 = l48 + 1) {
			fRec43[l48] = 0.0f;
		}
		for (int l49 = 0; l49 < 2; l49 = l49 + 1) {
			fVec8[l49] = 0.0f;
		}
		for (int l50 = 0; l50 < 2; l50 = l50 + 1) {
			fRec42[l50] = 0.0f;
		}
		for (int l51 = 0; l51 < 2; l51 = l51 + 1) {
			fRec41[l51] = 0.0f;
		}
		for (int l52 = 0; l52 < 2; l52 = l52 + 1) {
			fRec40[l52] = 0.0f;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxSpring* clone() {
		return new FxSpring();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Spring");
		ui_interface->addHorizontalSlider("drip", &fHslider1, FAUSTFLOAT(0.6f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("dwell", &fHslider2, FAUSTFLOAT(0.3f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("length", &fHslider0, FAUSTFLOAT(2.4f), FAUSTFLOAT(0.5f), FAUSTFLOAT(6.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("tone", &fHslider3, FAUSTFLOAT(3.6e+03f), FAUSTFLOAT(1e+03f), FAUSTFLOAT(8e+03f), FAUSTFLOAT(1e-05f));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		float fSlow0 = float(fHslider0);
		float fSlow1 = std::pow(0.001f, 0.0331f / fSlow0);
		float fSlow2 = 0.744f * (0.6f * float(fHslider1) + 0.4f);
		float fSlow3 = std::sin(fSlow2);
		float fSlow4 = float(fHslider2);
		float fSlow5 = 0.5f * (8.0f * fSlow4 + 1.0f);
		float fSlow6 = 1.0f / (3.0f * fSlow4 + 1.0f);
		float fSlow7 = std::cos(fSlow2);
		float fSlow8 = 1.0f / std::tan(fConst6 * float(fHslider3));
		float fSlow9 = 1.0f - fSlow8;
		float fSlow10 = 1.0f / (fSlow8 + 1.0f);
		float fSlow11 = std::pow(0.001f, 0.0373f / fSlow0);
		float fSlow12 = std::pow(0.001f, 0.0417f / fSlow0);
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			iVec0[0] = 1;
			float fTemp0 = fSlow6 * tanhf(fSlow5 * (float(input0[i0]) + float(input1[i0])));
			fVec1[0] = fTemp0;
			fRec33[0] = -(fConst3 * (fConst2 * fRec33[1] - fConst1 * (fTemp0 - fVec1[1])));
			fRec32[0] = fSlow7 * fRec33[0] - fSlow3 * fRec32[1];
			float fTemp1 = fSlow3 * fRec33[0] + fSlow7 * fRec32[1];
			fRec31[0] = fSlow7 * fTemp1 - fSlow3 * fRec31[1];
			float fTemp2 = fSlow3 * fTemp1 + fSlow7 * fRec31[1];
			fRec30[0] = fSlow7 * fTemp2 - fSlow3 * fRec30[1];
			float fTemp3 = fSlow3 * fTemp2 + fSlow7 * fRec30[1];
			fRec29[0] = fSlow7 * fTemp3 - fSlow3 * fRec29[1];
			float fTemp4 = fSlow3 * fTemp3 + fSlow7 * fRec29[1];
			fRec28[0] = fSlow7 * fTemp4 - fSlow3 * fRec28[1];
			float fTemp5 = fSlow3 * fTemp4 + fSlow7 * fRec28[1];
			fRec27[0] = fSlow7 * fTemp5 - fSlow3 * fRec27[1];
			float fTemp6 = fSlow3 * fTemp5 + fSlow7 * fRec27[1];
			fRec26[0] = fSlow7 * fTemp6 - fSlow3 * fRec26[1];
			float fTemp7 = fSlow3 * fTemp6 + fSlow7 * fRec26[1];
			fRec25[0] = fSlow7 * fTemp7 - fSlow3 * fRec25[1];
			float fTemp8 = fSlow3 * fTemp7 + fSlow7 * fRec25[1];
			fRec24[0] = fSlow7 * fTemp8 - fSlow3 * fRec24[1];
			float fTemp9 = fSlow3 * fTemp8 + fSlow7 * fRec24[1];
			fRec23[0] = fSlow7 * fTemp9 - fSlow3 * fRec23[1];
			float fTemp10 = fSlow3 * fTemp9 + fSlow7 * fRec23[1];
			fRec22[0] = fSlow7 * fTemp10 - fSlow3 * fRec22[1];
			float fTemp11 = fSlow3 * fTemp10 + fSlow7 * fRec22[1];
			fRec21[0] = fSlow7 * fTemp11 - fSlow3 * fRec21[1];
			float fTemp12 = fSlow3 * fTemp11 + fSlow7 * fRec21[1];
			fRec20[0] = fSlow7 * fTemp12 - fSlow3 * fRec20[1];
			float fTemp13 = fSlow3 * fTemp12 + fSlow7 * fRec20[1];
			fRec19[0] = fSlow7 * fTemp13 - fSlow3 * fRec19[1];
			float fTemp14 = fSlow3 * fTemp13 + fSlow7 * fRec19[1];
			fRec18[0] = fSlow7 * fTemp14 - fSlow3 * fRec18[1];
			float fTemp15 = fSlow3 * fTemp14 + fSlow7 * fRec18[1];
			fRec17[0] = fSlow7 * fTemp15 - fSlow3 * fRec17[1];
			float fTemp16 = fSlow3 * fTemp15 + fSlow7 * fRec17[1];
			fRec16[0] = fSlow7 * fTemp16 - fSlow3 * fRec16[1];
			float fTemp17 = fSlow3 * fTemp16 + fSlow7 * fRec16[1];
			fRec15[0] = fSlow7 * fTemp17 - fSlow3 * fRec15[1];
			float fTemp18 = fSlow3 * fTemp17 + fSlow7 * fRec15[1];
			fRec14[0] = fSlow7 * fTemp18 - fSlow3 * fRec14[1];
			float fTemp19 = fSlow3 * fTemp18 + fSlow7 * fRec14[1];
			fRec13[0] = fSlow7 * fTemp19 - fSlow3 * fRec13[1];
			float fTemp20 = fSlow3 * fTemp19 + fSlow7 * fRec13[1];
			fRec12[0] = fSlow7 * fTemp20 - fSlow3 * fRec12[1];
			float fTemp21 = fSlow3 * fTemp20 + fSlow7 * fRec12[1];
			fRec11[0] = fSlow7 * fTemp21 - fSlow3 * fRec11[1];
			float fTemp22 = fSlow3 * fTemp21 + fSlow7 * fRec11[1];
			fRec10[0] = fSlow7 * fTemp22 - fSlow3 * fRec10[1];
			float fTemp23 = fSlow3 * fTemp22 + fSlow7 * fRec10[1];
			fRec9[0] = fSlow7 * fTemp23 - fSlow3 * fRec9[1];
			float fTemp24 = fSlow3 * fTemp23 + fSlow7 * fRec9[1];
			fRec8[0] = fSlow7 * fTemp24 - fSlow3 * fRec8[1];
			float fTemp25 = fSlow3 * fTemp24 + fSlow7 * fRec8[1];
			fRec7[0] = fSlow7 * fTemp25 - fSlow3 * fRec7[1];
			float fTemp26 = fSlow3 * fTemp25 + fSlow7 * fRec7[1];
			fRec6[0] = fSlow7 * fTemp26 - fSlow3 * fRec6[1];
			float fTemp27 = fSlow3 * fTemp26 + fSlow7 * fRec6[1];
			fRec5[0] = fSlow7 * fTemp27 - fSlow3 * fRec5[1];
			float fTemp28 = fSlow3 * fTemp27 + fSlow7 * fRec5[1];
			fRec4[0] = fSlow7 * fTemp28 - fSlow3 * fRec4[1];
			float fTemp29 = fSlow3 * fTemp28 + fSlow7 * fRec4[1];
			fRec3[0] = fSlow7 * fTemp29 - fSlow3 * fRec3[1];
			float fTemp30 = fSlow3 * fTemp29 + fSlow7 * fRec3[1];
			float fTemp31 = fTemp30 - fSlow1 * fRec0[1];
			fVec2[IOTA0 & 8191] = fTemp31;
			int iTemp32 = 1 - iVec0[1];
			float fTemp33 = ((iTemp32) ? 0.0f : fConst4 + fRec35[1]);
			fRec35[0] = fTemp33 - std::floor(fTemp33);
			float fTemp34 = fConst5 * (0.0012f * ftbl0FxSpringSIG0[std::max<int>(0, std::min<int>(int(65536.0f * fRec35[0]), 65535))] + 1.0f);
			int iTemp35 = int(fTemp34);
			float fTemp36 = std::floor(fTemp34);
			float fTemp37 = fVec2[(IOTA0 - std::min<int>(8193, std::max<int>(0, iTemp35))) & 8191] * (fTemp36 + (1.0f - fTemp34)) + (fTemp34 - fTemp36) * fVec2[(IOTA0 - std::min<int>(8193, std::max<int>(0, iTemp35 + 1))) & 8191];
			fVec4[0] = fTemp37;
			fRec2[0] = -(fSlow10 * (fSlow9 * fRec2[1] - (fTemp37 + fVec4[1])));
			fRec1[0] = -(fConst9 * (fConst8 * fRec1[1] - fConst7 * (fRec2[0] - fRec2[1])));
			fRec0[0] = fRec1[0];
			float fTemp38 = fTemp30 - fSlow11 * fRec36[1];
			fVec5[IOTA0 & 8191] = fTemp38;
			float fTemp39 = ((iTemp32) ? 0.0f : fConst10 + fRec39[1]);
			fRec39[0] = fTemp39 - std::floor(fTemp39);
			float fTemp40 = fConst11 * (0.0012f * ftbl0FxSpringSIG0[std::max<int>(0, std::min<int>(int(65536.0f * fRec39[0]), 65535))] + 1.0f);
			int iTemp41 = int(fTemp40);
			float fTemp42 = std::floor(fTemp40);
			float fTemp43 = fVec5[(IOTA0 - std::min<int>(8193, std::max<int>(0, iTemp41))) & 8191] * (fTemp42 + (1.0f - fTemp40)) + (fTemp40 - fTemp42) * fVec5[(IOTA0 - std::min<int>(8193, std::max<int>(0, iTemp41 + 1))) & 8191];
			fVec6[0] = fTemp43;
			fRec38[0] = -(fSlow10 * (fSlow9 * fRec38[1] - (fTemp43 + fVec6[1])));
			fRec37[0] = -(fConst9 * (fConst8 * fRec37[1] - fConst7 * (fRec38[0] - fRec38[1])));
			fRec36[0] = fRec37[0];
			output0[i0] = FAUSTFLOAT(0.26f * (fRec36[0] + fRec0[0]));
			float fTemp44 = fTemp30 - fSlow12 * fRec40[1];
			fVec7[IOTA0 & 8191] = fTemp44;
			float fTemp45 = ((iTemp32) ? 0.0f : fConst12 + fRec43[1]);
			fRec43[0] = fTemp45 - std::floor(fTemp45);
			float fTemp46 = fConst13 * (0.0012f * ftbl0FxSpringSIG0[std::max<int>(0, std::min<int>(int(65536.0f * fRec43[0]), 65535))] + 1.0f);
			int iTemp47 = int(fTemp46);
			float fTemp48 = std::floor(fTemp46);
			float fTemp49 = fVec7[(IOTA0 - std::min<int>(8193, std::max<int>(0, iTemp47))) & 8191] * (fTemp48 + (1.0f - fTemp46)) + (fTemp46 - fTemp48) * fVec7[(IOTA0 - std::min<int>(8193, std::max<int>(0, iTemp47 + 1))) & 8191];
			fVec8[0] = fTemp49;
			fRec42[0] = -(fSlow10 * (fSlow9 * fRec42[1] - (fTemp49 + fVec8[1])));
			fRec41[0] = -(fConst9 * (fConst8 * fRec41[1] - fConst7 * (fRec42[0] - fRec42[1])));
			fRec40[0] = fRec41[0];
			output1[i0] = FAUSTFLOAT(0.26f * (fRec40[0] - fRec0[0]));
			iVec0[1] = iVec0[0];
			fVec1[1] = fVec1[0];
			fRec33[1] = fRec33[0];
			fRec32[1] = fRec32[0];
			fRec31[1] = fRec31[0];
			fRec30[1] = fRec30[0];
			fRec29[1] = fRec29[0];
			fRec28[1] = fRec28[0];
			fRec27[1] = fRec27[0];
			fRec26[1] = fRec26[0];
			fRec25[1] = fRec25[0];
			fRec24[1] = fRec24[0];
			fRec23[1] = fRec23[0];
			fRec22[1] = fRec22[0];
			fRec21[1] = fRec21[0];
			fRec20[1] = fRec20[0];
			fRec19[1] = fRec19[0];
			fRec18[1] = fRec18[0];
			fRec17[1] = fRec17[0];
			fRec16[1] = fRec16[0];
			fRec15[1] = fRec15[0];
			fRec14[1] = fRec14[0];
			fRec13[1] = fRec13[0];
			fRec12[1] = fRec12[0];
			fRec11[1] = fRec11[0];
			fRec10[1] = fRec10[0];
			fRec9[1] = fRec9[0];
			fRec8[1] = fRec8[0];
			fRec7[1] = fRec7[0];
			fRec6[1] = fRec6[0];
			fRec5[1] = fRec5[0];
			fRec4[1] = fRec4[0];
			fRec3[1] = fRec3[0];
			IOTA0 = IOTA0 + 1;
			fRec35[1] = fRec35[0];
			fVec4[1] = fVec4[0];
			fRec2[1] = fRec2[0];
			fRec1[1] = fRec1[0];
			fRec0[1] = fRec0[0];
			fRec39[1] = fRec39[0];
			fVec6[1] = fVec6[0];
			fRec38[1] = fRec38[0];
			fRec37[1] = fRec37[0];
			fRec36[1] = fRec36[0];
			fRec43[1] = fRec43[0];
			fVec8[1] = fVec8[0];
			fRec42[1] = fRec42[0];
			fRec41[1] = fRec41[0];
			fRec40[1] = fRec40[0];
		}
	}

};

static const Knob kSpring[] { { "length", "Length", 0.5f, 6.0f, 2.4f, 1, "s", 0, nullptr }, { "drip", "Drip", 0.0f, 1.0f, 0.6f, 0, "%", 0, nullptr }, { "tone", "Tone", 1000.0f, 8000.0f, 3600.0f, 1, "Hz", 0, nullptr }, { "dwell", "Dwell", 0.0f, 1.0f, 0.3f, 0, "%", 0, nullptr }, { "dry", "Dry", 0.0f, 1.0f, 1.0f, 0, "%", 0, nullptr } };

// ---------------- Plate reverb
/* ------------------------------------------------------------
name: "faust_Plate"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxPlate -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0
------------------------------------------------------------ */







static float FxPlate_faustpower2_f(float value) {
	return value * value;
}

class FxPlate : public dsp {
	
 private:
	
	FAUSTFLOAT fHslider0;
	int IOTA0;
	float fVec0[1024];
	float fRec5[2];
	float fVec1[8192];
	FAUSTFLOAT fHslider1;
	float fRec4[2];
	FAUSTFLOAT fHslider2;
	float fVec2[4096];
	float fRec2[2];
	float fVec3[4096];
	float fVec4[2];
	FAUSTFLOAT fHslider3;
	int fSampleRate;
	float fConst1;
	float fRec16[65536];
	FAUSTFLOAT fHslider4;
	float fConst2;
	float fVec5[2];
	float fRec17[65536];
	float fRec15[3];
	float fVec6[256];
	float fRec13[2];
	float fVec7[128];
	float fRec11[2];
	float fVec8[512];
	float fRec9[2];
	float fVec9[512];
	float fRec7[2];
	float fRec0[2];
	float fVec10[1024];
	float fRec21[2];
	float fVec11[8192];
	float fRec20[2];
	float fVec12[2048];
	float fRec18[2];
	float fVec13[2048];
	float fRec1[2];
	
 public:
	FxPlate() {}

	void metadata(Meta* m) { 
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/tabulateNd", "Copyright (C) 2023 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/version", "1.12.0");
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxPlate -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0");
		m->declare("delays.lib/name", "Faust Delay Library");
		m->declare("delays.lib/version", "1.1.0");
		m->declare("filename", "faust_Plate.dsp");
		m->declare("filters.lib/highpass:author", "Julius O. Smith III");
		m->declare("filters.lib/highpass:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass0_highpass1", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass0_highpass1:author", "Julius O. Smith III");
		m->declare("filters.lib/name", "Faust Filters Library");
		m->declare("filters.lib/tf1:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf1s:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1s:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1s:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/version", "1.3.0");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("name", "faust_Plate");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
		m->declare("reverbs.lib/dattorro_rev:author", "Jakob Zerbian");
		m->declare("reverbs.lib/dattorro_rev:licence", "MIT-style STK-4.3 license");
		m->declare("reverbs.lib/name", "Faust Reverb Library");
		m->declare("reverbs.lib/version", "1.2.1");
		m->declare("routes.lib/name", "Faust Signal Routing Library");
		m->declare("routes.lib/version", "1.2.0");
		m->declare("signals.lib/name", "Faust Signal Routing Library");
		m->declare("signals.lib/version", "1.5.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		float fConst0 = std::min<float>(1.92e+05f, std::max<float>(1.0f, float(fSampleRate)));
		fConst1 = 3.1415927f / fConst0;
		fConst2 = 0.001f * fConst0;
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(0.8f);
		fHslider1 = FAUSTFLOAT(0.3f);
		fHslider2 = FAUSTFLOAT(0.6f);
		fHslider3 = FAUSTFLOAT(1.2e+02f);
		fHslider4 = FAUSTFLOAT(1e+01f);
	}
	
	virtual void instanceClear() {
		IOTA0 = 0;
		for (int l0 = 0; l0 < 1024; l0 = l0 + 1) {
			fVec0[l0] = 0.0f;
		}
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			fRec5[l1] = 0.0f;
		}
		for (int l2 = 0; l2 < 8192; l2 = l2 + 1) {
			fVec1[l2] = 0.0f;
		}
		for (int l3 = 0; l3 < 2; l3 = l3 + 1) {
			fRec4[l3] = 0.0f;
		}
		for (int l4 = 0; l4 < 4096; l4 = l4 + 1) {
			fVec2[l4] = 0.0f;
		}
		for (int l5 = 0; l5 < 2; l5 = l5 + 1) {
			fRec2[l5] = 0.0f;
		}
		for (int l6 = 0; l6 < 4096; l6 = l6 + 1) {
			fVec3[l6] = 0.0f;
		}
		for (int l7 = 0; l7 < 2; l7 = l7 + 1) {
			fVec4[l7] = 0.0f;
		}
		for (int l8 = 0; l8 < 65536; l8 = l8 + 1) {
			fRec16[l8] = 0.0f;
		}
		for (int l9 = 0; l9 < 2; l9 = l9 + 1) {
			fVec5[l9] = 0.0f;
		}
		for (int l10 = 0; l10 < 65536; l10 = l10 + 1) {
			fRec17[l10] = 0.0f;
		}
		for (int l11 = 0; l11 < 3; l11 = l11 + 1) {
			fRec15[l11] = 0.0f;
		}
		for (int l12 = 0; l12 < 256; l12 = l12 + 1) {
			fVec6[l12] = 0.0f;
		}
		for (int l13 = 0; l13 < 2; l13 = l13 + 1) {
			fRec13[l13] = 0.0f;
		}
		for (int l14 = 0; l14 < 128; l14 = l14 + 1) {
			fVec7[l14] = 0.0f;
		}
		for (int l15 = 0; l15 < 2; l15 = l15 + 1) {
			fRec11[l15] = 0.0f;
		}
		for (int l16 = 0; l16 < 512; l16 = l16 + 1) {
			fVec8[l16] = 0.0f;
		}
		for (int l17 = 0; l17 < 2; l17 = l17 + 1) {
			fRec9[l17] = 0.0f;
		}
		for (int l18 = 0; l18 < 512; l18 = l18 + 1) {
			fVec9[l18] = 0.0f;
		}
		for (int l19 = 0; l19 < 2; l19 = l19 + 1) {
			fRec7[l19] = 0.0f;
		}
		for (int l20 = 0; l20 < 2; l20 = l20 + 1) {
			fRec0[l20] = 0.0f;
		}
		for (int l21 = 0; l21 < 1024; l21 = l21 + 1) {
			fVec10[l21] = 0.0f;
		}
		for (int l22 = 0; l22 < 2; l22 = l22 + 1) {
			fRec21[l22] = 0.0f;
		}
		for (int l23 = 0; l23 < 8192; l23 = l23 + 1) {
			fVec11[l23] = 0.0f;
		}
		for (int l24 = 0; l24 < 2; l24 = l24 + 1) {
			fRec20[l24] = 0.0f;
		}
		for (int l25 = 0; l25 < 2048; l25 = l25 + 1) {
			fVec12[l25] = 0.0f;
		}
		for (int l26 = 0; l26 < 2; l26 = l26 + 1) {
			fRec18[l26] = 0.0f;
		}
		for (int l27 = 0; l27 < 2048; l27 = l27 + 1) {
			fVec13[l27] = 0.0f;
		}
		for (int l28 = 0; l28 < 2; l28 = l28 + 1) {
			fRec1[l28] = 0.0f;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxPlate* clone() {
		return new FxPlate();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Plate");
		ui_interface->addHorizontalSlider("damp", &fHslider1, FAUSTFLOAT(0.3f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("decay", &fHslider2, FAUSTFLOAT(0.6f), FAUSTFLOAT(0.0f), FAUSTFLOAT(0.98f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("low", &fHslider3, FAUSTFLOAT(1.2e+02f), FAUSTFLOAT(2e+01f), FAUSTFLOAT(6e+02f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("pre", &fHslider4, FAUSTFLOAT(1e+01f), FAUSTFLOAT(0.0f), FAUSTFLOAT(2e+02f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("spread", &fHslider0, FAUSTFLOAT(0.8f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		float fSlow0 = float(fHslider0);
		float fSlow1 = 0.5f * fSlow0;
		float fSlow2 = 0.7f * fSlow0;
		float fSlow3 = float(fHslider1);
		float fSlow4 = 0.6f * FxPlate_faustpower2_f(fSlow3);
		float fSlow5 = 0.9995f - fSlow4;
		float fSlow6 = fSlow4 + 0.0005f;
		float fSlow7 = float(fHslider2);
		float fSlow8 = 0.625f * fSlow0;
		float fSlow9 = 0.75f * fSlow0;
		float fSlow10 = 1.0f / std::tan(fConst1 * float(fHslider3));
		float fSlow11 = 1.0f - fSlow10;
		float fSlow12 = 1.0f / (fSlow10 + 1.0f);
		int iSlow13 = std::min<int>(48000, std::max<int>(0, int(fConst2 * float(fHslider4))));
		float fSlow14 = 0.2f * fSlow3;
		float fSlow15 = 0.5f * (0.9995f - fSlow14);
		float fSlow16 = fSlow14 + 0.0005f;
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			float fTemp0 = fSlow2 * fRec5[1] + fRec1[1];
			fVec0[IOTA0 & 1023] = fTemp0;
			fRec5[0] = fVec0[(IOTA0 - 908) & 1023];
			float fRec6 = -(fSlow2 * fTemp0);
			fVec1[IOTA0 & 8191] = fRec6 + fRec5[1];
			fRec4[0] = fSlow6 * fRec4[1] + fSlow5 * fVec1[(IOTA0 - 4217) & 8191];
			float fTemp1 = fSlow7 * fRec4[0] - fSlow1 * fRec2[1];
			fVec2[IOTA0 & 4095] = fTemp1;
			fRec2[0] = fVec2[(IOTA0 - 2656) & 4095];
			float fRec3 = fSlow1 * fTemp1;
			fVec3[IOTA0 & 4095] = fRec3 + fRec2[1];
			float fTemp2 = float(input1[i0]);
			fVec4[0] = fTemp2;
			fRec16[IOTA0 & 65535] = -(fSlow12 * (fSlow11 * fRec16[(IOTA0 - 1) & 65535] - fSlow10 * (fTemp2 - fVec4[1])));
			float fTemp3 = float(input0[i0]);
			fVec5[0] = fTemp3;
			fRec17[IOTA0 & 65535] = -(fSlow12 * (fSlow11 * fRec17[(IOTA0 - 1) & 65535] - fSlow10 * (fTemp3 - fVec5[1])));
			fRec15[0] = fSlow16 * fRec15[2] + fSlow15 * (fRec17[(IOTA0 - iSlow13) & 65535] + fRec16[(IOTA0 - iSlow13) & 65535]);
			float fTemp4 = fRec15[0] - fSlow9 * fRec13[1];
			fVec6[IOTA0 & 255] = fTemp4;
			fRec13[0] = fVec6[(IOTA0 - 142) & 255];
			float fRec14 = fSlow9 * fTemp4;
			float fTemp5 = fRec14 + fRec13[1] - fSlow9 * fRec11[1];
			fVec7[IOTA0 & 127] = fTemp5;
			fRec11[0] = fVec7[(IOTA0 - 107) & 127];
			float fRec12 = fSlow9 * fTemp5;
			float fTemp6 = fRec12 + fRec11[1] - fSlow8 * fRec9[1];
			fVec8[IOTA0 & 511] = fTemp6;
			fRec9[0] = fVec8[(IOTA0 - 379) & 511];
			float fRec10 = fSlow8 * fTemp6;
			float fTemp7 = fRec10 + fRec9[1] - fSlow8 * fRec7[1];
			fVec9[IOTA0 & 511] = fTemp7;
			fRec7[0] = fVec9[(IOTA0 - 277) & 511];
			float fRec8 = fSlow8 * fTemp7;
			fRec0[0] = fRec7[1] + fRec8 + fSlow7 * fVec3[(IOTA0 - 2656) & 4095];
			float fTemp8 = fSlow2 * fRec21[1] + fRec0[1];
			fVec10[IOTA0 & 1023] = fTemp8;
			fRec21[0] = fVec10[(IOTA0 - 672) & 1023];
			float fRec22 = -(fSlow2 * fTemp8);
			fVec11[IOTA0 & 8191] = fRec22 + fRec21[1];
			fRec20[0] = fSlow6 * fRec20[1] + fSlow5 * fVec11[(IOTA0 - 4453) & 8191];
			float fTemp9 = fSlow7 * fRec20[0] - fSlow1 * fRec18[1];
			fVec12[IOTA0 & 2047] = fTemp9;
			fRec18[0] = fVec12[(IOTA0 - 1800) & 2047];
			float fRec19 = fSlow1 * fTemp9;
			fVec13[IOTA0 & 2047] = fRec19 + fRec18[1];
			fRec1[0] = fRec8 + fRec7[1] + fSlow7 * fVec13[(IOTA0 - 1800) & 2047];
			output0[i0] = FAUSTFLOAT(1.1f * fRec0[0]);
			output1[i0] = FAUSTFLOAT(1.1f * fRec1[0]);
			IOTA0 = IOTA0 + 1;
			fRec5[1] = fRec5[0];
			fRec4[1] = fRec4[0];
			fRec2[1] = fRec2[0];
			fVec4[1] = fVec4[0];
			fVec5[1] = fVec5[0];
			fRec15[2] = fRec15[1];
			fRec15[1] = fRec15[0];
			fRec13[1] = fRec13[0];
			fRec11[1] = fRec11[0];
			fRec9[1] = fRec9[0];
			fRec7[1] = fRec7[0];
			fRec0[1] = fRec0[0];
			fRec21[1] = fRec21[0];
			fRec20[1] = fRec20[0];
			fRec18[1] = fRec18[0];
			fRec1[1] = fRec1[0];
		}
	}

};

static const Knob kPlate[] { { "decay", "Decay", 0.0f, 0.98f, 0.6f, 0, "%", 0, nullptr }, { "damp", "Damping", 0.0f, 1.0f, 0.3f, 0, "%", 0, nullptr }, { "pre", "Pre-delay", 0.0f, 200.0f, 10.0f, 0, "ms", 0, nullptr }, { "spread", "Diffusion", 0.0f, 1.0f, 0.8f, 0, "%", 0, nullptr }, { "low", "Low cut", 20.0f, 600.0f, 120.0f, 1, "Hz", 0, nullptr }, { "dry", "Dry", 0.0f, 1.0f, 1.0f, 0, "%", 0, nullptr } };

// ---------------- Hall
/* ------------------------------------------------------------
name: "faust_Hall"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxHall -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0
------------------------------------------------------------ */







static float FxHall_faustpower2_f(float value) {
	return value * value;
}

class FxHall : public dsp {
	
 private:
	
	FAUSTFLOAT fHslider0;
	int fSampleRate;
	float fConst2;
	FAUSTFLOAT fHslider1;
	float fConst3;
	float fConst5;
	float fConst6;
	float fRec11[2];
	FAUSTFLOAT fHslider2;
	float fRec10[2];
	int IOTA0;
	float fVec0[65536];
	int iConst8;
	float fVec1[16384];
	FAUSTFLOAT fHslider3;
	float fConst9;
	float fVec2[8192];
	int iConst10;
	float fRec8[2];
	float fConst12;
	float fRec15[2];
	float fRec14[2];
	float fVec3[32768];
	int iConst14;
	float fVec4[4096];
	int iConst15;
	float fRec12[2];
	float fConst17;
	float fRec19[2];
	float fRec18[2];
	float fVec5[32768];
	int iConst19;
	float fVec6[8192];
	int iConst20;
	float fRec16[2];
	float fConst22;
	float fRec23[2];
	float fRec22[2];
	float fVec7[32768];
	int iConst24;
	float fVec8[4096];
	int iConst25;
	float fRec20[2];
	float fConst27;
	float fRec27[2];
	float fRec26[2];
	float fVec9[65536];
	int iConst29;
	float fVec10[16384];
	float fVec11[8192];
	int iConst30;
	float fRec24[2];
	float fConst32;
	float fRec31[2];
	float fRec30[2];
	float fVec12[65536];
	int iConst34;
	float fVec13[8192];
	int iConst35;
	float fRec28[2];
	float fConst37;
	float fRec35[2];
	float fRec34[2];
	float fVec14[65536];
	int iConst39;
	float fVec15[8192];
	int iConst40;
	float fRec32[2];
	float fConst42;
	float fRec39[2];
	float fRec38[2];
	float fVec16[65536];
	int iConst44;
	float fVec17[4096];
	int iConst45;
	float fRec36[2];
	float fRec0[3];
	float fRec1[3];
	float fRec2[3];
	float fRec3[3];
	float fRec4[3];
	float fRec5[3];
	float fRec6[3];
	float fRec7[3];
	
 public:
	FxHall() {}

	void metadata(Meta* m) { 
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/tabulateNd", "Copyright (C) 2023 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/version", "1.12.0");
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxHall -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0");
		m->declare("delays.lib/name", "Faust Delay Library");
		m->declare("delays.lib/version", "1.1.0");
		m->declare("filename", "faust_Hall.dsp");
		m->declare("filters.lib/allpass_comb:author", "Julius O. Smith III");
		m->declare("filters.lib/allpass_comb:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/allpass_comb:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/lowpass0_highpass1", "MIT-style STK-4.3 license");
		m->declare("filters.lib/lowpass0_highpass1:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/name", "Faust Filters Library");
		m->declare("filters.lib/tf1:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf1s:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1s:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1s:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/version", "1.3.0");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("name", "faust_Hall");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
		m->declare("reverbs.lib/name", "Faust Reverb Library");
		m->declare("reverbs.lib/version", "1.2.1");
		m->declare("routes.lib/hadamard:author", "Remy Muller, revised by Romain Michon");
		m->declare("routes.lib/name", "Faust Signal Routing Library");
		m->declare("routes.lib/version", "1.2.0");
		m->declare("signals.lib/name", "Faust Signal Routing Library");
		m->declare("signals.lib/version", "1.5.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		float fConst0 = std::min<float>(1.92e+05f, std::max<float>(1.0f, float(fSampleRate)));
		float fConst1 = std::floor(0.174713f * fConst0 + 0.5f);
		fConst2 = 6.9077554f * (fConst1 / fConst0);
		fConst3 = 6.2831855f / fConst0;
		float fConst4 = 1.0f / std::tan(628.31854f / fConst0);
		fConst5 = 1.0f - fConst4;
		fConst6 = 1.0f / (fConst4 + 1.0f);
		float fConst7 = std::floor(0.022904f * fConst0 + 0.5f);
		iConst8 = int(std::min<float>(32768.0f, std::max<float>(0.0f, fConst1 - fConst7)));
		fConst9 = 0.001f * fConst0;
		iConst10 = int(std::min<float>(8192.0f, std::max<float>(0.0f, fConst7 + -1.0f)));
		float fConst11 = std::floor(0.153129f * fConst0 + 0.5f);
		fConst12 = 6.9077554f * (fConst11 / fConst0);
		float fConst13 = std::floor(0.020346f * fConst0 + 0.5f);
		iConst14 = int(std::min<float>(32768.0f, std::max<float>(0.0f, fConst11 - fConst13)));
		iConst15 = int(std::min<float>(4096.0f, std::max<float>(0.0f, fConst13 + -1.0f)));
		float fConst16 = std::floor(0.127837f * fConst0 + 0.5f);
		fConst17 = 6.9077554f * (fConst16 / fConst0);
		float fConst18 = std::floor(0.031604f * fConst0 + 0.5f);
		iConst19 = int(std::min<float>(32768.0f, std::max<float>(0.0f, fConst16 - fConst18)));
		iConst20 = int(std::min<float>(8192.0f, std::max<float>(0.0f, fConst18 + -1.0f)));
		float fConst21 = std::floor(0.125f * fConst0 + 0.5f);
		fConst22 = 6.9077554f * (fConst21 / fConst0);
		float fConst23 = std::floor(0.013458f * fConst0 + 0.5f);
		iConst24 = int(std::min<float>(32768.0f, std::max<float>(0.0f, fConst21 - fConst23)));
		iConst25 = int(std::min<float>(4096.0f, std::max<float>(0.0f, fConst23 + -1.0f)));
		float fConst26 = std::floor(0.210389f * fConst0 + 0.5f);
		fConst27 = 6.9077554f * (fConst26 / fConst0);
		float fConst28 = std::floor(0.024421f * fConst0 + 0.5f);
		iConst29 = int(std::min<float>(65536.0f, std::max<float>(0.0f, fConst26 - fConst28)));
		iConst30 = int(std::min<float>(8192.0f, std::max<float>(0.0f, fConst28 + -1.0f)));
		float fConst31 = std::floor(0.192303f * fConst0 + 0.5f);
		fConst32 = 6.9077554f * (fConst31 / fConst0);
		float fConst33 = std::floor(0.029291f * fConst0 + 0.5f);
		iConst34 = int(std::min<float>(32768.0f, std::max<float>(0.0f, fConst31 - fConst33)));
		iConst35 = int(std::min<float>(8192.0f, std::max<float>(0.0f, fConst33 + -1.0f)));
		float fConst36 = std::floor(0.256891f * fConst0 + 0.5f);
		fConst37 = 6.9077554f * (fConst36 / fConst0);
		float fConst38 = std::floor(0.027333f * fConst0 + 0.5f);
		iConst39 = int(std::min<float>(65536.0f, std::max<float>(0.0f, fConst36 - fConst38)));
		iConst40 = int(std::min<float>(8192.0f, std::max<float>(0.0f, fConst38 + -1.0f)));
		float fConst41 = std::floor(0.219991f * fConst0 + 0.5f);
		fConst42 = 6.9077554f * (fConst41 / fConst0);
		float fConst43 = std::floor(0.019123f * fConst0 + 0.5f);
		iConst44 = int(std::min<float>(65536.0f, std::max<float>(0.0f, fConst41 - fConst43)));
		iConst45 = int(std::min<float>(4096.0f, std::max<float>(0.0f, fConst43 + -1.0f)));
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(3.0f);
		fHslider1 = FAUSTFLOAT(6e+03f);
		fHslider2 = FAUSTFLOAT(4.0f);
		fHslider3 = FAUSTFLOAT(3e+01f);
	}
	
	virtual void instanceClear() {
		for (int l0 = 0; l0 < 2; l0 = l0 + 1) {
			fRec11[l0] = 0.0f;
		}
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			fRec10[l1] = 0.0f;
		}
		IOTA0 = 0;
		for (int l2 = 0; l2 < 65536; l2 = l2 + 1) {
			fVec0[l2] = 0.0f;
		}
		for (int l3 = 0; l3 < 16384; l3 = l3 + 1) {
			fVec1[l3] = 0.0f;
		}
		for (int l4 = 0; l4 < 8192; l4 = l4 + 1) {
			fVec2[l4] = 0.0f;
		}
		for (int l5 = 0; l5 < 2; l5 = l5 + 1) {
			fRec8[l5] = 0.0f;
		}
		for (int l6 = 0; l6 < 2; l6 = l6 + 1) {
			fRec15[l6] = 0.0f;
		}
		for (int l7 = 0; l7 < 2; l7 = l7 + 1) {
			fRec14[l7] = 0.0f;
		}
		for (int l8 = 0; l8 < 32768; l8 = l8 + 1) {
			fVec3[l8] = 0.0f;
		}
		for (int l9 = 0; l9 < 4096; l9 = l9 + 1) {
			fVec4[l9] = 0.0f;
		}
		for (int l10 = 0; l10 < 2; l10 = l10 + 1) {
			fRec12[l10] = 0.0f;
		}
		for (int l11 = 0; l11 < 2; l11 = l11 + 1) {
			fRec19[l11] = 0.0f;
		}
		for (int l12 = 0; l12 < 2; l12 = l12 + 1) {
			fRec18[l12] = 0.0f;
		}
		for (int l13 = 0; l13 < 32768; l13 = l13 + 1) {
			fVec5[l13] = 0.0f;
		}
		for (int l14 = 0; l14 < 8192; l14 = l14 + 1) {
			fVec6[l14] = 0.0f;
		}
		for (int l15 = 0; l15 < 2; l15 = l15 + 1) {
			fRec16[l15] = 0.0f;
		}
		for (int l16 = 0; l16 < 2; l16 = l16 + 1) {
			fRec23[l16] = 0.0f;
		}
		for (int l17 = 0; l17 < 2; l17 = l17 + 1) {
			fRec22[l17] = 0.0f;
		}
		for (int l18 = 0; l18 < 32768; l18 = l18 + 1) {
			fVec7[l18] = 0.0f;
		}
		for (int l19 = 0; l19 < 4096; l19 = l19 + 1) {
			fVec8[l19] = 0.0f;
		}
		for (int l20 = 0; l20 < 2; l20 = l20 + 1) {
			fRec20[l20] = 0.0f;
		}
		for (int l21 = 0; l21 < 2; l21 = l21 + 1) {
			fRec27[l21] = 0.0f;
		}
		for (int l22 = 0; l22 < 2; l22 = l22 + 1) {
			fRec26[l22] = 0.0f;
		}
		for (int l23 = 0; l23 < 65536; l23 = l23 + 1) {
			fVec9[l23] = 0.0f;
		}
		for (int l24 = 0; l24 < 16384; l24 = l24 + 1) {
			fVec10[l24] = 0.0f;
		}
		for (int l25 = 0; l25 < 8192; l25 = l25 + 1) {
			fVec11[l25] = 0.0f;
		}
		for (int l26 = 0; l26 < 2; l26 = l26 + 1) {
			fRec24[l26] = 0.0f;
		}
		for (int l27 = 0; l27 < 2; l27 = l27 + 1) {
			fRec31[l27] = 0.0f;
		}
		for (int l28 = 0; l28 < 2; l28 = l28 + 1) {
			fRec30[l28] = 0.0f;
		}
		for (int l29 = 0; l29 < 65536; l29 = l29 + 1) {
			fVec12[l29] = 0.0f;
		}
		for (int l30 = 0; l30 < 8192; l30 = l30 + 1) {
			fVec13[l30] = 0.0f;
		}
		for (int l31 = 0; l31 < 2; l31 = l31 + 1) {
			fRec28[l31] = 0.0f;
		}
		for (int l32 = 0; l32 < 2; l32 = l32 + 1) {
			fRec35[l32] = 0.0f;
		}
		for (int l33 = 0; l33 < 2; l33 = l33 + 1) {
			fRec34[l33] = 0.0f;
		}
		for (int l34 = 0; l34 < 65536; l34 = l34 + 1) {
			fVec14[l34] = 0.0f;
		}
		for (int l35 = 0; l35 < 8192; l35 = l35 + 1) {
			fVec15[l35] = 0.0f;
		}
		for (int l36 = 0; l36 < 2; l36 = l36 + 1) {
			fRec32[l36] = 0.0f;
		}
		for (int l37 = 0; l37 < 2; l37 = l37 + 1) {
			fRec39[l37] = 0.0f;
		}
		for (int l38 = 0; l38 < 2; l38 = l38 + 1) {
			fRec38[l38] = 0.0f;
		}
		for (int l39 = 0; l39 < 65536; l39 = l39 + 1) {
			fVec16[l39] = 0.0f;
		}
		for (int l40 = 0; l40 < 4096; l40 = l40 + 1) {
			fVec17[l40] = 0.0f;
		}
		for (int l41 = 0; l41 < 2; l41 = l41 + 1) {
			fRec36[l41] = 0.0f;
		}
		for (int l42 = 0; l42 < 3; l42 = l42 + 1) {
			fRec0[l42] = 0.0f;
		}
		for (int l43 = 0; l43 < 3; l43 = l43 + 1) {
			fRec1[l43] = 0.0f;
		}
		for (int l44 = 0; l44 < 3; l44 = l44 + 1) {
			fRec2[l44] = 0.0f;
		}
		for (int l45 = 0; l45 < 3; l45 = l45 + 1) {
			fRec3[l45] = 0.0f;
		}
		for (int l46 = 0; l46 < 3; l46 = l46 + 1) {
			fRec4[l46] = 0.0f;
		}
		for (int l47 = 0; l47 < 3; l47 = l47 + 1) {
			fRec5[l47] = 0.0f;
		}
		for (int l48 = 0; l48 < 3; l48 = l48 + 1) {
			fRec6[l48] = 0.0f;
		}
		for (int l49 = 0; l49 < 3; l49 = l49 + 1) {
			fRec7[l49] = 0.0f;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxHall* clone() {
		return new FxHall();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Hall");
		ui_interface->addHorizontalSlider("damp", &fHslider1, FAUSTFLOAT(6e+03f), FAUSTFLOAT(1.5e+03f), FAUSTFLOAT(2e+04f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("low", &fHslider2, FAUSTFLOAT(4.0f), FAUSTFLOAT(0.5f), FAUSTFLOAT(2e+01f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("mid", &fHslider0, FAUSTFLOAT(3.0f), FAUSTFLOAT(0.3f), FAUSTFLOAT(16.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("pre", &fHslider3, FAUSTFLOAT(3e+01f), FAUSTFLOAT(1e+01f), FAUSTFLOAT(1e+02f), FAUSTFLOAT(1e-05f));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		float fSlow0 = float(fHslider0);
		float fSlow1 = std::exp(-(fConst2 / fSlow0));
		float fSlow2 = FxHall_faustpower2_f(fSlow1);
		float fSlow3 = 1.0f - fSlow2;
		float fSlow4 = std::cos(fConst3 * float(fHslider1));
		float fSlow5 = 1.0f - fSlow4 * fSlow2;
		float fSlow6 = std::sqrt(std::max<float>(0.0f, FxHall_faustpower2_f(fSlow5) / FxHall_faustpower2_f(fSlow3) + -1.0f));
		float fSlow7 = fSlow5 / fSlow3;
		float fSlow8 = fSlow7 - fSlow6;
		float fSlow9 = float(fHslider2);
		float fSlow10 = std::exp(-(fConst2 / fSlow9)) / fSlow1 + -1.0f;
		float fSlow11 = fSlow1 * (fSlow6 + (1.0f - fSlow7));
		int iSlow12 = int(std::min<float>(8192.0f, std::max<float>(0.0f, fConst9 * float(fHslider3))));
		float fSlow13 = std::exp(-(fConst12 / fSlow0));
		float fSlow14 = FxHall_faustpower2_f(fSlow13);
		float fSlow15 = 1.0f - fSlow14;
		float fSlow16 = 1.0f - fSlow14 * fSlow4;
		float fSlow17 = std::sqrt(std::max<float>(0.0f, FxHall_faustpower2_f(fSlow16) / FxHall_faustpower2_f(fSlow15) + -1.0f));
		float fSlow18 = fSlow16 / fSlow15;
		float fSlow19 = fSlow18 - fSlow17;
		float fSlow20 = std::exp(-(fConst12 / fSlow9)) / fSlow13 + -1.0f;
		float fSlow21 = fSlow13 * (fSlow17 + (1.0f - fSlow18));
		float fSlow22 = std::exp(-(fConst17 / fSlow0));
		float fSlow23 = FxHall_faustpower2_f(fSlow22);
		float fSlow24 = 1.0f - fSlow23;
		float fSlow25 = 1.0f - fSlow4 * fSlow23;
		float fSlow26 = std::sqrt(std::max<float>(0.0f, FxHall_faustpower2_f(fSlow25) / FxHall_faustpower2_f(fSlow24) + -1.0f));
		float fSlow27 = fSlow25 / fSlow24;
		float fSlow28 = fSlow27 - fSlow26;
		float fSlow29 = std::exp(-(fConst17 / fSlow9)) / fSlow22 + -1.0f;
		float fSlow30 = fSlow22 * (fSlow26 + (1.0f - fSlow27));
		float fSlow31 = std::exp(-(fConst22 / fSlow0));
		float fSlow32 = FxHall_faustpower2_f(fSlow31);
		float fSlow33 = 1.0f - fSlow32;
		float fSlow34 = 1.0f - fSlow4 * fSlow32;
		float fSlow35 = std::sqrt(std::max<float>(0.0f, FxHall_faustpower2_f(fSlow34) / FxHall_faustpower2_f(fSlow33) + -1.0f));
		float fSlow36 = fSlow34 / fSlow33;
		float fSlow37 = fSlow36 - fSlow35;
		float fSlow38 = std::exp(-(fConst22 / fSlow9)) / fSlow31 + -1.0f;
		float fSlow39 = fSlow31 * (fSlow35 + (1.0f - fSlow36));
		float fSlow40 = std::exp(-(fConst27 / fSlow0));
		float fSlow41 = FxHall_faustpower2_f(fSlow40);
		float fSlow42 = 1.0f - fSlow41;
		float fSlow43 = 1.0f - fSlow4 * fSlow41;
		float fSlow44 = std::sqrt(std::max<float>(0.0f, FxHall_faustpower2_f(fSlow43) / FxHall_faustpower2_f(fSlow42) + -1.0f));
		float fSlow45 = fSlow43 / fSlow42;
		float fSlow46 = fSlow45 - fSlow44;
		float fSlow47 = std::exp(-(fConst27 / fSlow9)) / fSlow40 + -1.0f;
		float fSlow48 = fSlow40 * (fSlow44 + (1.0f - fSlow45));
		float fSlow49 = std::exp(-(fConst32 / fSlow0));
		float fSlow50 = FxHall_faustpower2_f(fSlow49);
		float fSlow51 = 1.0f - fSlow50;
		float fSlow52 = 1.0f - fSlow4 * fSlow50;
		float fSlow53 = std::sqrt(std::max<float>(0.0f, FxHall_faustpower2_f(fSlow52) / FxHall_faustpower2_f(fSlow51) + -1.0f));
		float fSlow54 = fSlow52 / fSlow51;
		float fSlow55 = fSlow54 - fSlow53;
		float fSlow56 = std::exp(-(fConst32 / fSlow9)) / fSlow49 + -1.0f;
		float fSlow57 = fSlow49 * (fSlow53 + (1.0f - fSlow54));
		float fSlow58 = std::exp(-(fConst37 / fSlow0));
		float fSlow59 = FxHall_faustpower2_f(fSlow58);
		float fSlow60 = 1.0f - fSlow59;
		float fSlow61 = 1.0f - fSlow4 * fSlow59;
		float fSlow62 = std::sqrt(std::max<float>(0.0f, FxHall_faustpower2_f(fSlow61) / FxHall_faustpower2_f(fSlow60) + -1.0f));
		float fSlow63 = fSlow61 / fSlow60;
		float fSlow64 = fSlow63 - fSlow62;
		float fSlow65 = std::exp(-(fConst37 / fSlow9)) / fSlow58 + -1.0f;
		float fSlow66 = fSlow58 * (fSlow62 + (1.0f - fSlow63));
		float fSlow67 = std::exp(-(fConst42 / fSlow0));
		float fSlow68 = FxHall_faustpower2_f(fSlow67);
		float fSlow69 = 1.0f - fSlow68;
		float fSlow70 = 1.0f - fSlow4 * fSlow68;
		float fSlow71 = std::sqrt(std::max<float>(0.0f, FxHall_faustpower2_f(fSlow70) / FxHall_faustpower2_f(fSlow69) + -1.0f));
		float fSlow72 = fSlow70 / fSlow69;
		float fSlow73 = fSlow72 - fSlow71;
		float fSlow74 = std::exp(-(fConst42 / fSlow9)) / fSlow67 + -1.0f;
		float fSlow75 = fSlow67 * (fSlow71 + (1.0f - fSlow72));
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			fRec11[0] = -(fConst6 * (fConst5 * fRec11[1] - (fRec4[1] + fRec4[2])));
			fRec10[0] = fSlow11 * (fRec4[1] + fSlow10 * fRec11[0]) + fSlow8 * fRec10[1];
			fVec0[IOTA0 & 65535] = 0.35355338f * fRec10[0] + 1e-20f;
			fVec1[IOTA0 & 16383] = float(input0[i0]);
			float fTemp0 = 0.3f * fVec1[(IOTA0 - iSlow12) & 16383];
			float fTemp1 = fTemp0 + fVec0[(IOTA0 - iConst8) & 65535] - 0.6f * fRec8[1];
			fVec2[IOTA0 & 8191] = fTemp1;
			fRec8[0] = fVec2[(IOTA0 - iConst10) & 8191];
			float fRec9 = 0.6f * fTemp1;
			fRec15[0] = -(fConst6 * (fConst5 * fRec15[1] - (fRec0[1] + fRec0[2])));
			fRec14[0] = fSlow21 * (fRec0[1] + fSlow20 * fRec15[0]) + fSlow19 * fRec14[1];
			fVec3[IOTA0 & 32767] = 0.35355338f * fRec14[0] + 1e-20f;
			float fTemp2 = fVec3[(IOTA0 - iConst14) & 32767] + fTemp0 - 0.6f * fRec12[1];
			fVec4[IOTA0 & 4095] = fTemp2;
			fRec12[0] = fVec4[(IOTA0 - iConst15) & 4095];
			float fRec13 = 0.6f * fTemp2;
			float fTemp3 = fRec13 + fRec9;
			fRec19[0] = -(fConst6 * (fConst5 * fRec19[1] - (fRec2[1] + fRec2[2])));
			fRec18[0] = fSlow30 * (fRec2[1] + fSlow29 * fRec19[0]) + fSlow28 * fRec18[1];
			fVec5[IOTA0 & 32767] = 0.35355338f * fRec18[0] + 1e-20f;
			float fTemp4 = fVec5[(IOTA0 - iConst19) & 32767] - (fTemp0 + 0.6f * fRec16[1]);
			fVec6[IOTA0 & 8191] = fTemp4;
			fRec16[0] = fVec6[(IOTA0 - iConst20) & 8191];
			float fRec17 = 0.6f * fTemp4;
			fRec23[0] = -(fConst6 * (fConst5 * fRec23[1] - (fRec6[1] + fRec6[2])));
			fRec22[0] = fSlow39 * (fRec6[1] + fSlow38 * fRec23[0]) + fSlow37 * fRec22[1];
			fVec7[IOTA0 & 32767] = 0.35355338f * fRec22[0] + 1e-20f;
			float fTemp5 = fVec7[(IOTA0 - iConst24) & 32767] - (fTemp0 + 0.6f * fRec20[1]);
			fVec8[IOTA0 & 4095] = fTemp5;
			fRec20[0] = fVec8[(IOTA0 - iConst25) & 4095];
			float fRec21 = 0.6f * fTemp5;
			float fTemp6 = fRec21 + fRec17 + fTemp3;
			fRec27[0] = -(fConst6 * (fConst5 * fRec27[1] - (fRec1[1] + fRec1[2])));
			fRec26[0] = fSlow48 * (fRec1[1] + fSlow47 * fRec27[0]) + fSlow46 * fRec26[1];
			fVec9[IOTA0 & 65535] = 0.35355338f * fRec26[0] + 1e-20f;
			fVec10[IOTA0 & 16383] = float(input1[i0]);
			float fTemp7 = 0.3f * fVec10[(IOTA0 - iSlow12) & 16383];
			float fTemp8 = fTemp7 + 0.6f * fRec24[1] + fVec9[(IOTA0 - iConst29) & 65535];
			fVec11[IOTA0 & 8191] = fTemp8;
			fRec24[0] = fVec11[(IOTA0 - iConst30) & 8191];
			float fRec25 = -(0.6f * fTemp8);
			fRec31[0] = -(fConst6 * (fConst5 * fRec31[1] - (fRec5[1] + fRec5[2])));
			fRec30[0] = fSlow57 * (fRec5[1] + fSlow56 * fRec31[0]) + fSlow55 * fRec30[1];
			fVec12[IOTA0 & 65535] = 0.35355338f * fRec30[0] + 1e-20f;
			float fTemp9 = fVec12[(IOTA0 - iConst34) & 65535] + fTemp7 + 0.6f * fRec28[1];
			fVec13[IOTA0 & 8191] = fTemp9;
			fRec28[0] = fVec13[(IOTA0 - iConst35) & 8191];
			float fRec29 = -(0.6f * fTemp9);
			fRec35[0] = -(fConst6 * (fConst5 * fRec35[1] - (fRec3[1] + fRec3[2])));
			fRec34[0] = fSlow66 * (fRec3[1] + fSlow65 * fRec35[0]) + fSlow64 * fRec34[1];
			fVec14[IOTA0 & 65535] = 0.35355338f * fRec34[0] + 1e-20f;
			float fTemp10 = 0.6f * fRec32[1] + fVec14[(IOTA0 - iConst39) & 65535];
			fVec15[IOTA0 & 8191] = fTemp10 - fTemp7;
			fRec32[0] = fVec15[(IOTA0 - iConst40) & 8191];
			float fRec33 = 0.6f * (fTemp7 - fTemp10);
			fRec39[0] = -(fConst6 * (fConst5 * fRec39[1] - (fRec7[1] + fRec7[2])));
			fRec38[0] = fSlow75 * (fRec7[1] + fSlow74 * fRec39[0]) + fSlow73 * fRec38[1];
			fVec16[IOTA0 & 65535] = 0.35355338f * fRec38[0] + 1e-20f;
			float fTemp11 = 0.6f * fRec36[1] + fVec16[(IOTA0 - iConst44) & 65535];
			fVec17[IOTA0 & 4095] = fTemp11 - fTemp7;
			fRec36[0] = fVec17[(IOTA0 - iConst45) & 4095];
			float fRec37 = 0.6f * (fTemp7 - fTemp11);
			fRec0[0] = fRec36[1] + fRec32[1] + fRec28[1] + fRec24[1] + fRec20[1] + fRec16[1] + fRec8[1] + fRec12[1] + fRec37 + fRec33 + fRec29 + fRec25 + fTemp6;
			fRec1[0] = fRec20[1] + fRec16[1] + fRec8[1] + fRec12[1] + fTemp6 - (fRec36[1] + fRec32[1] + fRec28[1] + fRec24[1] + fRec37 + fRec33 + fRec25 + fRec29);
			float fTemp12 = fRec17 + fRec21;
			fRec2[0] = fRec28[1] + fRec24[1] + fRec8[1] + fRec12[1] + fRec29 + fRec25 + fTemp3 - (fRec36[1] + fRec32[1] + fRec20[1] + fRec16[1] + fRec37 + fRec33 + fTemp12);
			fRec3[0] = fRec36[1] + fRec32[1] + fRec8[1] + fRec12[1] + fRec37 + fRec33 + fTemp3 - (fRec28[1] + fRec24[1] + fRec20[1] + fRec16[1] + fRec29 + fRec25 + fTemp12);
			float fTemp13 = fRec9 + fRec21;
			float fTemp14 = fRec13 + fRec17;
			fRec4[0] = fRec32[1] + fRec24[1] + fRec16[1] + fRec12[1] + fRec33 + fRec25 + fTemp14 - (fRec36[1] + fRec28[1] + fRec20[1] + fRec8[1] + fRec37 + fRec29 + fTemp13);
			fRec5[0] = fRec36[1] + fRec28[1] + fRec16[1] + fRec12[1] + fRec37 + fRec29 + fTemp14 - (fRec32[1] + fRec24[1] + fRec20[1] + fRec8[1] + fRec33 + fRec25 + fTemp13);
			float fTemp15 = fRec9 + fRec17;
			float fTemp16 = fRec13 + fRec21;
			fRec6[0] = fRec36[1] + fRec24[1] + fRec20[1] + fRec12[1] + fRec37 + fRec25 + fTemp16 - (fRec32[1] + fRec28[1] + fRec16[1] + fRec8[1] + fRec33 + fRec29 + fTemp15);
			fRec7[0] = fRec32[1] + fRec28[1] + fRec20[1] + fRec12[1] + fRec33 + fRec29 + fTemp16 - (fRec36[1] + fRec24[1] + fRec16[1] + fRec8[1] + fRec37 + fRec25 + fTemp15);
			output0[i0] = FAUSTFLOAT(0.592f * (fRec1[0] + fRec2[0]));
			output1[i0] = FAUSTFLOAT(0.592f * (fRec1[0] - fRec2[0]));
			fRec11[1] = fRec11[0];
			fRec10[1] = fRec10[0];
			IOTA0 = IOTA0 + 1;
			fRec8[1] = fRec8[0];
			fRec15[1] = fRec15[0];
			fRec14[1] = fRec14[0];
			fRec12[1] = fRec12[0];
			fRec19[1] = fRec19[0];
			fRec18[1] = fRec18[0];
			fRec16[1] = fRec16[0];
			fRec23[1] = fRec23[0];
			fRec22[1] = fRec22[0];
			fRec20[1] = fRec20[0];
			fRec27[1] = fRec27[0];
			fRec26[1] = fRec26[0];
			fRec24[1] = fRec24[0];
			fRec31[1] = fRec31[0];
			fRec30[1] = fRec30[0];
			fRec28[1] = fRec28[0];
			fRec35[1] = fRec35[0];
			fRec34[1] = fRec34[0];
			fRec32[1] = fRec32[0];
			fRec39[1] = fRec39[0];
			fRec38[1] = fRec38[0];
			fRec36[1] = fRec36[0];
			fRec0[2] = fRec0[1];
			fRec0[1] = fRec0[0];
			fRec1[2] = fRec1[1];
			fRec1[1] = fRec1[0];
			fRec2[2] = fRec2[1];
			fRec2[1] = fRec2[0];
			fRec3[2] = fRec3[1];
			fRec3[1] = fRec3[0];
			fRec4[2] = fRec4[1];
			fRec4[1] = fRec4[0];
			fRec5[2] = fRec5[1];
			fRec5[1] = fRec5[0];
			fRec6[2] = fRec6[1];
			fRec6[1] = fRec6[0];
			fRec7[2] = fRec7[1];
			fRec7[1] = fRec7[0];
		}
	}

};

static const Knob kHall[] { { "low", "Low time", 0.5f, 20.0f, 4.0f, 1, "s", 0, nullptr }, { "mid", "Mid time", 0.3f, 16.0f, 3.0f, 1, "s", 0, nullptr }, { "damp", "High damp", 1500.0f, 20000.0f, 6000.0f, 1, "Hz", 0, nullptr }, { "pre", "Pre-delay", 10.0f, 100.0f, 30.0f, 0, "ms", 0, nullptr }, { "dry", "Dry", 0.0f, 1.0f, 1.0f, 0, "%", 0, nullptr } };

// ---------------- Shimmer
/* ------------------------------------------------------------
name: "faust_Shimmer"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxShimmer -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0
------------------------------------------------------------ */



/* link with : "" */




static float FxShimmer_faustpower2_f(float value) {
	return value * value;
}

class FxShimmer : public dsp {
	
 private:
	
	int IOTA0;
	float fVec0[1024];
	float fRec7[2];
	float fVec1[8192];
	float fRec6[2];
	FAUSTFLOAT fHslider0;
	float fVec2[4096];
	float fRec4[2];
	float fVec3[4096];
	FAUSTFLOAT fHslider1;
	int fSampleRate;
	float fConst1;
	FAUSTFLOAT fHslider2;
	float fRec20[2];
	float fRec19[3];
	float fVec4[2];
	float fConst2;
	float fConst3;
	float fConst4;
	float fRec18[2];
	float fRec22[3];
	float fVec5[2];
	float fRec21[2];
	FAUSTFLOAT fHslider3;
	float fRec17[3];
	float fVec6[256];
	float fRec15[2];
	float fVec7[128];
	float fRec13[2];
	float fVec8[512];
	float fRec11[2];
	float fVec9[512];
	float fRec9[2];
	float fRec2[2];
	float fVec10[1024];
	float fRec26[2];
	float fVec11[8192];
	float fRec25[2];
	float fVec12[2048];
	float fRec23[2];
	float fVec13[2048];
	float fRec3[2];
	float fRec0[131072];
	float fRec1[131072];
	
 public:
	FxShimmer() {}

	void metadata(Meta* m) { 
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/tabulateNd", "Copyright (C) 2023 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/version", "1.12.0");
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxShimmer -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0");
		m->declare("delays.lib/name", "Faust Delay Library");
		m->declare("delays.lib/version", "1.1.0");
		m->declare("filename", "faust_Shimmer.dsp");
		m->declare("filters.lib/fir:author", "Julius O. Smith III");
		m->declare("filters.lib/fir:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/fir:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/highpass:author", "Julius O. Smith III");
		m->declare("filters.lib/highpass:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/iir:author", "Julius O. Smith III");
		m->declare("filters.lib/iir:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/iir:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/lowpass0_highpass1", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass0_highpass1:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/name", "Faust Filters Library");
		m->declare("filters.lib/tf1:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf1s:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1s:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1s:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf2:author", "Julius O. Smith III");
		m->declare("filters.lib/tf2:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf2:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf2s:author", "Julius O. Smith III");
		m->declare("filters.lib/tf2s:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf2s:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/version", "1.3.0");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("misceffects.lib/name", "Misc Effects Library");
		m->declare("misceffects.lib/version", "2.4.0");
		m->declare("name", "faust_Shimmer");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
		m->declare("reverbs.lib/dattorro_rev:author", "Jakob Zerbian");
		m->declare("reverbs.lib/dattorro_rev:licence", "MIT-style STK-4.3 license");
		m->declare("reverbs.lib/name", "Faust Reverb Library");
		m->declare("reverbs.lib/version", "1.2.1");
		m->declare("routes.lib/name", "Faust Signal Routing Library");
		m->declare("routes.lib/version", "1.2.0");
		m->declare("signals.lib/name", "Faust Signal Routing Library");
		m->declare("signals.lib/version", "1.5.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		float fConst0 = std::min<float>(1.92e+05f, std::max<float>(1.0f, float(fSampleRate)));
		fConst1 = 3.1415927f / fConst0;
		fConst2 = 1.0f / std::tan(502.65482f / fConst0);
		fConst3 = 1.0f - fConst2;
		fConst4 = 1.0f / (fConst2 + 1.0f);
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(0.8f);
		fHslider1 = FAUSTFLOAT(5e+03f);
		fHslider2 = FAUSTFLOAT(12.0f);
		fHslider3 = FAUSTFLOAT(0.5f);
	}
	
	virtual void instanceClear() {
		IOTA0 = 0;
		for (int l0 = 0; l0 < 1024; l0 = l0 + 1) {
			fVec0[l0] = 0.0f;
		}
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			fRec7[l1] = 0.0f;
		}
		for (int l2 = 0; l2 < 8192; l2 = l2 + 1) {
			fVec1[l2] = 0.0f;
		}
		for (int l3 = 0; l3 < 2; l3 = l3 + 1) {
			fRec6[l3] = 0.0f;
		}
		for (int l4 = 0; l4 < 4096; l4 = l4 + 1) {
			fVec2[l4] = 0.0f;
		}
		for (int l5 = 0; l5 < 2; l5 = l5 + 1) {
			fRec4[l5] = 0.0f;
		}
		for (int l6 = 0; l6 < 4096; l6 = l6 + 1) {
			fVec3[l6] = 0.0f;
		}
		for (int l7 = 0; l7 < 2; l7 = l7 + 1) {
			fRec20[l7] = 0.0f;
		}
		for (int l8 = 0; l8 < 3; l8 = l8 + 1) {
			fRec19[l8] = 0.0f;
		}
		for (int l9 = 0; l9 < 2; l9 = l9 + 1) {
			fVec4[l9] = 0.0f;
		}
		for (int l10 = 0; l10 < 2; l10 = l10 + 1) {
			fRec18[l10] = 0.0f;
		}
		for (int l11 = 0; l11 < 3; l11 = l11 + 1) {
			fRec22[l11] = 0.0f;
		}
		for (int l12 = 0; l12 < 2; l12 = l12 + 1) {
			fVec5[l12] = 0.0f;
		}
		for (int l13 = 0; l13 < 2; l13 = l13 + 1) {
			fRec21[l13] = 0.0f;
		}
		for (int l14 = 0; l14 < 3; l14 = l14 + 1) {
			fRec17[l14] = 0.0f;
		}
		for (int l15 = 0; l15 < 256; l15 = l15 + 1) {
			fVec6[l15] = 0.0f;
		}
		for (int l16 = 0; l16 < 2; l16 = l16 + 1) {
			fRec15[l16] = 0.0f;
		}
		for (int l17 = 0; l17 < 128; l17 = l17 + 1) {
			fVec7[l17] = 0.0f;
		}
		for (int l18 = 0; l18 < 2; l18 = l18 + 1) {
			fRec13[l18] = 0.0f;
		}
		for (int l19 = 0; l19 < 512; l19 = l19 + 1) {
			fVec8[l19] = 0.0f;
		}
		for (int l20 = 0; l20 < 2; l20 = l20 + 1) {
			fRec11[l20] = 0.0f;
		}
		for (int l21 = 0; l21 < 512; l21 = l21 + 1) {
			fVec9[l21] = 0.0f;
		}
		for (int l22 = 0; l22 < 2; l22 = l22 + 1) {
			fRec9[l22] = 0.0f;
		}
		for (int l23 = 0; l23 < 2; l23 = l23 + 1) {
			fRec2[l23] = 0.0f;
		}
		for (int l24 = 0; l24 < 1024; l24 = l24 + 1) {
			fVec10[l24] = 0.0f;
		}
		for (int l25 = 0; l25 < 2; l25 = l25 + 1) {
			fRec26[l25] = 0.0f;
		}
		for (int l26 = 0; l26 < 8192; l26 = l26 + 1) {
			fVec11[l26] = 0.0f;
		}
		for (int l27 = 0; l27 < 2; l27 = l27 + 1) {
			fRec25[l27] = 0.0f;
		}
		for (int l28 = 0; l28 < 2048; l28 = l28 + 1) {
			fVec12[l28] = 0.0f;
		}
		for (int l29 = 0; l29 < 2; l29 = l29 + 1) {
			fRec23[l29] = 0.0f;
		}
		for (int l30 = 0; l30 < 2048; l30 = l30 + 1) {
			fVec13[l30] = 0.0f;
		}
		for (int l31 = 0; l31 < 2; l31 = l31 + 1) {
			fRec3[l31] = 0.0f;
		}
		for (int l32 = 0; l32 < 131072; l32 = l32 + 1) {
			fRec0[l32] = 0.0f;
		}
		for (int l33 = 0; l33 < 131072; l33 = l33 + 1) {
			fRec1[l33] = 0.0f;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxShimmer* clone() {
		return new FxShimmer();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Shimmer");
		ui_interface->addHorizontalSlider("amount", &fHslider3, FAUSTFLOAT(0.5f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("pitch", &fHslider2, FAUSTFLOAT(12.0f), FAUSTFLOAT(-12.0f), FAUSTFLOAT(24.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("size", &fHslider0, FAUSTFLOAT(0.8f), FAUSTFLOAT(0.2f), FAUSTFLOAT(0.97f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("tone", &fHslider1, FAUSTFLOAT(5e+03f), FAUSTFLOAT(8e+02f), FAUSTFLOAT(1.2e+04f), FAUSTFLOAT(1e-05f));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		float fSlow0 = float(fHslider0);
		float fSlow1 = std::tan(fConst1 * float(fHslider1));
		float fSlow2 = 2.0f * (1.0f - 1.0f / FxShimmer_faustpower2_f(fSlow1));
		float fSlow3 = 1.0f / fSlow1;
		float fSlow4 = (fSlow3 + -1.4142135f) / fSlow1 + 1.0f;
		float fSlow5 = 1.0f / ((fSlow3 + 1.4142135f) / fSlow1 + 1.0f);
		float fSlow6 = std::pow(2.0f, 0.083333336f * float(fHslider2));
		float fSlow7 = 0.75f * float(fHslider3);
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			float fTemp0 = 0.7f * fRec7[1] + fRec3[1];
			fVec0[IOTA0 & 1023] = fTemp0;
			fRec7[0] = fVec0[(IOTA0 - 908) & 1023];
			float fRec8 = -(0.7f * fTemp0);
			fVec1[IOTA0 & 8191] = fRec8 + fRec7[1];
			fRec6[0] = 0.12f * fRec6[1] + 0.88f * fVec1[(IOTA0 - 4217) & 8191];
			float fTemp1 = fSlow0 * fRec6[0] - 0.5f * fRec4[1];
			fVec2[IOTA0 & 4095] = fTemp1;
			fRec4[0] = fVec2[(IOTA0 - 2656) & 4095];
			float fRec5 = 0.5f * fTemp1;
			fVec3[IOTA0 & 4095] = fRec5 + fRec4[1];
			fRec20[0] = std::fmod(fRec20[1] + 4097.0f - fSlow6, 4096.0f);
			float fTemp2 = fRec20[0] + 4096.0f;
			int iTemp3 = int(fTemp2);
			int iTemp4 = std::min<int>(65537, std::max<int>(0, iTemp3 + 1)) + 1;
			float fTemp5 = std::floor(fTemp2);
			float fTemp6 = fRec20[0] + (4096.0f - fTemp5);
			int iTemp7 = std::min<int>(65537, std::max<int>(0, iTemp3)) + 1;
			float fTemp8 = fTemp5 + (-4095.0f - fRec20[0]);
			float fTemp9 = std::min<float>(0.0009765625f * fRec20[0], 1.0f);
			float fTemp10 = 1.0f - fTemp9;
			int iTemp11 = int(fRec20[0]);
			int iTemp12 = std::min<int>(65537, std::max<int>(0, iTemp11 + 1)) + 1;
			float fTemp13 = std::floor(fRec20[0]);
			float fTemp14 = fRec20[0] - fTemp13;
			int iTemp15 = std::min<int>(65537, std::max<int>(0, iTemp11)) + 1;
			float fTemp16 = fTemp13 + (1.0f - fRec20[0]);
			fRec19[0] = fTemp9 * (fTemp16 * fRec1[(IOTA0 - iTemp15) & 131071] + fTemp14 * fRec1[(IOTA0 - iTemp12) & 131071]) + fTemp10 * (fTemp8 * fRec1[(IOTA0 - iTemp7) & 131071] + fTemp6 * fRec1[(IOTA0 - iTemp4) & 131071]) - fSlow5 * (fSlow4 * fRec19[2] + fSlow2 * fRec19[1]);
			float fTemp17 = fSlow5 * (fRec19[2] + fRec19[0] + 2.0f * fRec19[1]);
			fVec4[0] = fTemp17;
			fRec18[0] = -(fConst4 * (fConst3 * fRec18[1] - fConst2 * (fTemp17 - fVec4[1])));
			fRec22[0] = (fRec0[(IOTA0 - iTemp15) & 131071] * fTemp16 + fTemp14 * fRec0[(IOTA0 - iTemp12) & 131071]) * fTemp9 + (fRec0[(IOTA0 - iTemp7) & 131071] * fTemp8 + fTemp6 * fRec0[(IOTA0 - iTemp4) & 131071]) * fTemp10 - fSlow5 * (fSlow4 * fRec22[2] + fSlow2 * fRec22[1]);
			float fTemp18 = fSlow5 * (fRec22[2] + fRec22[0] + 2.0f * fRec22[1]);
			fVec5[0] = fTemp18;
			fRec21[0] = -(fConst4 * (fConst3 * fRec21[1] - fConst2 * (fTemp18 - fVec5[1])));
			fRec17[0] = 0.0005f * fRec17[2] + 0.49975f * (fSlow7 * (tanhf(fRec21[0]) + tanhf(fRec18[0])) + float(input0[i0]) + float(input1[i0]));
			float fTemp19 = fRec17[0] - 0.75f * fRec15[1];
			fVec6[IOTA0 & 255] = fTemp19;
			fRec15[0] = fVec6[(IOTA0 - 142) & 255];
			float fRec16 = 0.75f * fTemp19;
			float fTemp20 = fRec16 + fRec15[1] - 0.75f * fRec13[1];
			fVec7[IOTA0 & 127] = fTemp20;
			fRec13[0] = fVec7[(IOTA0 - 107) & 127];
			float fRec14 = 0.75f * fTemp20;
			float fTemp21 = fRec14 + fRec13[1] - 0.625f * fRec11[1];
			fVec8[IOTA0 & 511] = fTemp21;
			fRec11[0] = fVec8[(IOTA0 - 379) & 511];
			float fRec12 = 0.625f * fTemp21;
			float fTemp22 = fRec12 + fRec11[1] - 0.625f * fRec9[1];
			fVec9[IOTA0 & 511] = fTemp22;
			fRec9[0] = fVec9[(IOTA0 - 277) & 511];
			float fRec10 = 0.625f * fTemp22;
			fRec2[0] = fRec9[1] + fRec10 + fSlow0 * fVec3[(IOTA0 - 2656) & 4095];
			float fTemp23 = 0.7f * fRec26[1] + fRec2[1];
			fVec10[IOTA0 & 1023] = fTemp23;
			fRec26[0] = fVec10[(IOTA0 - 672) & 1023];
			float fRec27 = -(0.7f * fTemp23);
			fVec11[IOTA0 & 8191] = fRec27 + fRec26[1];
			fRec25[0] = 0.12f * fRec25[1] + 0.88f * fVec11[(IOTA0 - 4453) & 8191];
			float fTemp24 = fSlow0 * fRec25[0] - 0.5f * fRec23[1];
			fVec12[IOTA0 & 2047] = fTemp24;
			fRec23[0] = fVec12[(IOTA0 - 1800) & 2047];
			float fRec24 = 0.5f * fTemp24;
			fVec13[IOTA0 & 2047] = fRec24 + fRec23[1];
			fRec3[0] = fRec10 + fRec9[1] + fSlow0 * fVec13[(IOTA0 - 1800) & 2047];
			fRec0[IOTA0 & 131071] = fRec2[0];
			fRec1[IOTA0 & 131071] = fRec3[0];
			output0[i0] = FAUSTFLOAT(1.1f * fRec0[IOTA0 & 131071]);
			output1[i0] = FAUSTFLOAT(1.1f * fRec1[IOTA0 & 131071]);
			IOTA0 = IOTA0 + 1;
			fRec7[1] = fRec7[0];
			fRec6[1] = fRec6[0];
			fRec4[1] = fRec4[0];
			fRec20[1] = fRec20[0];
			fRec19[2] = fRec19[1];
			fRec19[1] = fRec19[0];
			fVec4[1] = fVec4[0];
			fRec18[1] = fRec18[0];
			fRec22[2] = fRec22[1];
			fRec22[1] = fRec22[0];
			fVec5[1] = fVec5[0];
			fRec21[1] = fRec21[0];
			fRec17[2] = fRec17[1];
			fRec17[1] = fRec17[0];
			fRec15[1] = fRec15[0];
			fRec13[1] = fRec13[0];
			fRec11[1] = fRec11[0];
			fRec9[1] = fRec9[0];
			fRec2[1] = fRec2[0];
			fRec26[1] = fRec26[0];
			fRec25[1] = fRec25[0];
			fRec23[1] = fRec23[0];
			fRec3[1] = fRec3[0];
		}
	}

};

static const Knob kShimmer[] { { "size", "Size", 0.2f, 0.97f, 0.8f, 0, "%", 0, nullptr }, { "amount", "Shimmer", 0.0f, 1.0f, 0.5f, 0, "%", 0, nullptr }, { "pitch", "Pitch", -12.0f, 24.0f, 12.0f, 2, "st", 37, nullptr }, { "tone", "Tone", 800.0f, 12000.0f, 5000.0f, 1, "Hz", 0, nullptr }, { "dry", "Dry", 0.0f, 1.0f, 1.0f, 0, "%", 0, nullptr } };

// ---------------- Tape
/* ------------------------------------------------------------
name: "faust_Tape"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxTape -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0
------------------------------------------------------------ */



/* link with : "" */




class FxTapeSIG0 {
	
  private:
	
	int iVec2[2];
	int iRec10[2];
	
  public:
	
	int getNumInputsFxTapeSIG0() {
		return 0;
	}
	int getNumOutputsFxTapeSIG0() {
		return 1;
	}
	
	void instanceInitFxTapeSIG0(int sample_rate) {
		for (int l5 = 0; l5 < 2; l5 = l5 + 1) {
			iVec2[l5] = 0;
		}
		for (int l6 = 0; l6 < 2; l6 = l6 + 1) {
			iRec10[l6] = 0;
		}
	}
	
	void fillFxTapeSIG0(int count, float* table) {
		for (int i1 = 0; i1 < count; i1 = i1 + 1) {
			iVec2[0] = 1;
			iRec10[0] = (iVec2[1] + iRec10[1]) % 65536;
			table[i1] = std::sin(9.58738e-05f * float(iRec10[0]));
			iVec2[1] = iVec2[0];
			iRec10[1] = iRec10[0];
		}
	}

};

static FxTapeSIG0* newFxTapeSIG0() { return (FxTapeSIG0*)new FxTapeSIG0(); }
static void deleteFxTapeSIG0(FxTapeSIG0* dsp) { delete dsp; }

static float FxTape_faustpower2_f(float value) {
	return value * value;
}
static float ftbl0FxTapeSIG0[65536];

class FxTape : public dsp {
	
 private:
	
	int iVec0[2];
	int iRec0[2];
	FAUSTFLOAT fHslider0;
	FAUSTFLOAT fHslider1;
	int fSampleRate;
	float fConst1;
	float fConst2;
	float fConst3;
	float fConst4;
	float fConst6;
	float fConst7;
	float fConst8;
	float fConst9;
	float fConst10;
	float fConst11;
	int IOTA0;
	float fVec1[8192];
	float fConst13;
	float fConst15;
	float fConst17;
	int iRec9[2];
	float fRec8[3];
	float fConst18;
	float fConst19;
	float fRec11[2];
	float fConst20;
	float fRec12[2];
	FAUSTFLOAT fHslider2;
	float fConst21;
	float fRec13[2];
	float fConst22;
	float fRec14[2];
	FAUSTFLOAT fHslider3;
	float fConst23;
	float fVec3[2];
	float fConst24;
	float fConst25;
	float fRec7[2];
	float fRec6[3];
	FAUSTFLOAT fHslider4;
	float fRec16[2];
	float fRec15[3];
	float fVec4[2];
	float fRec5[2];
	float fRec4[3];
	float fRec18[2];
	float fRec17[3];
	float fRec3[3];
	float fVec5[2];
	float fRec2[2];
	FAUSTFLOAT fHslider5;
	float fVec6[8192];
	float fVec7[2];
	float fRec24[2];
	float fRec23[3];
	float fRec26[2];
	float fRec25[3];
	float fVec8[2];
	float fRec22[2];
	float fRec21[3];
	float fRec28[2];
	float fRec27[3];
	float fRec20[3];
	float fVec9[2];
	float fRec19[2];
	
 public:
	FxTape() {}

	void metadata(Meta* m) { 
		m->declare("analyzers.lib/name", "Faust Analyzer Library");
		m->declare("analyzers.lib/version", "1.2.0");
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/tabulateNd", "Copyright (C) 2023 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/version", "1.12.0");
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxTape -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0");
		m->declare("delays.lib/fdelay4:author", "Julius O. Smith III");
		m->declare("delays.lib/fdelayltv:author", "Julius O. Smith III");
		m->declare("delays.lib/name", "Faust Delay Library");
		m->declare("delays.lib/version", "1.1.0");
		m->declare("filename", "faust_Tape.dsp");
		m->declare("filters.lib/filterbank:author", "Julius O. Smith III");
		m->declare("filters.lib/filterbank:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/filterbank:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/fir:author", "Julius O. Smith III");
		m->declare("filters.lib/fir:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/fir:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/highpass:author", "Julius O. Smith III");
		m->declare("filters.lib/highpass:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/highshelf:author", "Julius O. Smith III");
		m->declare("filters.lib/highshelf:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/highshelf:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/iir:author", "Julius O. Smith III");
		m->declare("filters.lib/iir:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/iir:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/lowpass0_highpass1", "MIT-style STK-4.3 license");
		m->declare("filters.lib/lowpass0_highpass1:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/name", "Faust Filters Library");
		m->declare("filters.lib/peak_eq:author", "Julius O. Smith III");
		m->declare("filters.lib/peak_eq:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/peak_eq:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf1:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf1s:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1s:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1s:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf2:author", "Julius O. Smith III");
		m->declare("filters.lib/tf2:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf2:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf2s:author", "Julius O. Smith III");
		m->declare("filters.lib/tf2s:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf2s:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/version", "1.3.0");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("name", "faust_Tape");
		m->declare("noises.lib/name", "Faust Noise Generator Library");
		m->declare("noises.lib/version", "1.4.0");
		m->declare("oscillators.lib/name", "Faust Oscillator Library");
		m->declare("oscillators.lib/version", "1.5.0");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
		FxTapeSIG0* sig0 = newFxTapeSIG0();
		sig0->instanceInitFxTapeSIG0(sample_rate);
		sig0->fillFxTapeSIG0(65536, ftbl0FxTapeSIG0);
		deleteFxTapeSIG0(sig0);
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		float fConst0 = std::min<float>(1.92e+05f, std::max<float>(1.0f, float(fSampleRate)));
		fConst1 = 3.1415927f / fConst0;
		fConst2 = 6.2831855f / fConst0;
		fConst3 = 2.8274333f / fConst0;
		fConst4 = 3.770443f / fConst0;
		float fConst5 = std::tan(12566.371f / fConst0);
		fConst6 = 1.0f / FxTape_faustpower2_f(fConst5);
		fConst7 = 2.0f * (1.0f - fConst6);
		fConst8 = 1.0f / fConst5;
		fConst9 = (fConst8 + -1.0f) / fConst5 + 1.0f;
		fConst10 = 1.0f / ((fConst8 + 1.0f) / fConst5 + 1.0f);
		fConst11 = tanhf(0.06f);
		float fConst12 = std::tan(43.982296f / fConst0);
		fConst13 = 2.0f * (1.0f - 1.0f / FxTape_faustpower2_f(fConst12));
		float fConst14 = 1.0f / fConst12;
		fConst15 = (fConst14 + -1.4142135f) / fConst12 + 1.0f;
		float fConst16 = (fConst14 + 1.4142135f) / fConst12 + 1.0f;
		fConst17 = 1.0f / fConst16;
		fConst18 = 12.0f / fConst16;
		fConst19 = 11.1f / fConst0;
		fConst20 = 7.3f / fConst0;
		fConst21 = 0.83f / fConst0;
		fConst22 = 0.55f / fConst0;
		fConst23 = 2.0833333e-05f * fConst0;
		fConst24 = 1.0f - fConst8;
		fConst25 = 1.0f / (fConst8 + 1.0f);
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(0.0f);
		fHslider1 = FAUSTFLOAT(1.0f);
		fHslider2 = FAUSTFLOAT(0.2f);
		fHslider3 = FAUSTFLOAT(0.2f);
		fHslider4 = FAUSTFLOAT(0.4f);
		fHslider5 = FAUSTFLOAT(0.0f);
	}
	
	virtual void instanceClear() {
		for (int l0 = 0; l0 < 2; l0 = l0 + 1) {
			iVec0[l0] = 0;
		}
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			iRec0[l1] = 0;
		}
		IOTA0 = 0;
		for (int l2 = 0; l2 < 8192; l2 = l2 + 1) {
			fVec1[l2] = 0.0f;
		}
		for (int l3 = 0; l3 < 2; l3 = l3 + 1) {
			iRec9[l3] = 0;
		}
		for (int l4 = 0; l4 < 3; l4 = l4 + 1) {
			fRec8[l4] = 0.0f;
		}
		for (int l7 = 0; l7 < 2; l7 = l7 + 1) {
			fRec11[l7] = 0.0f;
		}
		for (int l8 = 0; l8 < 2; l8 = l8 + 1) {
			fRec12[l8] = 0.0f;
		}
		for (int l9 = 0; l9 < 2; l9 = l9 + 1) {
			fRec13[l9] = 0.0f;
		}
		for (int l10 = 0; l10 < 2; l10 = l10 + 1) {
			fRec14[l10] = 0.0f;
		}
		for (int l11 = 0; l11 < 2; l11 = l11 + 1) {
			fVec3[l11] = 0.0f;
		}
		for (int l12 = 0; l12 < 2; l12 = l12 + 1) {
			fRec7[l12] = 0.0f;
		}
		for (int l13 = 0; l13 < 3; l13 = l13 + 1) {
			fRec6[l13] = 0.0f;
		}
		for (int l14 = 0; l14 < 2; l14 = l14 + 1) {
			fRec16[l14] = 0.0f;
		}
		for (int l15 = 0; l15 < 3; l15 = l15 + 1) {
			fRec15[l15] = 0.0f;
		}
		for (int l16 = 0; l16 < 2; l16 = l16 + 1) {
			fVec4[l16] = 0.0f;
		}
		for (int l17 = 0; l17 < 2; l17 = l17 + 1) {
			fRec5[l17] = 0.0f;
		}
		for (int l18 = 0; l18 < 3; l18 = l18 + 1) {
			fRec4[l18] = 0.0f;
		}
		for (int l19 = 0; l19 < 2; l19 = l19 + 1) {
			fRec18[l19] = 0.0f;
		}
		for (int l20 = 0; l20 < 3; l20 = l20 + 1) {
			fRec17[l20] = 0.0f;
		}
		for (int l21 = 0; l21 < 3; l21 = l21 + 1) {
			fRec3[l21] = 0.0f;
		}
		for (int l22 = 0; l22 < 2; l22 = l22 + 1) {
			fVec5[l22] = 0.0f;
		}
		for (int l23 = 0; l23 < 2; l23 = l23 + 1) {
			fRec2[l23] = 0.0f;
		}
		for (int l24 = 0; l24 < 8192; l24 = l24 + 1) {
			fVec6[l24] = 0.0f;
		}
		for (int l25 = 0; l25 < 2; l25 = l25 + 1) {
			fVec7[l25] = 0.0f;
		}
		for (int l26 = 0; l26 < 2; l26 = l26 + 1) {
			fRec24[l26] = 0.0f;
		}
		for (int l27 = 0; l27 < 3; l27 = l27 + 1) {
			fRec23[l27] = 0.0f;
		}
		for (int l28 = 0; l28 < 2; l28 = l28 + 1) {
			fRec26[l28] = 0.0f;
		}
		for (int l29 = 0; l29 < 3; l29 = l29 + 1) {
			fRec25[l29] = 0.0f;
		}
		for (int l30 = 0; l30 < 2; l30 = l30 + 1) {
			fVec8[l30] = 0.0f;
		}
		for (int l31 = 0; l31 < 2; l31 = l31 + 1) {
			fRec22[l31] = 0.0f;
		}
		for (int l32 = 0; l32 < 3; l32 = l32 + 1) {
			fRec21[l32] = 0.0f;
		}
		for (int l33 = 0; l33 < 2; l33 = l33 + 1) {
			fRec28[l33] = 0.0f;
		}
		for (int l34 = 0; l34 < 3; l34 = l34 + 1) {
			fRec27[l34] = 0.0f;
		}
		for (int l35 = 0; l35 < 3; l35 = l35 + 1) {
			fRec20[l35] = 0.0f;
		}
		for (int l36 = 0; l36 < 2; l36 = l36 + 1) {
			fVec9[l36] = 0.0f;
		}
		for (int l37 = 0; l37 < 2; l37 = l37 + 1) {
			fRec19[l37] = 0.0f;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxTape* clone() {
		return new FxTape();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Tape");
		ui_interface->addHorizontalSlider("drive", &fHslider4, FAUSTFLOAT(0.4f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("flutter", &fHslider2, FAUSTFLOAT(0.2f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("hiss", &fHslider0, FAUSTFLOAT(0.0f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("level", &fHslider5, FAUSTFLOAT(0.0f), FAUSTFLOAT(-12.0f), FAUSTFLOAT(12.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("speed", &fHslider1, FAUSTFLOAT(1.0f), FAUSTFLOAT(0.0f), FAUSTFLOAT(2.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("wow", &fHslider3, FAUSTFLOAT(0.2f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		float fSlow0 = 5.5879355e-12f * FxTape_faustpower2_f(float(fHslider0));
		int iSlow1 = int(float(fHslider1));
		int iSlow2 = iSlow1 == 0;
		int iSlow3 = iSlow1 == 1;
		float fSlow4 = 1.0f / std::tan(fConst1 * float(((iSlow2) ? 7500 : ((iSlow3) ? 13000 : 19000))));
		float fSlow5 = fSlow4 + 1.0f;
		float fSlow6 = float(((iSlow2) ? 55 : ((iSlow3) ? 80 : 45)));
		float fSlow7 = std::tan(fConst1 * fSlow6);
		float fSlow8 = fSlow6 / std::sin(fConst2 * fSlow6);
		float fSlow9 = fConst3 * fSlow8;
		float fSlow10 = 1.0f / fSlow7;
		float fSlow11 = (fSlow10 + fSlow9) / fSlow7 + 1.0f;
		float fSlow12 = fConst4 * fSlow8;
		float fSlow13 = (fSlow10 - fSlow12) / fSlow7 + 1.0f;
		float fSlow14 = 1.0f - 1.0f / FxTape_faustpower2_f(fSlow7);
		float fSlow15 = (fSlow10 - fSlow9) / fSlow7 + 1.0f;
		float fSlow16 = 9.0f * float(fHslider2);
		float fSlow17 = 1.5e+02f * float(fHslider3);
		float fSlow18 = float(fHslider4);
		float fSlow19 = 0.15f * fSlow18;
		float fSlow20 = fConst6 * std::pow(1e+01f, fSlow19);
		float fSlow21 = fConst10 * (5.0f * fSlow18 + 1.0f);
		float fSlow22 = 1.0f / (2.6f * fSlow18 + 1.0f);
		float fSlow23 = fConst6 * std::pow(1e+01f, -fSlow19);
		float fSlow24 = (fSlow10 + fSlow12) / fSlow7 + 1.0f;
		float fSlow25 = 1.0f - fSlow4;
		float fSlow26 = std::pow(1e+01f, 0.05f * float(fHslider5));
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			iVec0[0] = 1;
			int iTemp0 = 1103515245 * (iRec0[1] + 12345);
			iRec0[0] = 1103515245 * (iTemp0 + 12345);
			int iRec1 = iTemp0;
			float fTemp1 = 2.0f * fRec3[1] * fSlow14;
			float fTemp2 = float(input0[i0]);
			fVec1[IOTA0 & 8191] = fTemp2;
			iRec9[0] = 1103515245 * iRec9[1] + 12345;
			fRec8[0] = 4.656613e-10f * float(iRec9[0]) - fConst17 * (fConst15 * fRec8[2] + fConst13 * fRec8[1]);
			int iTemp3 = 1 - iVec0[1];
			float fTemp4 = ((iTemp3) ? 0.0f : fConst19 + fRec11[1]);
			fRec11[0] = fTemp4 - std::floor(fTemp4);
			float fTemp5 = ((iTemp3) ? 0.0f : fConst20 + fRec12[1]);
			fRec12[0] = fTemp5 - std::floor(fTemp5);
			float fTemp6 = ((iTemp3) ? 0.0f : fConst21 + fRec13[1]);
			fRec13[0] = fTemp6 - std::floor(fTemp6);
			float fTemp7 = ((iTemp3) ? 0.0f : fConst22 + fRec14[1]);
			fRec14[0] = fTemp7 - std::floor(fTemp7);
			float fTemp8 = std::max<float>(4.0f, fConst23 * (fSlow17 * (ftbl0FxTapeSIG0[std::max<int>(0, std::min<int>(int(65536.0f * fRec14[0]), 65535))] + 0.6f * ftbl0FxTapeSIG0[std::max<int>(0, std::min<int>(int(65536.0f * fRec13[0]), 65535))]) + fSlow16 * (ftbl0FxTapeSIG0[std::max<int>(0, std::min<int>(int(65536.0f * fRec12[0]), 65535))] + 0.7f * ftbl0FxTapeSIG0[std::max<int>(0, std::min<int>(int(65536.0f * fRec11[0]), 65535))] + fConst18 * (fRec8[2] + fRec8[0] + 2.0f * fRec8[1])) + 2.4e+02f));
			float fTemp9 = fTemp8 + -1.499995f;
			int iTemp10 = int(fTemp9);
			int iTemp11 = std::min<int>(4096, std::max<int>(0, iTemp10 + 4));
			float fTemp12 = std::floor(fTemp9);
			float fTemp13 = fTemp8 + (-3.0f - fTemp12);
			float fTemp14 = fTemp8 + (-2.0f - fTemp12);
			float fTemp15 = fTemp8 + (-1.0f - fTemp12);
			float fTemp16 = fTemp8 - fTemp12;
			float fTemp17 = fTemp16 * fTemp15;
			float fTemp18 = fTemp17 * fTemp14;
			float fTemp19 = fTemp18 * fTemp13;
			int iTemp20 = std::min<int>(4096, std::max<int>(0, iTemp10 + 3));
			int iTemp21 = std::min<int>(4096, std::max<int>(0, iTemp10 + 2));
			int iTemp22 = std::min<int>(4096, std::max<int>(0, iTemp10 + 1));
			int iTemp23 = std::min<int>(4096, std::max<int>(0, iTemp10));
			float fTemp24 = fTemp8 + (-4.0f - fTemp12);
			float fTemp25 = fTemp24 * (fTemp13 * (fTemp14 * (0.041666668f * fVec1[(IOTA0 - iTemp23) & 8191] * fTemp15 - 0.16666667f * fTemp16 * fVec1[(IOTA0 - iTemp22) & 8191]) + 0.25f * fTemp17 * fVec1[(IOTA0 - iTemp21) & 8191]) - 0.16666667f * fTemp18 * fVec1[(IOTA0 - iTemp20) & 8191]) + 0.041666668f * fTemp19 * fVec1[(IOTA0 - iTemp11) & 8191];
			fVec3[0] = fTemp25;
			fRec7[0] = -(fConst25 * (fConst24 * fRec7[1] - fConst8 * (fTemp25 - fVec3[1])));
			fRec6[0] = fRec7[0] - fConst10 * (fConst9 * fRec6[2] + fConst7 * fRec6[1]);
			fRec16[0] = -(fConst25 * (fConst24 * fRec16[1] - (fTemp25 + fVec3[1])));
			fRec15[0] = fRec16[0] - fConst10 * (fConst9 * fRec15[2] + fConst7 * fRec15[1]);
			float fTemp26 = fSlow22 * (tanhf(fSlow21 * (fRec15[2] + fRec15[0] + 2.0f * fRec15[1] + fSlow20 * (fRec6[2] + (fRec6[0] - 2.0f * fRec6[1]))) + 0.06f) - fConst11);
			fVec4[0] = fTemp26;
			fRec5[0] = -(fConst25 * (fConst24 * fRec5[1] - fConst8 * (fTemp26 - fVec4[1])));
			fRec4[0] = fRec5[0] - fConst10 * (fConst9 * fRec4[2] + fConst7 * fRec4[1]);
			fRec18[0] = -(fConst25 * (fConst24 * fRec18[1] - (fTemp26 + fVec4[1])));
			fRec17[0] = fRec18[0] - fConst10 * (fConst9 * fRec17[2] + fConst7 * fRec17[1]);
			fRec3[0] = fConst10 * (fRec17[2] + fRec17[0] + 2.0f * fRec17[1] + fSlow23 * (fRec4[2] + (fRec4[0] - 2.0f * fRec4[1]))) - (fRec3[2] * fSlow15 + fTemp1) / fSlow11;
			float fTemp27 = (fTemp1 + fRec3[0] * fSlow24 + fRec3[2] * fSlow13) / fSlow11;
			fVec5[0] = fTemp27;
			fRec2[0] = -((fRec2[1] * fSlow25 - (fTemp27 + fVec5[1])) / fSlow5);
			output0[i0] = FAUSTFLOAT(fSlow26 * (fRec2[0] + fSlow0 * float(iRec0[0])));
			float fTemp28 = 2.0f * fSlow14 * fRec20[1];
			float fTemp29 = float(input1[i0]);
			fVec6[IOTA0 & 8191] = fTemp29;
			float fTemp30 = fTemp24 * (fTemp13 * (fTemp14 * (0.041666668f * fTemp15 * fVec6[(IOTA0 - iTemp23) & 8191] - 0.16666667f * fTemp16 * fVec6[(IOTA0 - iTemp22) & 8191]) + 0.25f * fTemp17 * fVec6[(IOTA0 - iTemp21) & 8191]) - 0.16666667f * fTemp18 * fVec6[(IOTA0 - iTemp20) & 8191]) + 0.041666668f * fTemp19 * fVec6[(IOTA0 - iTemp11) & 8191];
			fVec7[0] = fTemp30;
			fRec24[0] = -(fConst25 * (fConst24 * fRec24[1] - fConst8 * (fTemp30 - fVec7[1])));
			fRec23[0] = fRec24[0] - fConst10 * (fConst9 * fRec23[2] + fConst7 * fRec23[1]);
			fRec26[0] = -(fConst25 * (fConst24 * fRec26[1] - (fTemp30 + fVec7[1])));
			fRec25[0] = fRec26[0] - fConst10 * (fConst9 * fRec25[2] + fConst7 * fRec25[1]);
			float fTemp31 = fSlow22 * (fConst11 - tanhf(fSlow21 * (fRec25[2] + fRec25[0] + 2.0f * fRec25[1] + fSlow20 * (fRec23[2] + (fRec23[0] - 2.0f * fRec23[1]))) + 0.06f));
			fVec8[0] = fTemp31;
			fRec22[0] = -(fConst25 * (fConst24 * fRec22[1] + fConst8 * (fTemp31 - fVec8[1])));
			fRec21[0] = fRec22[0] - fConst10 * (fConst9 * fRec21[2] + fConst7 * fRec21[1]);
			fRec28[0] = -(fConst25 * (fTemp31 + fVec8[1] + fConst24 * fRec28[1]));
			fRec27[0] = fRec28[0] - fConst10 * (fConst9 * fRec27[2] + fConst7 * fRec27[1]);
			fRec20[0] = fConst10 * (fRec27[2] + fRec27[0] + 2.0f * fRec27[1] + fSlow23 * (fRec21[2] + (fRec21[0] - 2.0f * fRec21[1]))) - (fSlow15 * fRec20[2] + fTemp28) / fSlow11;
			float fTemp32 = (fTemp28 + fRec20[0] * fSlow24 + fSlow13 * fRec20[2]) / fSlow11;
			fVec9[0] = fTemp32;
			fRec19[0] = -((fSlow25 * fRec19[1] - (fTemp32 + fVec9[1])) / fSlow5);
			output1[i0] = FAUSTFLOAT(fSlow26 * (fRec19[0] + fSlow0 * float(iRec1)));
			iVec0[1] = iVec0[0];
			iRec0[1] = iRec0[0];
			IOTA0 = IOTA0 + 1;
			iRec9[1] = iRec9[0];
			fRec8[2] = fRec8[1];
			fRec8[1] = fRec8[0];
			fRec11[1] = fRec11[0];
			fRec12[1] = fRec12[0];
			fRec13[1] = fRec13[0];
			fRec14[1] = fRec14[0];
			fVec3[1] = fVec3[0];
			fRec7[1] = fRec7[0];
			fRec6[2] = fRec6[1];
			fRec6[1] = fRec6[0];
			fRec16[1] = fRec16[0];
			fRec15[2] = fRec15[1];
			fRec15[1] = fRec15[0];
			fVec4[1] = fVec4[0];
			fRec5[1] = fRec5[0];
			fRec4[2] = fRec4[1];
			fRec4[1] = fRec4[0];
			fRec18[1] = fRec18[0];
			fRec17[2] = fRec17[1];
			fRec17[1] = fRec17[0];
			fRec3[2] = fRec3[1];
			fRec3[1] = fRec3[0];
			fVec5[1] = fVec5[0];
			fRec2[1] = fRec2[0];
			fVec7[1] = fVec7[0];
			fRec24[1] = fRec24[0];
			fRec23[2] = fRec23[1];
			fRec23[1] = fRec23[0];
			fRec26[1] = fRec26[0];
			fRec25[2] = fRec25[1];
			fRec25[1] = fRec25[0];
			fVec8[1] = fVec8[0];
			fRec22[1] = fRec22[0];
			fRec21[2] = fRec21[1];
			fRec21[1] = fRec21[0];
			fRec28[1] = fRec28[0];
			fRec27[2] = fRec27[1];
			fRec27[1] = fRec27[0];
			fRec20[2] = fRec20[1];
			fRec20[1] = fRec20[0];
			fVec9[1] = fVec9[0];
			fRec19[1] = fRec19[0];
		}
	}

};

static const char* const nTape_speed[] { "7.5 ips", "15 ips", "30 ips" };
static const Knob kTape[] { { "drive", "Drive", 0.0f, 1.0f, 0.4f, 0, "%", 0, nullptr }, { "wow", "Wow", 0.0f, 1.0f, 0.2f, 0, "%", 0, nullptr }, { "flutter", "Flutter", 0.0f, 1.0f, 0.2f, 0, "%", 0, nullptr }, { "speed", "Speed", 0.0f, 2.0f, 1.0f, 2, "", 3, nTape_speed }, { "hiss", "Hiss", 0.0f, 1.0f, 0.0f, 0, "%", 0, nullptr }, { "level", "Level", -12.0f, 12.0f, 0.0f, 0, "dB", 0, nullptr } };

// ---------------- Noise gate
/* ------------------------------------------------------------
name: "faust_Gate"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxGate -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0
------------------------------------------------------------ */








class FxGate : public dsp {
	
 private:
	
	FAUSTFLOAT fHslider0;
	FAUSTFLOAT fHslider1;
	int fSampleRate;
	float fConst1;
	float fConst2;
	float fRec2[2];
	FAUSTFLOAT fHslider2;
	float fConst3;
	float fRec1[2];
	FAUSTFLOAT fHslider3;
	FAUSTFLOAT fHslider4;
	float fRec0[2];
	
 public:
	FxGate() {}

	void metadata(Meta* m) { 
		m->declare("analyzers.lib/amp_follower_ar:author", "Jonatan Liljedahl, revised by Romain Michon");
		m->declare("analyzers.lib/name", "Faust Analyzer Library");
		m->declare("analyzers.lib/version", "1.2.0");
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/tabulateNd", "Copyright (C) 2023 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/version", "1.12.0");
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxGate -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0");
		m->declare("filename", "faust_Gate.dsp");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("name", "faust_Gate");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
		m->declare("signals.lib/name", "Faust Signal Routing Library");
		m->declare("signals.lib/onePoleSwitching:author", "Jonatan Liljedahl, revised by Dario Sanfilippo");
		m->declare("signals.lib/onePoleSwitching:licence", "STK-4.3");
		m->declare("signals.lib/version", "1.5.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		float fConst0 = std::min<float>(1.92e+05f, std::max<float>(1.0f, float(fSampleRate)));
		fConst1 = std::exp(-(83.333336f / fConst0));
		fConst2 = std::exp(-(3333.3333f / fConst0));
		fConst3 = 1.0f / fConst0;
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(-8e+01f);
		fHslider1 = FAUSTFLOAT(-5e+01f);
		fHslider2 = FAUSTFLOAT(6e+01f);
		fHslider3 = FAUSTFLOAT(1.2e+02f);
		fHslider4 = FAUSTFLOAT(0.8f);
	}
	
	virtual void instanceClear() {
		for (int l0 = 0; l0 < 2; l0 = l0 + 1) {
			fRec2[l0] = 0.0f;
		}
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			fRec1[l1] = 0.0f;
		}
		for (int l2 = 0; l2 < 2; l2 = l2 + 1) {
			fRec0[l2] = 0.0f;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxGate* clone() {
		return new FxGate();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Gate");
		ui_interface->addHorizontalSlider("attack", &fHslider4, FAUSTFLOAT(0.8f), FAUSTFLOAT(0.1f), FAUSTFLOAT(2e+01f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("hold", &fHslider2, FAUSTFLOAT(6e+01f), FAUSTFLOAT(1.0f), FAUSTFLOAT(5e+02f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("release", &fHslider3, FAUSTFLOAT(1.2e+02f), FAUSTFLOAT(5.0f), FAUSTFLOAT(1e+03f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("shut", &fHslider0, FAUSTFLOAT(-8e+01f), FAUSTFLOAT(-8e+01f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("thresh", &fHslider1, FAUSTFLOAT(-5e+01f), FAUSTFLOAT(-8e+01f), FAUSTFLOAT(-1e+01f), FAUSTFLOAT(1e-05f));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		float fSlow0 = float(fHslider0);
		float fSlow1 = float(fSlow0 > -79.0f) * std::pow(1e+01f, 0.05f * fSlow0);
		float fSlow2 = std::pow(1e+01f, 0.05f * float(fHslider1));
		float fSlow3 = 0.00013f * float(fHslider2);
		int iSlow4 = std::fabs(fSlow3) < 1.1920929e-07f;
		float fSlow5 = ((iSlow4) ? 0.0f : std::exp(-(fConst3 / ((iSlow4) ? 1.0f : fSlow3))));
		float fSlow6 = 0.0003f * float(fHslider3);
		int iSlow7 = std::fabs(fSlow6) < 1.1920929e-07f;
		float fSlow8 = ((iSlow7) ? 0.0f : std::exp(-(fConst3 / ((iSlow7) ? 1.0f : fSlow6))));
		float fSlow9 = 0.0003f * float(fHslider4);
		int iSlow10 = std::fabs(fSlow9) < 1.1920929e-07f;
		float fSlow11 = ((iSlow10) ? 0.0f : std::exp(-(fConst3 / ((iSlow10) ? 1.0f : fSlow9))));
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			float fTemp0 = float(input0[i0]);
			float fTemp1 = float(input1[i0]);
			float fTemp2 = std::fabs(std::max<float>(std::fabs(fTemp0), std::fabs(fTemp1)));
			float fTemp3 = ((fTemp2 > fRec2[1]) ? fConst2 : fConst1);
			fRec2[0] = fTemp2 * (1.0f - fTemp3) + fRec2[1] * fTemp3;
			fRec1[0] = ((fRec2[0] > fSlow2) ? 1.0f : fRec1[1] * fSlow5);
			float fTemp4 = float(fRec1[0] > 0.0005f);
			float fTemp5 = ((fTemp4 > fRec0[1]) ? fSlow11 : fSlow8);
			fRec0[0] = fTemp4 * (1.0f - fTemp5) + fRec0[1] * fTemp5;
			float fTemp6 = std::max<float>(fSlow1, fRec0[0]);
			output0[i0] = FAUSTFLOAT(fTemp0 * fTemp6);
			output1[i0] = FAUSTFLOAT(fTemp1 * fTemp6);
			fRec2[1] = fRec2[0];
			fRec1[1] = fRec1[0];
			fRec0[1] = fRec0[0];
		}
	}

};

static const Knob kGate[] { { "thresh", "Threshold", -80.0f, -10.0f, -50.0f, 0, "dB", 0, nullptr }, { "attack", "Attack", 0.1f, 20.0f, 0.8f, 1, "ms", 0, nullptr }, { "hold", "Hold", 1.0f, 500.0f, 60.0f, 1, "ms", 0, nullptr }, { "release", "Release", 5.0f, 1000.0f, 120.0f, 1, "ms", 0, nullptr }, { "shut", "When shut", -80.0f, 0.0f, -80.0f, 0, "dB", 0, nullptr } };

// ---------------- Punch
/* ------------------------------------------------------------
name: "faust_Punch"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxPunch -es 1 -mcd 16 -mdd 1024 -mdy 33 -double -ftz 0
------------------------------------------------------------ */








class FxPunch : public dsp {
	
 private:
	
	int fSampleRate;
	double fConst1;
	FAUSTFLOAT fHslider0;
	double fConst2;
	double fRec1[2];
	double fRec2[2];
	FAUSTFLOAT fHslider1;
	double fRec3[2];
	FAUSTFLOAT fHslider2;
	FAUSTFLOAT fHslider3;
	double fConst3;
	double fRec0[2];
	
 public:
	FxPunch() {}

	void metadata(Meta* m) { 
		m->declare("analyzers.lib/amp_follower_ar:author", "Jonatan Liljedahl, revised by Romain Michon");
		m->declare("analyzers.lib/name", "Faust Analyzer Library");
		m->declare("analyzers.lib/version", "1.2.0");
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/tabulateNd", "Copyright (C) 2023 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/version", "1.12.0");
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxPunch -es 1 -mcd 16 -mdd 1024 -mdy 33 -double -ftz 0");
		m->declare("filename", "faust_Punch.dsp");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("name", "faust_Punch");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
		m->declare("signals.lib/name", "Faust Signal Routing Library");
		m->declare("signals.lib/onePoleSwitching:author", "Jonatan Liljedahl, revised by Dario Sanfilippo");
		m->declare("signals.lib/onePoleSwitching:licence", "STK-4.3");
		m->declare("signals.lib/version", "1.5.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		double fConst0 = std::min<double>(1.92e+05, std::max<double>(1.0, double(fSampleRate)));
		fConst1 = std::exp(-(1428.5714285714287 / fConst0));
		fConst2 = 1.0 / fConst0;
		fConst3 = 1.0 - fConst1;
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(1.0);
		fHslider1 = FAUSTFLOAT(0.0);
		fHslider2 = FAUSTFLOAT(0.5);
		fHslider3 = FAUSTFLOAT(0.0);
	}
	
	virtual void instanceClear() {
		for (int l0 = 0; l0 < 2; l0 = l0 + 1) {
			fRec1[l0] = 0.0;
		}
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			fRec2[l1] = 0.0;
		}
		for (int l2 = 0; l2 < 2; l2 = l2 + 1) {
			fRec3[l2] = 0.0;
		}
		for (int l3 = 0; l3 < 2; l3 = l3 + 1) {
			fRec0[l3] = 0.0;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxPunch* clone() {
		return new FxPunch();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Punch");
		ui_interface->addHorizontalSlider("body", &fHslider1, FAUSTFLOAT(0.0), FAUSTFLOAT(-1.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("hit", &fHslider2, FAUSTFLOAT(0.5), FAUSTFLOAT(-1.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("level", &fHslider3, FAUSTFLOAT(0.0), FAUSTFLOAT(-12.0), FAUSTFLOAT(12.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("speed", &fHslider0, FAUSTFLOAT(1.0), FAUSTFLOAT(0.3), FAUSTFLOAT(3.0), FAUSTFLOAT(1e-05));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		double fSlow0 = double(fHslider0);
		double fSlow1 = 0.45 * fSlow0;
		int iSlow2 = std::fabs(fSlow1) < 2.220446049250313e-16;
		double fSlow3 = ((iSlow2) ? 0.0 : std::exp(-(fConst2 / ((iSlow2) ? 1.0 : fSlow1))));
		double fSlow4 = 0.0006 * fSlow0;
		int iSlow5 = std::fabs(fSlow4) < 2.220446049250313e-16;
		double fSlow6 = ((iSlow5) ? 0.0 : std::exp(-(fConst2 / ((iSlow5) ? 1.0 : fSlow4))));
		double fSlow7 = 0.03 * fSlow0;
		int iSlow8 = std::fabs(fSlow7) < 2.220446049250313e-16;
		double fSlow9 = ((iSlow8) ? 0.0 : std::exp(-(fConst2 / ((iSlow8) ? 1.0 : fSlow7))));
		double fSlow10 = 11.0 * double(fHslider1);
		double fSlow11 = 0.02 * fSlow0;
		int iSlow12 = std::fabs(fSlow11) < 2.220446049250313e-16;
		double fSlow13 = ((iSlow12) ? 0.0 : std::exp(-(fConst2 / ((iSlow12) ? 1.0 : fSlow11))));
		double fSlow14 = 18.0 * double(fHslider2);
		double fSlow15 = double(fHslider3);
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			double fTemp0 = double(input0[i0]);
			double fTemp1 = double(input1[i0]);
			double fTemp2 = std::fabs(std::max<double>(std::fabs(fTemp0), std::fabs(fTemp1)));
			double fTemp3 = ((fTemp2 > fRec1[1]) ? fSlow6 : fSlow3);
			fRec1[0] = fTemp2 * (1.0 - fTemp3) + fRec1[1] * fTemp3;
			double fTemp4 = ((fTemp2 > fRec2[1]) ? fSlow6 : fSlow9);
			fRec2[0] = fTemp2 * (1.0 - fTemp4) + fRec2[1] * fTemp4;
			double fTemp5 = std::log10(std::max<double>(2.2250738585072014e-308, std::max<double>(fRec2[0], 3e-05)));
			double fTemp6 = ((fTemp2 > fRec3[1]) ? fSlow13 : fSlow9);
			fRec3[0] = fTemp2 * (1.0 - fTemp6) + fRec3[1] * fTemp6;
			fRec0[0] = fConst3 * std::pow(1e+01, 0.05 * (fSlow15 + std::min<double>(15.0, std::max<double>(-24.0, fSlow14 * (fTemp5 - std::log10(std::max<double>(2.2250738585072014e-308, std::max<double>(fRec3[0], 3e-05)))))) + std::min<double>(15.0, std::max<double>(-24.0, -(fSlow10 * (fTemp5 - std::log10(std::max<double>(2.2250738585072014e-308, std::max<double>(fRec1[0], 3e-05))))))))) + fConst1 * fRec0[1];
			output0[i0] = FAUSTFLOAT(fTemp0 * fRec0[0]);
			output1[i0] = FAUSTFLOAT(fTemp1 * fRec0[0]);
			fRec1[1] = fRec1[0];
			fRec2[1] = fRec2[0];
			fRec3[1] = fRec3[0];
			fRec0[1] = fRec0[0];
		}
	}

};

static const Knob kPunch[] { { "hit", "Hit", -1.0f, 1.0f, 0.5f, 0, "%", 0, nullptr }, { "body", "Body", -1.0f, 1.0f, 0.0f, 0, "%", 0, nullptr }, { "speed", "Speed", 0.3f, 3.0f, 1.0f, 1, "", 0, nullptr }, { "level", "Level", -12.0f, 12.0f, 0.0f, 0, "dB", 0, nullptr } };

// ---------------- Multiband
/* ------------------------------------------------------------
name: "faust_Bands"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxBands -es 1 -mcd 16 -mdd 1024 -mdy 33 -double -ftz 0
------------------------------------------------------------ */







static double FxBands_faustpower2_f(double value) {
	return value * value;
}

class FxBands : public dsp {
	
 private:
	
	FAUSTFLOAT fHslider0;
	FAUSTFLOAT fHslider1;
	int fSampleRate;
	double fConst1;
	double fRec6[2];
	double fRec7[2];
	double fRec2[2];
	double fRec3[2];
	FAUSTFLOAT fHslider2;
	double fRec10[2];
	double fRec11[2];
	double fRec14[2];
	double fRec15[2];
	int IOTA0;
	double fRec1[65536];
	FAUSTFLOAT fHslider3;
	double fConst2;
	double fConst3;
	double fRec0[2];
	double fRec24[2];
	double fRec25[2];
	double fRec20[2];
	double fRec21[2];
	double fRec28[2];
	double fRec29[2];
	double fRec32[2];
	double fRec33[2];
	double fRec19[65536];
	double fRec18[2];
	FAUSTFLOAT fHslider4;
	double fRec38[2];
	double fRec39[2];
	double fRec37[131072];
	double fConst4;
	double fRec36[2];
	double fRec43[2];
	double fRec44[2];
	double fRec42[131072];
	double fRec41[2];
	FAUSTFLOAT fHslider5;
	double fRec51[2];
	double fRec52[2];
	double fRec48[2];
	double fRec49[2];
	double fRec47[262144];
	double fConst5;
	double fRec46[2];
	double fRec59[2];
	double fRec60[2];
	double fRec56[2];
	double fRec57[2];
	double fRec55[262144];
	double fRec54[2];
	FAUSTFLOAT fHslider6;
	
 public:
	FxBands() {}

	void metadata(Meta* m) { 
		m->declare("basics.lib/bypass1:author", "Julius Smith");
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/parallelMin:author", "Bart Brouns");
		m->declare("basics.lib/parallelMin:copyright", "Copyright (c) 2020 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/parallelMin:licence", "GPL-3.0");
		m->declare("basics.lib/parallelOp:author", "Bart Brouns");
		m->declare("basics.lib/parallelOp:copyright", "Copyright (c) 2020 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/parallelOp:licence", "GPL-3.0");
		m->declare("basics.lib/tabulateNd", "Copyright (C) 2023 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/version", "1.12.0");
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxBands -es 1 -mcd 16 -mdd 1024 -mdy 33 -double -ftz 0");
		m->declare("compressors.lib/RMS_compression_gain_N_chan:author", "Bart Brouns");
		m->declare("compressors.lib/RMS_compression_gain_N_chan:license", "GPLv3");
		m->declare("compressors.lib/RMS_compression_gain_N_chan_db:author", "Bart Brouns");
		m->declare("compressors.lib/RMS_compression_gain_N_chan_db:license", "GPLv3");
		m->declare("compressors.lib/RMS_compression_gain_mono_db:author", "Bart Brouns");
		m->declare("compressors.lib/RMS_compression_gain_mono_db:license", "GPLv3");
		m->declare("compressors.lib/name", "Faust Compressor Effect Library");
		m->declare("compressors.lib/version", "1.6.0");
		m->declare("filename", "faust_Bands.dsp");
		m->declare("filters.lib/crossover2LR4:author", "Dario Sanfilippo");
		m->declare("filters.lib/crossover2LR4:copyright", "Copyright (C) 2022 Dario Sanfilippo <sanfilippo.dario@gmail.com>");
		m->declare("filters.lib/crossover2LR4:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/crossover3LR4:author", "Dario Sanfilippo");
		m->declare("filters.lib/crossover3LR4:copyright", "Copyright (C) 2022 Dario Sanfilippo <sanfilippo.dario@gmail.com>");
		m->declare("filters.lib/crossover3LR4:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/highpassLR4:author", "Dario Sanfilippo");
		m->declare("filters.lib/highpassLR4:copyright", "Copyright (C) 2022 Dario Sanfilippo <sanfilippo.dario@gmail.com>");
		m->declare("filters.lib/highpassLR4:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/integrator:author", "Julius O. Smith III");
		m->declare("filters.lib/integrator:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/integrator:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/lowpass0_highpass1", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpassLR4:author", "Dario Sanfilippo");
		m->declare("filters.lib/lowpassLR4:copyright", "Copyright (C) 2022 Dario Sanfilippo <sanfilippo.dario@gmail.com>");
		m->declare("filters.lib/lowpassLR4:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/name", "Faust Filters Library");
		m->declare("filters.lib/svf:author", "Oleg Nesterov");
		m->declare("filters.lib/svf:copyright", "Copyright (C) 2020 Oleg Nesterov <oleg@redhat.com>");
		m->declare("filters.lib/svf:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/version", "1.3.0");
		m->declare("interpolators.lib/interpolate_linear:author", "Stéphane Letz");
		m->declare("interpolators.lib/interpolate_linear:licence", "MIT");
		m->declare("interpolators.lib/name", "Faust Interpolator Library");
		m->declare("interpolators.lib/version", "1.3.0");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("name", "faust_Bands");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
		m->declare("routes.lib/name", "Faust Signal Routing Library");
		m->declare("routes.lib/version", "1.2.0");
		m->declare("signals.lib/name", "Faust Signal Routing Library");
		m->declare("signals.lib/onePoleSwitching:author", "Jonatan Liljedahl, revised by Dario Sanfilippo");
		m->declare("signals.lib/onePoleSwitching:licence", "STK-4.3");
		m->declare("signals.lib/version", "1.5.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		double fConst0 = std::min<double>(1.92e+05, std::max<double>(1.0, double(fSampleRate)));
		fConst1 = 3.141592653589793 / fConst0;
		fConst2 = 0.06 * fConst0;
		fConst3 = 1.0 / fConst0;
		fConst4 = 0.11 * fConst0;
		fConst5 = 0.18 * fConst0;
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(0.5);
		fHslider1 = FAUSTFLOAT(1.6e+02);
		fHslider2 = FAUSTFLOAT(2.8e+03);
		fHslider3 = FAUSTFLOAT(1.0);
		fHslider4 = FAUSTFLOAT(0.0);
		fHslider5 = FAUSTFLOAT(0.0);
		fHslider6 = FAUSTFLOAT(0.0);
	}
	
	virtual void instanceClear() {
		for (int l0 = 0; l0 < 2; l0 = l0 + 1) {
			fRec6[l0] = 0.0;
		}
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			fRec7[l1] = 0.0;
		}
		for (int l2 = 0; l2 < 2; l2 = l2 + 1) {
			fRec2[l2] = 0.0;
		}
		for (int l3 = 0; l3 < 2; l3 = l3 + 1) {
			fRec3[l3] = 0.0;
		}
		for (int l4 = 0; l4 < 2; l4 = l4 + 1) {
			fRec10[l4] = 0.0;
		}
		for (int l5 = 0; l5 < 2; l5 = l5 + 1) {
			fRec11[l5] = 0.0;
		}
		for (int l6 = 0; l6 < 2; l6 = l6 + 1) {
			fRec14[l6] = 0.0;
		}
		for (int l7 = 0; l7 < 2; l7 = l7 + 1) {
			fRec15[l7] = 0.0;
		}
		IOTA0 = 0;
		for (int l8 = 0; l8 < 65536; l8 = l8 + 1) {
			fRec1[l8] = 0.0;
		}
		for (int l9 = 0; l9 < 2; l9 = l9 + 1) {
			fRec0[l9] = 0.0;
		}
		for (int l10 = 0; l10 < 2; l10 = l10 + 1) {
			fRec24[l10] = 0.0;
		}
		for (int l11 = 0; l11 < 2; l11 = l11 + 1) {
			fRec25[l11] = 0.0;
		}
		for (int l12 = 0; l12 < 2; l12 = l12 + 1) {
			fRec20[l12] = 0.0;
		}
		for (int l13 = 0; l13 < 2; l13 = l13 + 1) {
			fRec21[l13] = 0.0;
		}
		for (int l14 = 0; l14 < 2; l14 = l14 + 1) {
			fRec28[l14] = 0.0;
		}
		for (int l15 = 0; l15 < 2; l15 = l15 + 1) {
			fRec29[l15] = 0.0;
		}
		for (int l16 = 0; l16 < 2; l16 = l16 + 1) {
			fRec32[l16] = 0.0;
		}
		for (int l17 = 0; l17 < 2; l17 = l17 + 1) {
			fRec33[l17] = 0.0;
		}
		for (int l18 = 0; l18 < 65536; l18 = l18 + 1) {
			fRec19[l18] = 0.0;
		}
		for (int l19 = 0; l19 < 2; l19 = l19 + 1) {
			fRec18[l19] = 0.0;
		}
		for (int l20 = 0; l20 < 2; l20 = l20 + 1) {
			fRec38[l20] = 0.0;
		}
		for (int l21 = 0; l21 < 2; l21 = l21 + 1) {
			fRec39[l21] = 0.0;
		}
		for (int l22 = 0; l22 < 131072; l22 = l22 + 1) {
			fRec37[l22] = 0.0;
		}
		for (int l23 = 0; l23 < 2; l23 = l23 + 1) {
			fRec36[l23] = 0.0;
		}
		for (int l24 = 0; l24 < 2; l24 = l24 + 1) {
			fRec43[l24] = 0.0;
		}
		for (int l25 = 0; l25 < 2; l25 = l25 + 1) {
			fRec44[l25] = 0.0;
		}
		for (int l26 = 0; l26 < 131072; l26 = l26 + 1) {
			fRec42[l26] = 0.0;
		}
		for (int l27 = 0; l27 < 2; l27 = l27 + 1) {
			fRec41[l27] = 0.0;
		}
		for (int l28 = 0; l28 < 2; l28 = l28 + 1) {
			fRec51[l28] = 0.0;
		}
		for (int l29 = 0; l29 < 2; l29 = l29 + 1) {
			fRec52[l29] = 0.0;
		}
		for (int l30 = 0; l30 < 2; l30 = l30 + 1) {
			fRec48[l30] = 0.0;
		}
		for (int l31 = 0; l31 < 2; l31 = l31 + 1) {
			fRec49[l31] = 0.0;
		}
		for (int l32 = 0; l32 < 262144; l32 = l32 + 1) {
			fRec47[l32] = 0.0;
		}
		for (int l33 = 0; l33 < 2; l33 = l33 + 1) {
			fRec46[l33] = 0.0;
		}
		for (int l34 = 0; l34 < 2; l34 = l34 + 1) {
			fRec59[l34] = 0.0;
		}
		for (int l35 = 0; l35 < 2; l35 = l35 + 1) {
			fRec60[l35] = 0.0;
		}
		for (int l36 = 0; l36 < 2; l36 = l36 + 1) {
			fRec56[l36] = 0.0;
		}
		for (int l37 = 0; l37 < 2; l37 = l37 + 1) {
			fRec57[l37] = 0.0;
		}
		for (int l38 = 0; l38 < 262144; l38 = l38 + 1) {
			fRec55[l38] = 0.0;
		}
		for (int l39 = 0; l39 < 2; l39 = l39 + 1) {
			fRec54[l39] = 0.0;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxBands* clone() {
		return new FxBands();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Bands");
		ui_interface->addHorizontalSlider("amount", &fHslider0, FAUSTFLOAT(0.5), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("high", &fHslider4, FAUSTFLOAT(0.0), FAUSTFLOAT(-12.0), FAUSTFLOAT(12.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("low", &fHslider6, FAUSTFLOAT(0.0), FAUSTFLOAT(-12.0), FAUSTFLOAT(12.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("mid", &fHslider5, FAUSTFLOAT(0.0), FAUSTFLOAT(-12.0), FAUSTFLOAT(12.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("speed", &fHslider3, FAUSTFLOAT(1.0), FAUSTFLOAT(0.2), FAUSTFLOAT(5.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("split1", &fHslider1, FAUSTFLOAT(1.6e+02), FAUSTFLOAT(6e+01), FAUSTFLOAT(5e+02), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("split2", &fHslider2, FAUSTFLOAT(2.8e+03), FAUSTFLOAT(1e+03), FAUSTFLOAT(9e+03), FAUSTFLOAT(1e-05));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		double fSlow0 = double(fHslider0);
		double fSlow1 = 14.0 * fSlow0;
		double fSlow2 = -28.0 - fSlow1;
		double fSlow3 = std::tan(fConst1 * double(fHslider1));
		double fSlow4 = fSlow3 * (fSlow3 + 1.4142135623730951) + 1.0;
		double fSlow5 = 2.0 / fSlow4;
		double fSlow6 = fSlow3 / fSlow4;
		double fSlow7 = 1.0 / fSlow4;
		double fSlow8 = std::tan(fConst1 * double(fHslider2));
		double fSlow9 = fSlow8 * (fSlow8 + 1.4142135623730951) + 1.0;
		double fSlow10 = 2.0 / fSlow9;
		double fSlow11 = fSlow8 / fSlow9;
		double fSlow12 = 1.0 / fSlow9;
		double fSlow13 = double(fHslider3);
		int iSlow14 = std::max<int>(1, int(fConst2 / fSlow13));
		int iSlow15 = std::max<int>(0, iSlow14);
		double fSlow16 = 1.0 / double(iSlow14);
		double fSlow17 = 0.002 / fSlow13;
		int iSlow18 = std::fabs(fSlow17) < 2.220446049250313e-16;
		double fSlow19 = ((iSlow18) ? 0.0 : std::exp(-(fConst3 / ((iSlow18) ? 1.0 : fSlow17))));
		double fSlow20 = -36.0 - fSlow1;
		double fSlow21 = 0.78 * fSlow0;
		double fSlow22 = 9.0 * fSlow0;
		double fSlow23 = std::pow(1e+01, 0.05 * (double(fHslider4) + fSlow22));
		double fSlow24 = -25.0 - fSlow1;
		int iSlow25 = std::max<int>(1, int(fConst4 / fSlow13));
		int iSlow26 = std::max<int>(0, iSlow25);
		double fSlow27 = 1.0 / double(iSlow25);
		double fSlow28 = 0.008 / fSlow13;
		int iSlow29 = std::fabs(fSlow28) < 2.220446049250313e-16;
		double fSlow30 = ((iSlow29) ? 0.0 : std::exp(-(fConst3 / ((iSlow29) ? 1.0 : fSlow28))));
		double fSlow31 = -33.0 - fSlow1;
		double fSlow32 = std::pow(1e+01, 0.05 * (double(fHslider5) + fSlow22));
		double fSlow33 = -22.0 - fSlow1;
		int iSlow34 = std::max<int>(1, int(fConst5 / fSlow13));
		int iSlow35 = std::max<int>(0, iSlow34);
		double fSlow36 = 1.0 / double(iSlow34);
		double fSlow37 = 0.018000000000000002 / fSlow13;
		int iSlow38 = std::fabs(fSlow37) < 2.220446049250313e-16;
		double fSlow39 = ((iSlow38) ? 0.0 : std::exp(-(fConst3 / ((iSlow38) ? 1.0 : fSlow37))));
		double fSlow40 = -3e+01 - fSlow1;
		double fSlow41 = std::pow(1e+01, 0.05 * (double(fHslider6) + fSlow22));
		double fSlow42 = 1.0 - 0.15 * fSlow0;
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			double fTemp0 = double(input0[i0]);
			double fTemp1 = fRec6[1] + fSlow3 * (fTemp0 - fRec7[1]);
			fRec6[0] = fSlow5 * fTemp1 - fRec6[1];
			double fTemp2 = fRec7[1] + fSlow6 * fTemp1;
			fRec7[0] = 2.0 * fTemp2 - fRec7[1];
			double fRec8 = fSlow7 * fTemp1;
			double fRec9 = fTemp2;
			double fTemp3 = fRec9 + 1.4142135623730951 * fRec8;
			double fTemp4 = fRec2[1] + fSlow3 * (fTemp0 - (fTemp3 + fRec3[1]));
			fRec2[0] = fSlow5 * fTemp4 - fRec2[1];
			double fTemp5 = fRec3[1] + fSlow6 * fTemp4;
			fRec3[0] = 2.0 * fTemp5 - fRec3[1];
			double fRec4 = fSlow7 * fTemp4;
			double fRec5 = fTemp5;
			double fTemp6 = fRec9 + fRec5;
			double fTemp7 = fRec8 + fRec4;
			double fTemp8 = 1.4142135623730951 * fTemp7 + fTemp6;
			double fTemp9 = fRec10[1] + fSlow8 * (fTemp0 - (fTemp8 + fRec11[1]));
			fRec10[0] = fSlow10 * fTemp9 - fRec10[1];
			double fTemp10 = fRec11[1] + fSlow11 * fTemp9;
			fRec11[0] = 2.0 * fTemp10 - fRec11[1];
			double fRec12 = fSlow12 * fTemp9;
			double fRec13 = fTemp10;
			double fTemp11 = fRec13 + fTemp6;
			double fTemp12 = fRec12 + fTemp7;
			double fTemp13 = 1.4142135623730951 * fTemp12 + fTemp11;
			double fTemp14 = fRec14[1] + fSlow8 * (fTemp0 - (fTemp13 + fRec15[1]));
			fRec14[0] = fSlow10 * fTemp14 - fRec14[1];
			double fTemp15 = fRec15[1] + fSlow11 * fTemp14;
			fRec15[0] = 2.0 * fTemp15 - fRec15[1];
			double fRec16 = fSlow12 * fTemp14;
			double fRec17 = fTemp15;
			double fTemp16 = fTemp0 - (1.4142135623730951 * (fRec16 + fTemp12) + fRec17 + fTemp11);
			fRec1[IOTA0 & 65535] = fRec1[(IOTA0 - 1) & 65535] + FxBands_faustpower2_f(fTemp16);
			double fTemp17 = std::sqrt(fSlow16 * (fRec1[IOTA0 & 65535] - fRec1[(IOTA0 - iSlow15) & 65535]));
			double fTemp18 = ((fTemp17 > fRec0[1]) ? fSlow19 : 0.0);
			fRec0[0] = fTemp17 * (1.0 - fTemp18) + fRec0[1] * fTemp18;
			double fTemp19 = 2e+01 * std::log10(std::max<double>(2.2250738585072014e-308, fRec0[0]));
			int iTemp20 = (fTemp19 > fSlow20) + (fTemp19 > fSlow2);
			double fTemp21 = double(input1[i0]);
			double fTemp22 = fRec24[1] + fSlow3 * (fTemp21 - fRec25[1]);
			fRec24[0] = fSlow5 * fTemp22 - fRec24[1];
			double fTemp23 = fRec25[1] + fSlow6 * fTemp22;
			fRec25[0] = 2.0 * fTemp23 - fRec25[1];
			double fRec26 = fSlow7 * fTemp22;
			double fRec27 = fTemp23;
			double fTemp24 = fRec27 + 1.4142135623730951 * fRec26;
			double fTemp25 = fRec20[1] + fSlow3 * (fTemp21 - (fTemp24 + fRec21[1]));
			fRec20[0] = fSlow5 * fTemp25 - fRec20[1];
			double fTemp26 = fRec21[1] + fSlow6 * fTemp25;
			fRec21[0] = 2.0 * fTemp26 - fRec21[1];
			double fRec22 = fSlow7 * fTemp25;
			double fRec23 = fTemp26;
			double fTemp27 = fRec27 + fRec23;
			double fTemp28 = fRec26 + fRec22;
			double fTemp29 = 1.4142135623730951 * fTemp28 + fTemp27;
			double fTemp30 = fRec28[1] + fSlow8 * (fTemp21 - (fTemp29 + fRec29[1]));
			fRec28[0] = fSlow10 * fTemp30 - fRec28[1];
			double fTemp31 = fRec29[1] + fSlow11 * fTemp30;
			fRec29[0] = 2.0 * fTemp31 - fRec29[1];
			double fRec30 = fSlow12 * fTemp30;
			double fRec31 = fTemp31;
			double fTemp32 = fRec31 + fTemp27;
			double fTemp33 = fRec30 + fTemp28;
			double fTemp34 = 1.4142135623730951 * fTemp33 + fTemp32;
			double fTemp35 = fRec32[1] + fSlow8 * (fTemp21 - (fTemp34 + fRec33[1]));
			fRec32[0] = fSlow10 * fTemp35 - fRec32[1];
			double fTemp36 = fRec33[1] + fSlow11 * fTemp35;
			fRec33[0] = 2.0 * fTemp36 - fRec33[1];
			double fRec34 = fSlow12 * fTemp35;
			double fRec35 = fTemp36;
			double fTemp37 = fTemp21 - (1.4142135623730951 * (fRec34 + fTemp33) + fRec35 + fTemp32);
			fRec19[IOTA0 & 65535] = fRec19[(IOTA0 - 1) & 65535] + FxBands_faustpower2_f(fTemp37);
			double fTemp38 = std::sqrt(fSlow16 * (fRec19[IOTA0 & 65535] - fRec19[(IOTA0 - iSlow15) & 65535]));
			double fTemp39 = ((fTemp38 > fRec18[1]) ? fSlow19 : 0.0);
			fRec18[0] = fTemp38 * (1.0 - fTemp39) + fRec18[1] * fTemp39;
			double fTemp40 = 2e+01 * std::log10(std::max<double>(2.2250738585072014e-308, fRec18[0]));
			int iTemp41 = (fTemp40 > fSlow20) + (fTemp40 > fSlow2);
			double fTemp42 = std::pow(1e+01, 0.05 * std::min<double>(-(fSlow21 * std::max<double>(0.0, ((iTemp20 == 0) ? 0.0 : ((iTemp20 == 1) ? 0.0625 * FxBands_faustpower2_f(fSlow1 + fTemp19 + 36.0) : fSlow1 + fTemp19 + 32.0)))), -(fSlow21 * std::max<double>(0.0, ((iTemp41 == 0) ? 0.0 : ((iTemp41 == 1) ? 0.0625 * FxBands_faustpower2_f(fSlow1 + fTemp40 + 36.0) : fSlow1 + fTemp40 + 32.0))))));
			double fTemp43 = fRec38[1] + fSlow8 * (fRec13 - fRec39[1]);
			fRec38[0] = fSlow10 * fTemp43 - fRec38[1];
			double fTemp44 = fRec39[1] + fSlow11 * fTemp43;
			fRec39[0] = 2.0 * fTemp44 - fRec39[1];
			double fRec40 = fTemp44;
			fRec37[IOTA0 & 131071] = fRec37[(IOTA0 - 1) & 131071] + FxBands_faustpower2_f(fRec40);
			double fTemp45 = std::sqrt(fSlow27 * (fRec37[IOTA0 & 131071] - fRec37[(IOTA0 - iSlow26) & 131071]));
			double fTemp46 = ((fTemp45 > fRec36[1]) ? fSlow30 : 0.0);
			fRec36[0] = fTemp45 * (1.0 - fTemp46) + fRec36[1] * fTemp46;
			double fTemp47 = 2e+01 * std::log10(std::max<double>(2.2250738585072014e-308, fRec36[0]));
			int iTemp48 = (fTemp47 > fSlow31) + (fTemp47 > fSlow24);
			double fTemp49 = fRec43[1] + fSlow8 * (fRec31 - fRec44[1]);
			fRec43[0] = fSlow10 * fTemp49 - fRec43[1];
			double fTemp50 = fRec44[1] + fSlow11 * fTemp49;
			fRec44[0] = 2.0 * fTemp50 - fRec44[1];
			double fRec45 = fTemp50;
			fRec42[IOTA0 & 131071] = fRec42[(IOTA0 - 1) & 131071] + FxBands_faustpower2_f(fRec45);
			double fTemp51 = std::sqrt(fSlow27 * (fRec42[IOTA0 & 131071] - fRec42[(IOTA0 - iSlow26) & 131071]));
			double fTemp52 = ((fTemp51 > fRec41[1]) ? fSlow30 : 0.0);
			fRec41[0] = fTemp51 * (1.0 - fTemp52) + fRec41[1] * fTemp52;
			double fTemp53 = 2e+01 * std::log10(std::max<double>(2.2250738585072014e-308, fRec41[0]));
			int iTemp54 = (fTemp53 > fSlow31) + (fTemp53 > fSlow24);
			double fTemp55 = std::pow(1e+01, 0.05 * std::min<double>(-(fSlow21 * std::max<double>(0.0, ((iTemp48 == 0) ? 0.0 : ((iTemp48 == 1) ? 0.0625 * FxBands_faustpower2_f(fSlow1 + fTemp47 + 33.0) : fSlow1 + fTemp47 + 29.0)))), -(fSlow21 * std::max<double>(0.0, ((iTemp54 == 0) ? 0.0 : ((iTemp54 == 1) ? 0.0625 * FxBands_faustpower2_f(fSlow1 + fTemp53 + 33.0) : fSlow1 + fTemp53 + 29.0))))));
			double fTemp56 = fRec51[1] + fSlow3 * (fRec9 - fRec52[1]);
			fRec51[0] = fSlow5 * fTemp56 - fRec51[1];
			double fTemp57 = fRec52[1] + fSlow6 * fTemp56;
			fRec52[0] = 2.0 * fTemp57 - fRec52[1];
			double fRec53 = fTemp57;
			double fTemp58 = fRec48[1] + fSlow8 * (fRec53 - fRec49[1]);
			fRec48[0] = fSlow10 * fTemp58 - fRec48[1];
			double fTemp59 = fRec49[1] + fSlow11 * fTemp58;
			fRec49[0] = 2.0 * fTemp59 - fRec49[1];
			double fRec50 = fSlow12 * fTemp58;
			double fTemp60 = fRec53 - 2.8284271247461903 * fRec50;
			fRec47[IOTA0 & 262143] = fRec47[(IOTA0 - 1) & 262143] + FxBands_faustpower2_f(fTemp60);
			double fTemp61 = std::sqrt(fSlow36 * (fRec47[IOTA0 & 262143] - fRec47[(IOTA0 - iSlow35) & 262143]));
			double fTemp62 = ((fTemp61 > fRec46[1]) ? fSlow39 : 0.0);
			fRec46[0] = fTemp61 * (1.0 - fTemp62) + fRec46[1] * fTemp62;
			double fTemp63 = 2e+01 * std::log10(std::max<double>(2.2250738585072014e-308, fRec46[0]));
			int iTemp64 = (fTemp63 > fSlow40) + (fTemp63 > fSlow33);
			double fTemp65 = fRec59[1] + fSlow3 * (fRec27 - fRec60[1]);
			fRec59[0] = fSlow5 * fTemp65 - fRec59[1];
			double fTemp66 = fRec60[1] + fSlow6 * fTemp65;
			fRec60[0] = 2.0 * fTemp66 - fRec60[1];
			double fRec61 = fTemp66;
			double fTemp67 = fRec56[1] + fSlow8 * (fRec61 - fRec57[1]);
			fRec56[0] = fSlow10 * fTemp67 - fRec56[1];
			double fTemp68 = fRec57[1] + fSlow11 * fTemp67;
			fRec57[0] = 2.0 * fTemp68 - fRec57[1];
			double fRec58 = fSlow12 * fTemp67;
			double fTemp69 = fRec61 - 2.8284271247461903 * fRec58;
			fRec55[IOTA0 & 262143] = fRec55[(IOTA0 - 1) & 262143] + FxBands_faustpower2_f(fTemp69);
			double fTemp70 = std::sqrt(fSlow36 * (fRec55[IOTA0 & 262143] - fRec55[(IOTA0 - iSlow35) & 262143]));
			double fTemp71 = ((fTemp70 > fRec54[1]) ? fSlow39 : 0.0);
			fRec54[0] = fTemp70 * (1.0 - fTemp71) + fRec54[1] * fTemp71;
			double fTemp72 = 2e+01 * std::log10(std::max<double>(2.2250738585072014e-308, fRec54[0]));
			int iTemp73 = (fTemp72 > fSlow40) + (fTemp72 > fSlow33);
			double fTemp74 = std::pow(1e+01, 0.05 * std::min<double>(-(fSlow21 * std::max<double>(0.0, ((iTemp64 == 0) ? 0.0 : ((iTemp64 == 1) ? 0.0625 * FxBands_faustpower2_f(fSlow1 + fTemp63 + 3e+01) : fSlow1 + fTemp63 + 26.0)))), -(fSlow21 * std::max<double>(0.0, ((iTemp73 == 0) ? 0.0 : ((iTemp73 == 1) ? 0.0625 * FxBands_faustpower2_f(fSlow1 + fTemp72 + 3e+01) : fSlow1 + fTemp72 + 26.0))))));
			output0[i0] = FAUSTFLOAT(fSlow42 * (fSlow41 * fTemp60 * fTemp74 + fSlow32 * fRec40 * fTemp55 + fSlow23 * fTemp16 * fTemp42));
			output1[i0] = FAUSTFLOAT(fSlow42 * (fSlow41 * fTemp69 * fTemp74 + fSlow32 * fRec45 * fTemp55 + fSlow23 * fTemp37 * fTemp42));
			fRec6[1] = fRec6[0];
			fRec7[1] = fRec7[0];
			fRec2[1] = fRec2[0];
			fRec3[1] = fRec3[0];
			fRec10[1] = fRec10[0];
			fRec11[1] = fRec11[0];
			fRec14[1] = fRec14[0];
			fRec15[1] = fRec15[0];
			IOTA0 = IOTA0 + 1;
			fRec0[1] = fRec0[0];
			fRec24[1] = fRec24[0];
			fRec25[1] = fRec25[0];
			fRec20[1] = fRec20[0];
			fRec21[1] = fRec21[0];
			fRec28[1] = fRec28[0];
			fRec29[1] = fRec29[0];
			fRec32[1] = fRec32[0];
			fRec33[1] = fRec33[0];
			fRec18[1] = fRec18[0];
			fRec38[1] = fRec38[0];
			fRec39[1] = fRec39[0];
			fRec36[1] = fRec36[0];
			fRec43[1] = fRec43[0];
			fRec44[1] = fRec44[0];
			fRec41[1] = fRec41[0];
			fRec51[1] = fRec51[0];
			fRec52[1] = fRec52[0];
			fRec48[1] = fRec48[0];
			fRec49[1] = fRec49[0];
			fRec46[1] = fRec46[0];
			fRec59[1] = fRec59[0];
			fRec60[1] = fRec60[0];
			fRec56[1] = fRec56[0];
			fRec57[1] = fRec57[0];
			fRec54[1] = fRec54[0];
		}
	}

};

static const Knob kBands[] { { "amount", "Amount", 0.0f, 1.0f, 0.5f, 0, "%", 0, nullptr }, { "low", "Low", -12.0f, 12.0f, 0.0f, 0, "dB", 0, nullptr }, { "mid", "Mid", -12.0f, 12.0f, 0.0f, 0, "dB", 0, nullptr }, { "high", "High", -12.0f, 12.0f, 0.0f, 0, "dB", 0, nullptr }, { "split1", "Low below", 60.0f, 500.0f, 160.0f, 1, "Hz", 0, nullptr }, { "split2", "High above", 1000.0f, 9000.0f, 2800.0f, 1, "Hz", 0, nullptr }, { "speed", "Speed", 0.2f, 5.0f, 1.0f, 1, "", 0, nullptr } };

// ---------------- Flanger
/* ------------------------------------------------------------
name: "faust_Flanger"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxFlanger -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0
------------------------------------------------------------ */



/* link with : "" */





class FxFlanger : public dsp {
	
 private:
	
	int IOTA0;
	float fVec0[512];
	FAUSTFLOAT fHslider0;
	int fSampleRate;
	float fConst0;
	float fConst1;
	int iVec1[2];
	FAUSTFLOAT fHslider1;
	float fVec2[2];
	float fRec1[2];
	float fVec3[4096];
	float fConst2;
	FAUSTFLOAT fHslider2;
	float fConst3;
	float fRec3[2];
	FAUSTFLOAT fHslider3;
	FAUSTFLOAT fHslider4;
	float fConst4;
	float fRec2[2];
	float fRec0[2];
	float fVec4[512];
	float fVec5[2];
	float fRec5[2];
	float fVec6[4096];
	FAUSTFLOAT fHslider5;
	float fRec6[2];
	float fRec4[2];
	
 public:
	FxFlanger() {}

	void metadata(Meta* m) { 
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/tabulateNd", "Copyright (C) 2023 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/version", "1.12.0");
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxFlanger -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0");
		m->declare("delays.lib/fdelay4:author", "Julius O. Smith III");
		m->declare("delays.lib/fdelayltv:author", "Julius O. Smith III");
		m->declare("delays.lib/name", "Faust Delay Library");
		m->declare("delays.lib/version", "1.1.0");
		m->declare("filename", "faust_Flanger.dsp");
		m->declare("filters.lib/dcblocker:author", "Julius O. Smith III");
		m->declare("filters.lib/dcblocker:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/dcblocker:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/lowpass0_highpass1", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/name", "Faust Filters Library");
		m->declare("filters.lib/pole:author", "Julius O. Smith III");
		m->declare("filters.lib/pole:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/pole:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/version", "1.3.0");
		m->declare("filters.lib/zero:author", "Julius O. Smith III");
		m->declare("filters.lib/zero:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/zero:license", "MIT-style STK-4.3 license");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("name", "faust_Flanger");
		m->declare("oscillators.lib/name", "Faust Oscillator Library");
		m->declare("oscillators.lib/version", "1.5.0");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
		m->declare("signals.lib/name", "Faust Signal Routing Library");
		m->declare("signals.lib/version", "1.5.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		fConst0 = std::min<float>(1.92e+05f, std::max<float>(1.0f, float(fSampleRate)));
		fConst1 = 0.0025f * fConst0;
		fConst2 = std::exp(-(1e+02f / fConst0));
		fConst3 = 1.0f / fConst0;
		fConst4 = 1.0f - fConst2;
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(0.0f);
		fHslider1 = FAUSTFLOAT(0.5f);
		fHslider2 = FAUSTFLOAT(0.2f);
		fHslider3 = FAUSTFLOAT(0.7f);
		fHslider4 = FAUSTFLOAT(0.6f);
		fHslider5 = FAUSTFLOAT(0.4f);
	}
	
	virtual void instanceClear() {
		IOTA0 = 0;
		for (int l0 = 0; l0 < 512; l0 = l0 + 1) {
			fVec0[l0] = 0.0f;
		}
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			iVec1[l1] = 0;
		}
		for (int l2 = 0; l2 < 2; l2 = l2 + 1) {
			fVec2[l2] = 0.0f;
		}
		for (int l3 = 0; l3 < 2; l3 = l3 + 1) {
			fRec1[l3] = 0.0f;
		}
		for (int l4 = 0; l4 < 4096; l4 = l4 + 1) {
			fVec3[l4] = 0.0f;
		}
		for (int l5 = 0; l5 < 2; l5 = l5 + 1) {
			fRec3[l5] = 0.0f;
		}
		for (int l6 = 0; l6 < 2; l6 = l6 + 1) {
			fRec2[l6] = 0.0f;
		}
		for (int l7 = 0; l7 < 2; l7 = l7 + 1) {
			fRec0[l7] = 0.0f;
		}
		for (int l8 = 0; l8 < 512; l8 = l8 + 1) {
			fVec4[l8] = 0.0f;
		}
		for (int l9 = 0; l9 < 2; l9 = l9 + 1) {
			fVec5[l9] = 0.0f;
		}
		for (int l10 = 0; l10 < 2; l10 = l10 + 1) {
			fRec5[l10] = 0.0f;
		}
		for (int l11 = 0; l11 < 4096; l11 = l11 + 1) {
			fVec6[l11] = 0.0f;
		}
		for (int l12 = 0; l12 < 2; l12 = l12 + 1) {
			fRec6[l12] = 0.0f;
		}
		for (int l13 = 0; l13 < 2; l13 = l13 + 1) {
			fRec4[l13] = 0.0f;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxFlanger* clone() {
		return new FxFlanger();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Flanger");
		ui_interface->addHorizontalSlider("delay", &fHslider4, FAUSTFLOAT(0.6f), FAUSTFLOAT(0.0f), FAUSTFLOAT(8.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("depth", &fHslider3, FAUSTFLOAT(0.7f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("feedback", &fHslider1, FAUSTFLOAT(0.5f), FAUSTFLOAT(-0.97f), FAUSTFLOAT(0.97f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("rate", &fHslider2, FAUSTFLOAT(0.2f), FAUSTFLOAT(0.02f), FAUSTFLOAT(8.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("spread", &fHslider5, FAUSTFLOAT(0.4f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("zero", &fHslider0, FAUSTFLOAT(0.0f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		int iSlow0 = int(fConst1 * float(fHslider0));
		float fSlow1 = float(fHslider1);
		float fSlow2 = fConst3 * float(fHslider2);
		float fSlow3 = 0.0025f * float(fHslider3);
		float fSlow4 = 0.001f * float(fHslider4);
		float fSlow5 = 0.25f * float(fHslider5);
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			float fTemp0 = float(input0[i0]);
			fVec0[IOTA0 & 511] = fTemp0;
			iVec1[0] = 1;
			float fTemp1 = fSlow1 * fRec0[1];
			fVec2[0] = fTemp1;
			fRec1[0] = 0.995f * fRec1[1] + fTemp1 - fVec2[1];
			float fTemp2 = fTemp0 + tanhf(fRec1[0]);
			fVec3[IOTA0 & 4095] = fTemp2;
			float fTemp3 = ((1 - iVec1[1]) ? 0.0f : fSlow2 + fRec3[1]);
			fRec3[0] = fTemp3 - std::floor(fTemp3);
			fRec2[0] = fConst4 * (fConst0 * (fSlow4 + fSlow3 * (std::sin(6.2831855f * fRec3[0]) + 1.0f)) + 2.0f) + fConst2 * fRec2[1];
			float fTemp4 = fRec2[0] + -1.499995f;
			int iTemp5 = int(fTemp4);
			float fTemp6 = std::floor(fTemp4);
			float fTemp7 = fRec2[0] + (-3.0f - fTemp6);
			float fTemp8 = fRec2[0] + (-2.0f - fTemp6);
			float fTemp9 = fRec2[0] + (-1.0f - fTemp6);
			float fTemp10 = fRec2[0] - fTemp6;
			float fTemp11 = fTemp10 * fTemp9;
			float fTemp12 = fTemp11 * fTemp8;
			fRec0[0] = (fRec2[0] + (-4.0f - fTemp6)) * (fTemp7 * (fTemp8 * (0.041666668f * fVec3[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp5))) & 4095] * fTemp9 - 0.16666667f * fTemp10 * fVec3[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp5 + 1))) & 4095]) + 0.25f * fTemp11 * fVec3[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp5 + 2))) & 4095]) - 0.16666667f * fTemp12 * fVec3[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp5 + 3))) & 4095]) + 0.041666668f * fTemp12 * fTemp7 * fVec3[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp5 + 4))) & 4095];
			output0[i0] = FAUSTFLOAT(0.7f * (fRec0[0] + fVec0[(IOTA0 - iSlow0) & 511]));
			float fTemp13 = float(input1[i0]);
			fVec4[IOTA0 & 511] = fTemp13;
			float fTemp14 = fSlow1 * fRec4[1];
			fVec5[0] = fTemp14;
			fRec5[0] = 0.995f * fRec5[1] + fTemp14 - fVec5[1];
			float fTemp15 = fTemp13 + tanhf(fRec5[0]);
			fVec6[IOTA0 & 4095] = fTemp15;
			fRec6[0] = fConst4 * (fConst0 * (fSlow4 + fSlow3 * (std::sin(6.2831855f * (fSlow5 + fRec3[0])) + 1.0f)) + 2.0f) + fConst2 * fRec6[1];
			float fTemp16 = fRec6[0] + -1.499995f;
			int iTemp17 = int(fTemp16);
			float fTemp18 = std::floor(fTemp16);
			float fTemp19 = fRec6[0] + (-3.0f - fTemp18);
			float fTemp20 = fRec6[0] + (-2.0f - fTemp18);
			float fTemp21 = fRec6[0] + (-1.0f - fTemp18);
			float fTemp22 = fRec6[0] - fTemp18;
			float fTemp23 = fTemp22 * fTemp21;
			float fTemp24 = fTemp23 * fTemp20;
			fRec4[0] = (fRec6[0] + (-4.0f - fTemp18)) * (fTemp19 * (fTemp20 * (0.041666668f * fVec6[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp17))) & 4095] * fTemp21 - 0.16666667f * fTemp22 * fVec6[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp17 + 1))) & 4095]) + 0.25f * fTemp23 * fVec6[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp17 + 2))) & 4095]) - 0.16666667f * fTemp24 * fVec6[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp17 + 3))) & 4095]) + 0.041666668f * fTemp24 * fTemp19 * fVec6[(IOTA0 - std::min<int>(2048, std::max<int>(0, iTemp17 + 4))) & 4095];
			output1[i0] = FAUSTFLOAT(0.7f * (fRec4[0] + fVec4[(IOTA0 - iSlow0) & 511]));
			IOTA0 = IOTA0 + 1;
			iVec1[1] = iVec1[0];
			fVec2[1] = fVec2[0];
			fRec1[1] = fRec1[0];
			fRec3[1] = fRec3[0];
			fRec2[1] = fRec2[0];
			fRec0[1] = fRec0[0];
			fVec5[1] = fVec5[0];
			fRec5[1] = fRec5[0];
			fRec6[1] = fRec6[0];
			fRec4[1] = fRec4[0];
		}
	}

};

static const char* const nFlanger_zero[] { "Off", "On" };
static const Knob kFlanger[] { { "rate", "Rate", 0.02f, 8.0f, 0.2f, 1, "Hz", 0, nullptr }, { "depth", "Depth", 0.0f, 1.0f, 0.7f, 0, "%", 0, nullptr }, { "delay", "Delay", 0.0f, 8.0f, 0.6f, 0, "ms", 0, nullptr }, { "feedback", "Feedback", -0.97f, 0.97f, 0.5f, 0, "%", 0, nullptr }, { "spread", "Spread", 0.0f, 1.0f, 0.4f, 0, "%", 0, nullptr }, { "zero", "Through zero", 0.0f, 1.0f, 0.0f, 2, "", 2, nFlanger_zero } };

// ---------------- Harmonizer
/* ------------------------------------------------------------
name: "faust_Harmony"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxHarmony -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0
------------------------------------------------------------ */








class FxHarmony : public dsp {
	
 private:
	
	FAUSTFLOAT fHslider0;
	FAUSTFLOAT fHslider1;
	float fRec0[2];
	int IOTA0;
	float fVec0[65536];
	FAUSTFLOAT fHslider2;
	int fSampleRate;
	float fConst0;
	float fVec1[131072];
	FAUSTFLOAT fHslider3;
	FAUSTFLOAT fHslider4;
	float fRec1[2];
	FAUSTFLOAT fHslider5;
	FAUSTFLOAT fHslider6;
	
 public:
	FxHarmony() {}

	void metadata(Meta* m) { 
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxHarmony -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0");
		m->declare("delays.lib/name", "Faust Delay Library");
		m->declare("delays.lib/version", "1.1.0");
		m->declare("filename", "faust_Harmony.dsp");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("misceffects.lib/name", "Misc Effects Library");
		m->declare("misceffects.lib/version", "2.4.0");
		m->declare("name", "faust_Harmony");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		fConst0 = 0.001f * std::min<float>(1.92e+05f, std::max<float>(1.0f, float(fSampleRate)));
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(6.0f);
		fHslider1 = FAUSTFLOAT(-12.0f);
		fHslider2 = FAUSTFLOAT(0.0f);
		fHslider3 = FAUSTFLOAT(0.0f);
		fHslider4 = FAUSTFLOAT(7.0f);
		fHslider5 = FAUSTFLOAT(0.6f);
		fHslider6 = FAUSTFLOAT(0.9f);
	}
	
	virtual void instanceClear() {
		for (int l0 = 0; l0 < 2; l0 = l0 + 1) {
			fRec0[l0] = 0.0f;
		}
		IOTA0 = 0;
		for (int l1 = 0; l1 < 65536; l1 = l1 + 1) {
			fVec0[l1] = 0.0f;
		}
		for (int l2 = 0; l2 < 131072; l2 = l2 + 1) {
			fVec1[l2] = 0.0f;
		}
		for (int l3 = 0; l3 < 2; l3 = l3 + 1) {
			fRec1[l3] = 0.0f;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxHarmony* clone() {
		return new FxHarmony();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Harmony");
		ui_interface->addHorizontalSlider("delay", &fHslider2, FAUSTFLOAT(0.0f), FAUSTFLOAT(0.0f), FAUSTFLOAT(3e+02f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("dry", &fHslider6, FAUSTFLOAT(0.9f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("fine", &fHslider0, FAUSTFLOAT(6.0f), FAUSTFLOAT(0.0f), FAUSTFLOAT(3e+01f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("level1", &fHslider5, FAUSTFLOAT(0.6f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("level2", &fHslider3, FAUSTFLOAT(0.0f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("one", &fHslider4, FAUSTFLOAT(7.0f), FAUSTFLOAT(-24.0f), FAUSTFLOAT(24.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("two", &fHslider1, FAUSTFLOAT(-12.0f), FAUSTFLOAT(-24.0f), FAUSTFLOAT(24.0f), FAUSTFLOAT(1e-05f));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		float fSlow0 = 0.01f * float(fHslider0);
		float fSlow1 = std::pow(2.0f, 0.083333336f * (float(fHslider1) - fSlow0));
		int iSlow2 = std::min<int>(65536, std::max<int>(0, int(fConst0 * float(fHslider2))));
		float fSlow3 = float(fHslider3);
		float fSlow4 = 0.175f * fSlow3;
		float fSlow5 = std::pow(2.0f, 0.083333336f * (fSlow0 + float(fHslider4)));
		float fSlow6 = float(fHslider5);
		float fSlow7 = 0.425f * fSlow6;
		float fSlow8 = float(fHslider6);
		float fSlow9 = 0.425f * fSlow3;
		float fSlow10 = 0.175f * fSlow6;
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			fRec0[0] = std::fmod(fRec0[1] + 2049.0f - fSlow1, 2048.0f);
			float fTemp0 = std::min<float>(0.001953125f * fRec0[0], 1.0f);
			float fTemp1 = float(input1[i0]);
			float fTemp2 = float(input0[i0]);
			fVec0[IOTA0 & 65535] = fTemp2 + fTemp1;
			float fTemp3 = fVec0[(IOTA0 - iSlow2) & 65535];
			fVec1[IOTA0 & 131071] = fTemp3;
			float fTemp4 = fRec0[0] + 2048.0f;
			int iTemp5 = int(fTemp4);
			float fTemp6 = std::floor(fTemp4);
			int iTemp7 = int(fRec0[0]);
			float fTemp8 = std::floor(fRec0[0]);
			float fTemp9 = (fVec1[(IOTA0 - std::min<int>(65537, std::max<int>(0, iTemp7))) & 131071] * (fTemp8 + (1.0f - fRec0[0])) + (fRec0[0] - fTemp8) * fVec1[(IOTA0 - std::min<int>(65537, std::max<int>(0, iTemp7 + 1))) & 131071]) * fTemp0 + (fVec1[(IOTA0 - std::min<int>(65537, std::max<int>(0, iTemp5))) & 131071] * (fTemp6 + (-2047.0f - fRec0[0])) + (fRec0[0] + (2048.0f - fTemp6)) * fVec1[(IOTA0 - std::min<int>(65537, std::max<int>(0, iTemp5 + 1))) & 131071]) * (1.0f - fTemp0);
			fRec1[0] = std::fmod(fRec1[1] + 2049.0f - fSlow5, 2048.0f);
			float fTemp10 = std::min<float>(0.001953125f * fRec1[0], 1.0f);
			float fTemp11 = fRec1[0] + 2048.0f;
			int iTemp12 = int(fTemp11);
			float fTemp13 = std::floor(fTemp11);
			int iTemp14 = int(fRec1[0]);
			float fTemp15 = std::floor(fRec1[0]);
			float fTemp16 = (fVec1[(IOTA0 - std::min<int>(65537, std::max<int>(0, iTemp14))) & 131071] * (fTemp15 + (1.0f - fRec1[0])) + (fRec1[0] - fTemp15) * fVec1[(IOTA0 - std::min<int>(65537, std::max<int>(0, iTemp14 + 1))) & 131071]) * fTemp10 + (fVec1[(IOTA0 - std::min<int>(65537, std::max<int>(0, iTemp12))) & 131071] * (fTemp13 + (-2047.0f - fRec1[0])) + (fRec1[0] + (2048.0f - fTemp13)) * fVec1[(IOTA0 - std::min<int>(65537, std::max<int>(0, iTemp12 + 1))) & 131071]) * (1.0f - fTemp10);
			output0[i0] = FAUSTFLOAT(fSlow8 * fTemp2 + fSlow7 * fTemp16 + fSlow4 * fTemp9);
			output1[i0] = FAUSTFLOAT(fSlow8 * fTemp1 + fSlow10 * fTemp16 + fSlow9 * fTemp9);
			fRec0[1] = fRec0[0];
			IOTA0 = IOTA0 + 1;
			fRec1[1] = fRec1[0];
		}
	}

};

static const Knob kHarmony[] { { "one", "Voice 1", -24.0f, 24.0f, 7.0f, 2, "st", 49, nullptr }, { "two", "Voice 2", -24.0f, 24.0f, -12.0f, 2, "st", 49, nullptr }, { "fine", "Detune", 0.0f, 30.0f, 6.0f, 0, "cents", 0, nullptr }, { "level1", "Level 1", 0.0f, 1.0f, 0.6f, 0, "%", 0, nullptr }, { "level2", "Level 2", 0.0f, 1.0f, 0.0f, 0, "%", 0, nullptr }, { "delay", "Delay", 0.0f, 300.0f, 0.0f, 0, "ms", 0, nullptr }, { "dry", "Dry", 0.0f, 1.0f, 0.9f, 0, "%", 0, nullptr } };

// ---------------- Analog filter
/* ------------------------------------------------------------
name: "faust_Analog"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxAnalog -es 1 -mcd 16 -mdd 1024 -mdy 33 -double -ftz 0
------------------------------------------------------------ */



/* link with : "" */




class FxAnalogSIG0 {
	
  private:
	
	int iVec1[2];
	int iRec6[2];
	
  public:
	
	int getNumInputsFxAnalogSIG0() {
		return 0;
	}
	int getNumOutputsFxAnalogSIG0() {
		return 1;
	}
	
	void instanceInitFxAnalogSIG0(int sample_rate) {
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			iVec1[l1] = 0;
		}
		for (int l2 = 0; l2 < 2; l2 = l2 + 1) {
			iRec6[l2] = 0;
		}
	}
	
	void fillFxAnalogSIG0(int count, double* table) {
		for (int i1 = 0; i1 < count; i1 = i1 + 1) {
			iVec1[0] = 1;
			iRec6[0] = (iVec1[1] + iRec6[1]) % 65536;
			table[i1] = std::sin(9.587379924285257e-05 * double(iRec6[0]));
			iVec1[1] = iVec1[0];
			iRec6[1] = iRec6[0];
		}
	}

};

static FxAnalogSIG0* newFxAnalogSIG0() { return (FxAnalogSIG0*)new FxAnalogSIG0(); }
static void deleteFxAnalogSIG0(FxAnalogSIG0* dsp) { delete dsp; }

static double ftbl0FxAnalogSIG0[65536];
static double FxAnalog_faustpower4_f(double value) {
	return value * value * value * value;
}
static double FxAnalog_faustpower2_f(double value) {
	return value * value;
}
static double FxAnalog_faustpower3_f(double value) {
	return value * value * value;
}

class FxAnalog : public dsp {
	
 private:
	
	FAUSTFLOAT fHslider0;
	int iVec0[2];
	int fSampleRate;
	double fConst1;
	FAUSTFLOAT fHslider1;
	double fConst2;
	double fRec7[2];
	FAUSTFLOAT fHslider2;
	double fConst3;
	double fConst4;
	double fRec8[2];
	FAUSTFLOAT fHslider3;
	FAUSTFLOAT fHslider4;
	double fConst5;
	double fRec5[2];
	double fConst6;
	double fConst7;
	FAUSTFLOAT fHslider5;
	FAUSTFLOAT fHslider6;
	double fRec0[2];
	double fRec1[2];
	double fRec2[2];
	double fRec3[2];
	double fConst8;
	double fRec9[2];
	double fRec10[2];
	double fRec12[2];
	double fRec13[2];
	double fRec14[2];
	double fRec16[2];
	double fRec17[2];
	double fRec18[2];
	double fRec20[2];
	double fRec21[2];
	double fRec24[2];
	double fRec25[2];
	double fRec26[2];
	double fRec27[2];
	double fRec28[2];
	double fRec29[2];
	double fRec31[2];
	double fRec32[2];
	double fRec34[2];
	double fRec35[2];
	double fRec36[2];
	double fRec38[2];
	double fRec39[2];
	double fRec40[2];
	double fRec42[2];
	double fRec43[2];
	double fRec46[2];
	double fRec47[2];
	
 public:
	FxAnalog() {}

	void metadata(Meta* m) { 
		m->declare("analyzers.lib/amp_follower_ar:author", "Jonatan Liljedahl, revised by Romain Michon");
		m->declare("analyzers.lib/name", "Faust Analyzer Library");
		m->declare("analyzers.lib/version", "1.2.0");
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/tabulateNd", "Copyright (C) 2023 Bart Brouns <bart@magnetophon.nl>");
		m->declare("basics.lib/version", "1.12.0");
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxAnalog -es 1 -mcd 16 -mdd 1024 -mdy 33 -double -ftz 0");
		m->declare("filename", "faust_Analog.dsp");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("misceffects.lib/cubicnl:author", "Julius O. Smith III");
		m->declare("misceffects.lib/cubicnl:license", "STK-4.3");
		m->declare("misceffects.lib/name", "Misc Effects Library");
		m->declare("misceffects.lib/version", "2.4.0");
		m->declare("name", "faust_Analog");
		m->declare("oscillators.lib/name", "Faust Oscillator Library");
		m->declare("oscillators.lib/version", "1.5.0");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
		m->declare("signals.lib/name", "Faust Signal Routing Library");
		m->declare("signals.lib/onePoleSwitching:author", "Jonatan Liljedahl, revised by Dario Sanfilippo");
		m->declare("signals.lib/onePoleSwitching:licence", "STK-4.3");
		m->declare("signals.lib/version", "1.5.0");
		m->declare("vaeffects.lib/diodeLadder:author", "Eric Tarr");
		m->declare("vaeffects.lib/diodeLadder:license", "MIT-style STK-4.3 license");
		m->declare("vaeffects.lib/korg35HPF:author", "Eric Tarr");
		m->declare("vaeffects.lib/korg35HPF:license", "MIT-style STK-4.3 license");
		m->declare("vaeffects.lib/korg35LPF:author", "Eric Tarr");
		m->declare("vaeffects.lib/korg35LPF:license", "MIT-style STK-4.3 license");
		m->declare("vaeffects.lib/moogLadder:author", "Dario Sanfilippo");
		m->declare("vaeffects.lib/moogLadder:license", "MIT-style STK-4.3 license");
		m->declare("vaeffects.lib/name", "Faust Virtual Analog Filter Effect Library");
		m->declare("vaeffects.lib/oberheim:author", "Eric Tarr");
		m->declare("vaeffects.lib/oberheim:license", "MIT-style STK-4.3 license");
		m->declare("vaeffects.lib/oberheimBPF:author", "Eric Tarr");
		m->declare("vaeffects.lib/oberheimBPF:license", "MIT-style STK-4.3 license");
		m->declare("vaeffects.lib/oberheimLPF:author", "Eric Tarr");
		m->declare("vaeffects.lib/oberheimLPF:license", "MIT-style STK-4.3 license");
		m->declare("vaeffects.lib/version", "1.2.1");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
		FxAnalogSIG0* sig0 = newFxAnalogSIG0();
		sig0->instanceInitFxAnalogSIG0(sample_rate);
		sig0->fillFxAnalogSIG0(65536, ftbl0FxAnalogSIG0);
		deleteFxAnalogSIG0(sig0);
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		double fConst0 = std::min<double>(1.92e+05, std::max<double>(1.0, double(fSampleRate)));
		fConst1 = std::exp(-(5e+02 / fConst0));
		fConst2 = 1.0 / fConst0;
		fConst3 = std::exp(-(7.142857142857142 / fConst0));
		fConst4 = std::exp(-(333.3333333333333 / fConst0));
		fConst5 = 1.0 - fConst1;
		fConst6 = std::min<double>(1.8e+04, 0.42 * fConst0);
		fConst7 = 3.141592653589793 / fConst0;
		fConst8 = 6.283185307179586 / fConst0;
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(0.0);
		fHslider1 = FAUSTFLOAT(1.0);
		fHslider2 = FAUSTFLOAT(0.0);
		fHslider3 = FAUSTFLOAT(0.0);
		fHslider4 = FAUSTFLOAT(1.2e+03);
		fHslider5 = FAUSTFLOAT(0.4);
		fHslider6 = FAUSTFLOAT(0.2);
	}
	
	virtual void instanceClear() {
		for (int l0 = 0; l0 < 2; l0 = l0 + 1) {
			iVec0[l0] = 0;
		}
		for (int l3 = 0; l3 < 2; l3 = l3 + 1) {
			fRec7[l3] = 0.0;
		}
		for (int l4 = 0; l4 < 2; l4 = l4 + 1) {
			fRec8[l4] = 0.0;
		}
		for (int l5 = 0; l5 < 2; l5 = l5 + 1) {
			fRec5[l5] = 0.0;
		}
		for (int l6 = 0; l6 < 2; l6 = l6 + 1) {
			fRec0[l6] = 0.0;
		}
		for (int l7 = 0; l7 < 2; l7 = l7 + 1) {
			fRec1[l7] = 0.0;
		}
		for (int l8 = 0; l8 < 2; l8 = l8 + 1) {
			fRec2[l8] = 0.0;
		}
		for (int l9 = 0; l9 < 2; l9 = l9 + 1) {
			fRec3[l9] = 0.0;
		}
		for (int l10 = 0; l10 < 2; l10 = l10 + 1) {
			fRec9[l10] = 0.0;
		}
		for (int l11 = 0; l11 < 2; l11 = l11 + 1) {
			fRec10[l11] = 0.0;
		}
		for (int l12 = 0; l12 < 2; l12 = l12 + 1) {
			fRec12[l12] = 0.0;
		}
		for (int l13 = 0; l13 < 2; l13 = l13 + 1) {
			fRec13[l13] = 0.0;
		}
		for (int l14 = 0; l14 < 2; l14 = l14 + 1) {
			fRec14[l14] = 0.0;
		}
		for (int l15 = 0; l15 < 2; l15 = l15 + 1) {
			fRec16[l15] = 0.0;
		}
		for (int l16 = 0; l16 < 2; l16 = l16 + 1) {
			fRec17[l16] = 0.0;
		}
		for (int l17 = 0; l17 < 2; l17 = l17 + 1) {
			fRec18[l17] = 0.0;
		}
		for (int l18 = 0; l18 < 2; l18 = l18 + 1) {
			fRec20[l18] = 0.0;
		}
		for (int l19 = 0; l19 < 2; l19 = l19 + 1) {
			fRec21[l19] = 0.0;
		}
		for (int l20 = 0; l20 < 2; l20 = l20 + 1) {
			fRec24[l20] = 0.0;
		}
		for (int l21 = 0; l21 < 2; l21 = l21 + 1) {
			fRec25[l21] = 0.0;
		}
		for (int l22 = 0; l22 < 2; l22 = l22 + 1) {
			fRec26[l22] = 0.0;
		}
		for (int l23 = 0; l23 < 2; l23 = l23 + 1) {
			fRec27[l23] = 0.0;
		}
		for (int l24 = 0; l24 < 2; l24 = l24 + 1) {
			fRec28[l24] = 0.0;
		}
		for (int l25 = 0; l25 < 2; l25 = l25 + 1) {
			fRec29[l25] = 0.0;
		}
		for (int l26 = 0; l26 < 2; l26 = l26 + 1) {
			fRec31[l26] = 0.0;
		}
		for (int l27 = 0; l27 < 2; l27 = l27 + 1) {
			fRec32[l27] = 0.0;
		}
		for (int l28 = 0; l28 < 2; l28 = l28 + 1) {
			fRec34[l28] = 0.0;
		}
		for (int l29 = 0; l29 < 2; l29 = l29 + 1) {
			fRec35[l29] = 0.0;
		}
		for (int l30 = 0; l30 < 2; l30 = l30 + 1) {
			fRec36[l30] = 0.0;
		}
		for (int l31 = 0; l31 < 2; l31 = l31 + 1) {
			fRec38[l31] = 0.0;
		}
		for (int l32 = 0; l32 < 2; l32 = l32 + 1) {
			fRec39[l32] = 0.0;
		}
		for (int l33 = 0; l33 < 2; l33 = l33 + 1) {
			fRec40[l33] = 0.0;
		}
		for (int l34 = 0; l34 < 2; l34 = l34 + 1) {
			fRec42[l34] = 0.0;
		}
		for (int l35 = 0; l35 < 2; l35 = l35 + 1) {
			fRec43[l35] = 0.0;
		}
		for (int l36 = 0; l36 < 2; l36 = l36 + 1) {
			fRec46[l36] = 0.0;
		}
		for (int l37 = 0; l37 < 2; l37 = l37 + 1) {
			fRec47[l37] = 0.0;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxAnalog* clone() {
		return new FxAnalog();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Analog");
		ui_interface->addHorizontalSlider("cutoff", &fHslider4, FAUSTFLOAT(1.2e+03), FAUSTFLOAT(3e+01), FAUSTFLOAT(1.6e+04), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("drive", &fHslider6, FAUSTFLOAT(0.2), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("env", &fHslider3, FAUSTFLOAT(0.0), FAUSTFLOAT(-1.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("lfo", &fHslider2, FAUSTFLOAT(0.0), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("model", &fHslider0, FAUSTFLOAT(0.0), FAUSTFLOAT(0.0), FAUSTFLOAT(5.0), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("rate", &fHslider1, FAUSTFLOAT(1.0), FAUSTFLOAT(0.05), FAUSTFLOAT(2e+01), FAUSTFLOAT(1e-05));
		ui_interface->addHorizontalSlider("reso", &fHslider5, FAUSTFLOAT(0.4), FAUSTFLOAT(0.0), FAUSTFLOAT(1.0), FAUSTFLOAT(1e-05));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		int iSlow0 = int(double(fHslider0));
		int iSlow1 = iSlow0 >= 3;
		int iSlow2 = iSlow0 >= 2;
		int iSlow3 = iSlow0 >= 1;
		double fSlow4 = fConst2 * double(fHslider1);
		double fSlow5 = 2.5 * double(fHslider2);
		double fSlow6 = 5.0 * double(fHslider3);
		double fSlow7 = fConst5 * double(fHslider4);
		double fSlow8 = FxAnalog_faustpower2_f(double(fHslider5));
		double fSlow9 = 0.16465720916692744 * (22.0 * fSlow8 + -0.007106781186547506);
		double fSlow10 = double(fHslider6);
		double fSlow11 = 5.0 * fSlow10 + 1.0;
		double fSlow12 = 1.5 * fSlow10 + 1.0;
		double fSlow13 = 1.0 / fSlow12;
		double fSlow14 = 14.0 * fSlow8 + -0.007106781186547506;
		double fSlow15 = 0.005145537786466483 * fSlow14;
		double fSlow16 = 1e+02 / fSlow12;
		double fSlow17 = 0.21521822675751856 * (8.6 * fSlow8 + -0.007106781186547506);
		int iSlow18 = iSlow0 >= 5;
		int iSlow19 = iSlow0 >= 4;
		double fSlow20 = 1.0 / (9.0 * fSlow8 + 0.6);
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			iVec0[0] = 1;
			double fTemp0 = ((1 - iVec0[1]) ? 0.0 : fSlow4 + fRec7[1]);
			fRec7[0] = fTemp0 - std::floor(fTemp0);
			double fTemp1 = double(input1[i0]);
			double fTemp2 = double(input0[i0]);
			double fTemp3 = std::fabs(0.5 * (fTemp2 + fTemp1));
			double fTemp4 = ((fTemp3 > fRec8[1]) ? fConst4 : fConst3);
			fRec8[0] = fTemp3 * (1.0 - fTemp4) + fRec8[1] * fTemp4;
			fRec5[0] = fSlow7 * std::pow(2.0, fSlow6 * std::min<double>(1.0, 4.0 * fRec8[0]) + fSlow5 * ftbl0FxAnalogSIG0[std::max<int>(0, std::min<int>(int(65536.0 * fRec7[0]), 65535))]) + fConst1 * fRec5[1];
			double fTemp5 = std::max<double>(25.0, std::min<double>(fRec5[0], fConst6));
			double fTemp6 = std::tan(fConst7 * fTemp5);
			double fTemp7 = fTemp6 + 1.0;
			double fTemp8 = fSlow9 * (FxAnalog_faustpower4_f(fTemp6) / FxAnalog_faustpower4_f(fTemp7)) + 1.0;
			double fTemp9 = 1.0 - fTemp6 / fTemp7;
			double fTemp10 = tanh(fSlow11 * fTemp2);
			double fTemp11 = fSlow13 * fTemp10;
			double fTemp12 = fTemp6 * ((fTemp11 - fSlow9 * fTemp9 * (fRec3[1] + fTemp6 * (fRec2[1] + fTemp6 * (fRec1[1] + fTemp6 * fRec0[1] / fTemp7) / fTemp7) / fTemp7)) / fTemp8 - fRec0[1]) / fTemp7;
			fRec0[0] = fRec0[1] + 2.0 * fTemp12;
			double fTemp13 = fTemp6 * (fRec0[1] + fTemp12 - fRec1[1]) / fTemp7;
			fRec1[0] = fRec1[1] + 2.0 * fTemp13;
			double fTemp14 = fTemp6 * (fRec1[1] + fTemp13 - fRec2[1]) / fTemp7;
			fRec2[0] = fRec2[1] + 2.0 * fTemp14;
			double fTemp15 = fTemp6 * (fRec2[1] + fTemp14 - fRec3[1]) / fTemp7;
			fRec3[0] = fRec3[1] + 2.0 * fTemp15;
			double fRec4 = fRec3[1] + fTemp15;
			double fTemp16 = std::log10(0.05 * fTemp5);
			double fTemp17 = std::tan(fConst8 * std::pow(1e+01, fTemp16 + 1.0));
			double fTemp18 = fTemp17 + 1.0;
			double fTemp19 = fTemp17 / fTemp18;
			double fTemp20 = fTemp17 * (1.0 - 0.25 * fTemp19) + 1.0;
			double fTemp21 = 0.5 * (fRec9[1] * fTemp17 / fTemp18) + fRec10[1];
			double fTemp22 = fTemp17 * fTemp21 / fTemp20;
			double fTemp23 = 0.5 * fTemp22;
			double fTemp24 = fTemp18 * fTemp20;
			double fTemp25 = FxAnalog_faustpower2_f(fTemp17);
			double fTemp26 = 0.25 * (fTemp25 / fTemp24) + 1.0;
			double fTemp27 = fTemp17 * (1.0 - 0.25 * (fTemp17 / fTemp20)) + 1.0;
			double fTemp28 = fTemp23 + fRec12[1];
			double fTemp29 = fTemp17 * fTemp28 / fTemp27;
			double fTemp30 = fTemp20 * fTemp27;
			double fTemp31 = 0.25 * (fTemp25 / fTemp30) + 1.0;
			double fTemp32 = fTemp17 * (1.0 - 0.5 * (fTemp17 / fTemp27)) + 1.0;
			double fTemp33 = fTemp29 + fRec13[1];
			double fTemp34 = 17.0 - 9.7 * std::pow(0.3333333333333333 * fTemp16, 1e+01);
			double fTemp35 = fSlow15 * (FxAnalog_faustpower4_f(fTemp17) * fTemp34 / (fTemp24 * fTemp27 * fTemp32)) + 1.0;
			double fTemp36 = 0.5 * (fTemp25 / (fTemp27 * fTemp32)) + 1.0;
			double fTemp37 = fTemp30 * fTemp32;
			double fTemp38 = FxAnalog_faustpower3_f(fTemp17);
			double fTemp39 = std::max<double>(-1.0, std::min<double>(1.0, fSlow16 * fTemp10));
			double fTemp40 = fTemp17 * ((1.5 * fTemp39 * (1.0 - 0.3333333333333333 * FxAnalog_faustpower2_f(fTemp39)) - fSlow14 * (fTemp34 * (0.04116430229173186 * fRec9[1] + 0.02058215114586593 * fTemp22 + 0.02058215114586593 * fTemp29 + 0.005145537786466483 * (fTemp38 * fTemp33 / fTemp37)) / fTemp18)) * fTemp36 / fTemp35 + (fTemp28 + 0.5 * (fTemp17 * fTemp33 / fTemp32)) / fTemp27 - fRec13[1]) / fTemp18;
			double fTemp41 = fTemp17 * (0.5 * ((fRec13[1] + fTemp40) * fTemp31 + (fTemp21 + 0.5 * fTemp29) / fTemp20) - fRec12[1]) / fTemp18;
			double fTemp42 = fTemp17 * (0.5 * ((fRec12[1] + fTemp41) * fTemp26 + (fRec9[1] + fTemp23) / fTemp18) - fRec10[1]) / fTemp18;
			double fTemp43 = fTemp17 * (0.5 * (fRec10[1] + fTemp42) - fRec9[1]) / fTemp18;
			fRec9[0] = fRec9[1] + 2.0 * fTemp43;
			fRec10[0] = fRec10[1] + 2.0 * fTemp42;
			double fRec11 = fRec9[1] + fTemp43;
			fRec12[0] = fRec12[1] + 2.0 * fTemp41;
			fRec13[0] = fRec13[1] + 2.0 * fTemp40;
			double fTemp44 = 1.0 - fTemp19;
			double fTemp45 = 1.0 - fSlow17 * (fTemp17 * fTemp44 / fTemp18);
			double fTemp46 = fTemp17 * (fTemp11 - fRec17[1]);
			double fTemp47 = fTemp17 * ((fRec17[1] - (fRec16[1] - (fTemp46 + fSlow17 * fRec14[1] * fTemp44)) / fTemp18) / fTemp45 - fRec14[1]) / fTemp18;
			fRec14[0] = fRec14[1] + 2.0 * fTemp47;
			double fTemp48 = fRec14[1] + fTemp47;
			double fRec15 = fTemp48;
			fRec16[0] = fRec16[1] + 2.0 * (fTemp17 * (fSlow17 * fTemp48 - fRec16[1]) / fTemp18);
			fRec17[0] = fRec17[1] + 2.0 * (fTemp46 / fTemp18);
			double fTemp49 = fTemp17 * (fTemp11 - fRec21[1]);
			double fTemp50 = (fTemp11 - (fRec21[1] + (fTemp49 - fRec18[1] + fTemp17 * fRec20[1] / fTemp18) / fTemp18)) / fTemp45;
			double fTemp51 = fSlow17 * fTemp50;
			double fTemp52 = fTemp17 * (fTemp51 - fRec20[1]) / fTemp18;
			fRec18[0] = fRec18[1] + 2.0 * (fTemp17 * (fTemp51 - (fTemp52 + fRec18[1] + fRec20[1])) / fTemp18);
			double fRec19 = fTemp50;
			fRec20[0] = fRec20[1] + 2.0 * fTemp52;
			fRec21[0] = fRec21[1] + 2.0 * (fTemp49 / fTemp18);
			double fTemp53 = fSlow20 + fTemp17;
			double fTemp54 = fTemp17 * fTemp53 + 1.0;
			double fTemp55 = fTemp11 - (fRec24[1] + fRec25[1] * fTemp53);
			double fTemp56 = fTemp17 * fTemp55 / fTemp54;
			double fTemp57 = std::max<double>(-1.0, std::min<double>(1.0, fRec25[1] + fTemp56));
			double fTemp58 = 1.0 - 0.3333333333333333 * FxAnalog_faustpower2_f(fTemp57);
			double fTemp59 = fTemp17 * fTemp57 * fTemp58;
			double fRec22 = fRec24[1] + fTemp59;
			double fTemp60 = fTemp57 * fTemp58;
			double fRec23 = fTemp60;
			fRec24[0] = fRec24[1] + 2.0 * fTemp59;
			fRec25[0] = fTemp56 + fTemp60;
			output0[i0] = FAUSTFLOAT(tanh(((iSlow1) ? ((iSlow18) ? fRec23 : ((iSlow19) ? fRec22 : fRec19)) : ((iSlow2) ? fRec15 : ((iSlow3) ? 0.3 * fRec11 : fRec4)))));
			double fTemp61 = tanh(fSlow11 * fTemp1);
			double fTemp62 = fSlow13 * fTemp61;
			double fTemp63 = fTemp6 * ((fTemp62 - fSlow9 * fTemp9 * (fRec29[1] + fTemp6 * (fRec28[1] + fTemp6 * (fRec27[1] + fTemp6 * fRec26[1] / fTemp7) / fTemp7) / fTemp7)) / fTemp8 - fRec26[1]) / fTemp7;
			fRec26[0] = fRec26[1] + 2.0 * fTemp63;
			double fTemp64 = fTemp6 * (fRec26[1] + fTemp63 - fRec27[1]) / fTemp7;
			fRec27[0] = fRec27[1] + 2.0 * fTemp64;
			double fTemp65 = fTemp6 * (fRec27[1] + fTemp64 - fRec28[1]) / fTemp7;
			fRec28[0] = fRec28[1] + 2.0 * fTemp65;
			double fTemp66 = fTemp6 * (fRec28[1] + fTemp65 - fRec29[1]) / fTemp7;
			fRec29[0] = fRec29[1] + 2.0 * fTemp66;
			double fRec30 = fRec29[1] + fTemp66;
			double fTemp67 = 0.5 * (fTemp17 * fRec31[1] / fTemp18) + fRec32[1];
			double fTemp68 = fTemp17 * fTemp67 / fTemp20;
			double fTemp69 = 0.5 * fTemp68;
			double fTemp70 = fTemp69 + fRec34[1];
			double fTemp71 = fTemp17 * fTemp70 / fTemp27;
			double fTemp72 = fTemp71 + fRec35[1];
			double fTemp73 = std::max<double>(-1.0, std::min<double>(1.0, fSlow16 * fTemp61));
			double fTemp74 = fTemp17 * (fTemp36 * (1.5 * fTemp73 * (1.0 - 0.3333333333333333 * FxAnalog_faustpower2_f(fTemp73)) - fSlow14 * (fTemp34 * (0.04116430229173186 * fRec31[1] + 0.02058215114586593 * fTemp68 + 0.02058215114586593 * fTemp71 + 0.005145537786466483 * (fTemp38 * fTemp72 / fTemp37)) / fTemp18)) / fTemp35 + (fTemp70 + 0.5 * (fTemp17 * fTemp72 / fTemp32)) / fTemp27 - fRec35[1]) / fTemp18;
			double fTemp75 = fTemp17 * (0.5 * (fTemp31 * (fRec35[1] + fTemp74) + (fTemp67 + 0.5 * fTemp71) / fTemp20) - fRec34[1]) / fTemp18;
			double fTemp76 = fTemp17 * (0.5 * (fTemp26 * (fRec34[1] + fTemp75) + (fRec31[1] + fTemp69) / fTemp18) - fRec32[1]) / fTemp18;
			double fTemp77 = fTemp17 * (0.5 * (fRec32[1] + fTemp76) - fRec31[1]) / fTemp18;
			fRec31[0] = fRec31[1] + 2.0 * fTemp77;
			fRec32[0] = fRec32[1] + 2.0 * fTemp76;
			double fRec33 = fRec31[1] + fTemp77;
			fRec34[0] = fRec34[1] + 2.0 * fTemp75;
			fRec35[0] = fRec35[1] + 2.0 * fTemp74;
			double fTemp78 = fTemp17 * (fTemp62 - fRec39[1]);
			double fTemp79 = fTemp17 * ((fRec39[1] + (fTemp78 + fSlow17 * fTemp44 * fRec36[1] - fRec38[1]) / fTemp18) / fTemp45 - fRec36[1]) / fTemp18;
			fRec36[0] = fRec36[1] + 2.0 * fTemp79;
			double fTemp80 = fRec36[1] + fTemp79;
			double fRec37 = fTemp80;
			fRec38[0] = fRec38[1] + 2.0 * (fTemp17 * (fSlow17 * fTemp80 - fRec38[1]) / fTemp18);
			fRec39[0] = fRec39[1] + 2.0 * (fTemp78 / fTemp18);
			double fTemp81 = fTemp17 * (fTemp62 - fRec43[1]);
			double fTemp82 = (fTemp62 - (fRec43[1] + (fTemp81 - fRec40[1] + fTemp17 * fRec42[1] / fTemp18) / fTemp18)) / fTemp45;
			double fTemp83 = fSlow17 * fTemp82;
			double fTemp84 = fTemp17 * (fTemp83 - fRec42[1]) / fTemp18;
			fRec40[0] = fRec40[1] + 2.0 * (fTemp17 * (fTemp83 - (fTemp84 + fRec40[1] + fRec42[1])) / fTemp18);
			double fRec41 = fTemp82;
			fRec42[0] = fRec42[1] + 2.0 * fTemp84;
			fRec43[0] = fRec43[1] + 2.0 * (fTemp81 / fTemp18);
			double fTemp85 = fTemp62 - (fRec46[1] + fTemp53 * fRec47[1]);
			double fTemp86 = fTemp17 * fTemp85 / fTemp54;
			double fTemp87 = std::max<double>(-1.0, std::min<double>(1.0, fRec47[1] + fTemp86));
			double fTemp88 = 1.0 - 0.3333333333333333 * FxAnalog_faustpower2_f(fTemp87);
			double fTemp89 = fTemp17 * fTemp87 * fTemp88;
			double fRec44 = fRec46[1] + fTemp89;
			double fTemp90 = fTemp87 * fTemp88;
			double fRec45 = fTemp90;
			fRec46[0] = fRec46[1] + 2.0 * fTemp89;
			fRec47[0] = fTemp86 + fTemp90;
			output1[i0] = FAUSTFLOAT(tanh(((iSlow1) ? ((iSlow18) ? fRec45 : ((iSlow19) ? fRec44 : fRec41)) : ((iSlow2) ? fRec37 : ((iSlow3) ? 0.3 * fRec33 : fRec30)))));
			iVec0[1] = iVec0[0];
			fRec7[1] = fRec7[0];
			fRec8[1] = fRec8[0];
			fRec5[1] = fRec5[0];
			fRec0[1] = fRec0[0];
			fRec1[1] = fRec1[0];
			fRec2[1] = fRec2[0];
			fRec3[1] = fRec3[0];
			fRec9[1] = fRec9[0];
			fRec10[1] = fRec10[0];
			fRec12[1] = fRec12[0];
			fRec13[1] = fRec13[0];
			fRec14[1] = fRec14[0];
			fRec16[1] = fRec16[0];
			fRec17[1] = fRec17[0];
			fRec18[1] = fRec18[0];
			fRec20[1] = fRec20[0];
			fRec21[1] = fRec21[0];
			fRec24[1] = fRec24[0];
			fRec25[1] = fRec25[0];
			fRec26[1] = fRec26[0];
			fRec27[1] = fRec27[0];
			fRec28[1] = fRec28[0];
			fRec29[1] = fRec29[0];
			fRec31[1] = fRec31[0];
			fRec32[1] = fRec32[0];
			fRec34[1] = fRec34[0];
			fRec35[1] = fRec35[0];
			fRec36[1] = fRec36[0];
			fRec38[1] = fRec38[0];
			fRec39[1] = fRec39[0];
			fRec40[1] = fRec40[0];
			fRec42[1] = fRec42[0];
			fRec43[1] = fRec43[0];
			fRec46[1] = fRec46[0];
			fRec47[1] = fRec47[0];
		}
	}

};

static const char* const nAnalog_model[] { "Ladder", "Diode", "MS low", "MS high", "OB low", "OB band" };
static const Knob kAnalog[] { { "cutoff", "Cutoff", 30.0f, 16000.0f, 1200.0f, 1, "Hz", 0, nullptr }, { "reso", "Reso", 0.0f, 1.0f, 0.4f, 0, "%", 0, nullptr }, { "model", "Model", 0.0f, 5.0f, 0.0f, 2, "", 6, nAnalog_model }, { "env", "Touch", -1.0f, 1.0f, 0.0f, 0, "%", 0, nullptr }, { "drive", "Drive", 0.0f, 1.0f, 0.2f, 0, "%", 0, nullptr }, { "rate", "LFO rate", 0.05f, 20.0f, 1.0f, 1, "Hz", 0, nullptr }, { "lfo", "LFO", 0.0f, 1.0f, 0.0f, 0, "%", 0, nullptr } };

// ---------------- Shifter
/* ------------------------------------------------------------
name: "faust_Shift"
Code generated with Faust 2.70.3 (https://faust.grame.fr)
Compilation options: -lang cpp -ct 1 -cn FxShift -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0
------------------------------------------------------------ */



/* link with : "" */




static float FxShift_faustpower3_f(float value) {
	return value * value * value;
}

class FxShift : public dsp {
	
 private:
	
	FAUSTFLOAT fHslider0;
	int iVec0[2];
	FAUSTFLOAT fHslider1;
	int fSampleRate;
	float fConst1;
	float fRec1[2];
	int IOTA0;
	FAUSTFLOAT fHslider2;
	float fConst2;
	FAUSTFLOAT fHslider3;
	float fVec1[2];
	float fConst4;
	float fConst5;
	float fRec6[2];
	float fVec2[2];
	float fRec5[3];
	float fRec4[3];
	float fRec3[3];
	float fRec2[3];
	float fRec10[3];
	float fRec9[3];
	float fRec8[3];
	float fRec7[3];
	float fRec0[131072];
	float fVec3[2];
	float fRec16[2];
	float fVec4[2];
	float fRec15[3];
	float fRec14[3];
	float fRec13[3];
	float fRec12[3];
	float fRec20[3];
	float fRec19[3];
	float fRec18[3];
	float fRec17[3];
	float fRec11[131072];
	
 public:
	FxShift() {}

	void metadata(Meta* m) { 
		m->declare("compile_options", "-lang cpp -ct 1 -cn FxShift -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0");
		m->declare("delays.lib/name", "Faust Delay Library");
		m->declare("delays.lib/version", "1.1.0");
		m->declare("filename", "faust_Shift.dsp");
		m->declare("filters.lib/fir:author", "Julius O. Smith III");
		m->declare("filters.lib/fir:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/fir:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/iir:author", "Julius O. Smith III");
		m->declare("filters.lib/iir:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/iir:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/lowpass0_highpass1", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass0_highpass1:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:author", "Julius O. Smith III");
		m->declare("filters.lib/lowpass:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/lowpass:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/name", "Faust Filters Library");
		m->declare("filters.lib/tf1:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf1s:author", "Julius O. Smith III");
		m->declare("filters.lib/tf1s:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf1s:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/tf2:author", "Julius O. Smith III");
		m->declare("filters.lib/tf2:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/tf2:license", "MIT-style STK-4.3 license");
		m->declare("filters.lib/version", "1.3.0");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.7.0");
		m->declare("name", "faust_Shift");
		m->declare("oscillators.lib/name", "Faust Oscillator Library");
		m->declare("oscillators.lib/version", "1.5.0");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		float fConst0 = std::min<float>(1.92e+05f, std::max<float>(1.0f, float(fSampleRate)));
		fConst1 = 1.0f / fConst0;
		fConst2 = 0.001f * fConst0;
		float fConst3 = 1.0f / std::tan(28274.334f / fConst0);
		fConst4 = 1.0f - fConst3;
		fConst5 = 1.0f / (fConst3 + 1.0f);
	}
	
	virtual void instanceResetUserInterface() {
		fHslider0 = FAUSTFLOAT(0.0f);
		fHslider1 = FAUSTFLOAT(0.1f);
		fHslider2 = FAUSTFLOAT(4e+01f);
		fHslider3 = FAUSTFLOAT(0.2f);
	}
	
	virtual void instanceClear() {
		for (int l0 = 0; l0 < 2; l0 = l0 + 1) {
			iVec0[l0] = 0;
		}
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			fRec1[l1] = 0.0f;
		}
		IOTA0 = 0;
		for (int l2 = 0; l2 < 2; l2 = l2 + 1) {
			fVec1[l2] = 0.0f;
		}
		for (int l3 = 0; l3 < 2; l3 = l3 + 1) {
			fRec6[l3] = 0.0f;
		}
		for (int l4 = 0; l4 < 2; l4 = l4 + 1) {
			fVec2[l4] = 0.0f;
		}
		for (int l5 = 0; l5 < 3; l5 = l5 + 1) {
			fRec5[l5] = 0.0f;
		}
		for (int l6 = 0; l6 < 3; l6 = l6 + 1) {
			fRec4[l6] = 0.0f;
		}
		for (int l7 = 0; l7 < 3; l7 = l7 + 1) {
			fRec3[l7] = 0.0f;
		}
		for (int l8 = 0; l8 < 3; l8 = l8 + 1) {
			fRec2[l8] = 0.0f;
		}
		for (int l9 = 0; l9 < 3; l9 = l9 + 1) {
			fRec10[l9] = 0.0f;
		}
		for (int l10 = 0; l10 < 3; l10 = l10 + 1) {
			fRec9[l10] = 0.0f;
		}
		for (int l11 = 0; l11 < 3; l11 = l11 + 1) {
			fRec8[l11] = 0.0f;
		}
		for (int l12 = 0; l12 < 3; l12 = l12 + 1) {
			fRec7[l12] = 0.0f;
		}
		for (int l13 = 0; l13 < 131072; l13 = l13 + 1) {
			fRec0[l13] = 0.0f;
		}
		for (int l14 = 0; l14 < 2; l14 = l14 + 1) {
			fVec3[l14] = 0.0f;
		}
		for (int l15 = 0; l15 < 2; l15 = l15 + 1) {
			fRec16[l15] = 0.0f;
		}
		for (int l16 = 0; l16 < 2; l16 = l16 + 1) {
			fVec4[l16] = 0.0f;
		}
		for (int l17 = 0; l17 < 3; l17 = l17 + 1) {
			fRec15[l17] = 0.0f;
		}
		for (int l18 = 0; l18 < 3; l18 = l18 + 1) {
			fRec14[l18] = 0.0f;
		}
		for (int l19 = 0; l19 < 3; l19 = l19 + 1) {
			fRec13[l19] = 0.0f;
		}
		for (int l20 = 0; l20 < 3; l20 = l20 + 1) {
			fRec12[l20] = 0.0f;
		}
		for (int l21 = 0; l21 < 3; l21 = l21 + 1) {
			fRec20[l21] = 0.0f;
		}
		for (int l22 = 0; l22 < 3; l22 = l22 + 1) {
			fRec19[l22] = 0.0f;
		}
		for (int l23 = 0; l23 < 3; l23 = l23 + 1) {
			fRec18[l23] = 0.0f;
		}
		for (int l24 = 0; l24 < 3; l24 = l24 + 1) {
			fRec17[l24] = 0.0f;
		}
		for (int l25 = 0; l25 < 131072; l25 = l25 + 1) {
			fRec11[l25] = 0.0f;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FxShift* clone() {
		return new FxShift();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("faust_Shift");
		ui_interface->addHorizontalSlider("delay", &fHslider2, FAUSTFLOAT(4e+01f), FAUSTFLOAT(1.0f), FAUSTFLOAT(5e+02f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("feedback", &fHslider3, FAUSTFLOAT(0.2f), FAUSTFLOAT(0.0f), FAUSTFLOAT(0.95f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("mode", &fHslider0, FAUSTFLOAT(0.0f), FAUSTFLOAT(0.0f), FAUSTFLOAT(2.0f), FAUSTFLOAT(1e-05f));
		ui_interface->addHorizontalSlider("shift", &fHslider1, FAUSTFLOAT(0.1f), FAUSTFLOAT(-1.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(1e-05f));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT**  inputs, FAUSTFLOAT**  outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		float fSlow0 = float(fHslider0);
		int iSlow1 = fSlow0 > 1.5f;
		float fSlow2 = 1e+03f * FxShift_faustpower3_f(float(fHslider1));
		float fSlow3 = fConst1 * std::fabs(fSlow2);
		float fSlow4 = fConst2 * float(fHslider2);
		int iSlow5 = int(fSlow4);
		int iSlow6 = std::min<int>(65537, std::max<int>(0, iSlow5 + 1)) + 1;
		float fSlow7 = std::floor(fSlow4);
		float fSlow8 = fSlow4 - fSlow7;
		int iSlow9 = std::min<int>(65537, std::max<int>(0, iSlow5)) + 1;
		float fSlow10 = fSlow7 + (1.0f - fSlow4);
		float fSlow11 = float(fHslider3);
		float fSlow12 = float(-((fSlow2 > 0.0f) - (fSlow2 < 0.0f)));
		float fSlow13 = float(((std::fabs(fSlow0 + -1.0f) < 0.5f) ? -1 : 1));
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			iVec0[0] = 1;
			float fTemp0 = ((1 - iVec0[1]) ? 0.0f : fSlow3 + fRec1[1]);
			fRec1[0] = fTemp0 - std::floor(fTemp0);
			float fTemp1 = 6.2831855f * fRec1[0];
			float fTemp2 = std::sin(fTemp1);
			float fTemp3 = fSlow11 * (fSlow10 * fRec0[(IOTA0 - iSlow9) & 131071] + fSlow8 * fRec0[(IOTA0 - iSlow6) & 131071]);
			fVec1[0] = fTemp3;
			fRec6[0] = -(fConst5 * (fConst4 * fRec6[1] - (fTemp3 + fVec1[1])));
			float fTemp4 = float(input0[i0]) + tanhf(fRec6[0]);
			fVec2[0] = fTemp4;
			fRec5[0] = fTemp4 + 0.1617585f * fRec5[2];
			fRec4[0] = 0.1617585f * fRec5[0] + 0.73302895f * fRec4[2] - fRec5[2];
			fRec3[0] = 0.73302895f * fRec4[0] + 0.9453497f * fRec3[2] - fRec4[2];
			fRec2[0] = 0.9453497f * fRec3[0] + 0.99059916f * fRec2[2] - fRec3[2];
			float fTemp5 = std::cos(fTemp1);
			fRec10[0] = fVec2[1] + 0.47940087f * fRec10[2];
			fRec9[0] = 0.47940087f * fRec10[0] + 0.8762185f * fRec9[2] - fRec10[2];
			fRec8[0] = 0.8762185f * fRec9[0] + 0.9765976f * fRec8[2] - fRec9[2];
			fRec7[0] = 0.9765976f * fRec8[0] + 0.9974992f * fRec7[2] - fRec8[2];
			fRec0[IOTA0 & 131071] = ((iSlow1) ? 1.4f * fTemp4 * fTemp5 : (0.9974992f * fRec7[0] - fRec7[2]) * fTemp5 - fSlow12 * (0.99059916f * fRec2[0] - fRec2[2]) * fTemp2);
			output0[i0] = FAUSTFLOAT(fRec0[IOTA0 & 131071]);
			float fTemp6 = fSlow11 * (fSlow10 * fRec11[(IOTA0 - iSlow9) & 131071] + fSlow8 * fRec11[(IOTA0 - iSlow6) & 131071]);
			fVec3[0] = fTemp6;
			fRec16[0] = -(fConst5 * (fConst4 * fRec16[1] - (fTemp6 + fVec3[1])));
			float fTemp7 = float(input1[i0]) + tanhf(fRec16[0]);
			fVec4[0] = fTemp7;
			fRec15[0] = fTemp7 + 0.1617585f * fRec15[2];
			fRec14[0] = 0.1617585f * fRec15[0] + 0.73302895f * fRec14[2] - fRec15[2];
			fRec13[0] = 0.73302895f * fRec14[0] + 0.9453497f * fRec13[2] - fRec14[2];
			fRec12[0] = 0.9453497f * fRec13[0] + 0.99059916f * fRec12[2] - fRec13[2];
			fRec20[0] = fVec4[1] + 0.47940087f * fRec20[2];
			fRec19[0] = 0.47940087f * fRec20[0] + 0.8762185f * fRec19[2] - fRec20[2];
			fRec18[0] = 0.8762185f * fRec19[0] + 0.9765976f * fRec18[2] - fRec19[2];
			fRec17[0] = 0.9765976f * fRec18[0] + 0.9974992f * fRec17[2] - fRec18[2];
			fRec11[IOTA0 & 131071] = ((iSlow1) ? 1.4f * fTemp7 * fTemp5 : fTemp5 * (0.9974992f * fRec17[0] - fRec17[2]) - fSlow12 * fTemp2 * (0.99059916f * fRec12[0] - fRec12[2]) * fSlow13);
			output1[i0] = FAUSTFLOAT(fRec11[IOTA0 & 131071]);
			iVec0[1] = iVec0[0];
			fRec1[1] = fRec1[0];
			IOTA0 = IOTA0 + 1;
			fVec1[1] = fVec1[0];
			fRec6[1] = fRec6[0];
			fVec2[1] = fVec2[0];
			fRec5[2] = fRec5[1];
			fRec5[1] = fRec5[0];
			fRec4[2] = fRec4[1];
			fRec4[1] = fRec4[0];
			fRec3[2] = fRec3[1];
			fRec3[1] = fRec3[0];
			fRec2[2] = fRec2[1];
			fRec2[1] = fRec2[0];
			fRec10[2] = fRec10[1];
			fRec10[1] = fRec10[0];
			fRec9[2] = fRec9[1];
			fRec9[1] = fRec9[0];
			fRec8[2] = fRec8[1];
			fRec8[1] = fRec8[0];
			fRec7[2] = fRec7[1];
			fRec7[1] = fRec7[0];
			fVec3[1] = fVec3[0];
			fRec16[1] = fRec16[0];
			fVec4[1] = fVec4[0];
			fRec15[2] = fRec15[1];
			fRec15[1] = fRec15[0];
			fRec14[2] = fRec14[1];
			fRec14[1] = fRec14[0];
			fRec13[2] = fRec13[1];
			fRec13[1] = fRec13[0];
			fRec12[2] = fRec12[1];
			fRec12[1] = fRec12[0];
			fRec20[2] = fRec20[1];
			fRec20[1] = fRec20[0];
			fRec19[2] = fRec19[1];
			fRec19[1] = fRec19[0];
			fRec18[2] = fRec18[1];
			fRec18[1] = fRec18[0];
			fRec17[2] = fRec17[1];
			fRec17[1] = fRec17[0];
		}
	}

};

static const char* const nShift_mode[] { "Up", "Up, down", "Ring" };
static const Knob kShift[] { { "shift", "Shift", -1.0f, 1.0f, 0.1f, 0, "Hz3", 0, nullptr }, { "mode", "Mode", 0.0f, 2.0f, 0.0f, 2, "", 3, nShift_mode }, { "feedback", "Feedback", 0.0f, 0.95f, 0.2f, 0, "%", 0, nullptr }, { "delay", "Delay", 1.0f, 500.0f, 40.0f, 1, "ms", 0, nullptr } };

static const Effect effects[] {
    { "Guitar amp", "Distortion", "valve amp with seven voices. Put a Cab after it", false, 7, kAmp, [] (int r) -> dsp* { auto* d = new FxAmp(); d->init (r); return d; } },
    { "Fuzz", "Distortion", "thick sustain, with a scooped or full middle", false, 5, kFuzz, [] (int r) -> dsp* { auto* d = new FxFuzz(); d->init (r); return d; } },
    { "Wah", "Filter", "a wah pedal: by hand, by how hard you play, or by itself", false, 6, kWah, [] (int r) -> dsp* { auto* d = new FxWah(); d->init (r); return d; } },
    { "Octaver", "Pitch", "one and two octaves down and one up, for single notes", false, 5, kOctaver, [] (int r) -> dsp* { auto* d = new FxOctaver(); d->init (r); return d; } },
    { "Rotary speaker", "Movement", "turning horn and drum that take time to speed up", false, 5, kRotary, [] (int r) -> dsp* { auto* d = new FxRotary(); d->init (r); return d; } },
    { "Vibe", "Movement", "the uneven throb of a 1968 phaser and its lamp", false, 5, kVibe, [] (int r) -> dsp* { auto* d = new FxVibe(); d->init (r); return d; } },
    { "Spring reverb", "Space and stereo", "the tank of a guitar amp: it drips", true, 5, kSpring, [] (int r) -> dsp* { auto* d = new FxSpring(); d->init (r); return d; } },
    { "Plate reverb", "Space and stereo", "a steel plate: dense and bright at once", true, 6, kPlate, [] (int r) -> dsp* { auto* d = new FxPlate(); d->init (r); return d; } },
    { "Hall", "Space and stereo", "concert hall with separate low and mid times", true, 5, kHall, [] (int r) -> dsp* { auto* d = new FxHall(); d->init (r); return d; } },
    { "Shimmer", "Space and stereo", "a reverb that climbs: each pass comes back higher", true, 5, kShimmer, [] (int r) -> dsp* { auto* d = new FxShimmer(); d->init (r); return d; } },
    { "Tape", "Distortion", "tape machine: wow, flutter, soft tops, low bump", false, 6, kTape, [] (int r) -> dsp* { auto* d = new FxTape(); d->init (r); return d; } },
    { "Noise gate", "Dynamics", "closes when you stop playing, so that hum and hiss go", false, 5, kGate, [] (int r) -> dsp* { auto* d = new FxGate(); d->init (r); return d; } },
    { "Punch", "Dynamics", "more or less of the hit, more or less of what follows it", false, 4, kPunch, [] (int r) -> dsp* { auto* d = new FxPunch(); d->init (r); return d; } },
    { "Multiband", "Dynamics", "three compressors for the lows, the mids and the highs", false, 7, kBands, [] (int r) -> dsp* { auto* d = new FxBands(); d->init (r); return d; } },
    { "Flanger", "Movement", "two tapes slipping past each other", false, 6, kFlanger, [] (int r) -> dsp* { auto* d = new FxFlanger(); d->init (r); return d; } },
    { "Harmonizer", "Pitch", "two more voices at the distances you choose", false, 7, kHarmony, [] (int r) -> dsp* { auto* d = new FxHarmony(); d->init (r); return d; } },
    { "Analog filter", "Filter", "six filters of old synths", false, 7, kAnalog, [] (int r) -> dsp* { auto* d = new FxAnalog(); d->init (r); return d; } },
    { "Shifter", "Pitch", "shifts by hertz: clangs, slow phasing, ring", false, 4, kShift, [] (int r) -> dsp* { auto* d = new FxShift(); d->init (r); return d; } }
};
} // namespace tl::faust
