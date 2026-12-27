// A tiny drum in the older VST kind, to test that Twinlane can use them. It sounds on its third and fourth outputs, as a drum kit might.
#include <cstring>
#include <cmath>
#include <cstdio>
#include "pluginterfaces/vst2.x/aeffectx.h"
struct P { AEffect e; double ph=0, hz=0, amp=0; float k=0.5f; float rate=48000; char mem[4]; };
static t_fstPtrInt disp (AEffect* e,int op,int i,t_fstPtrInt v,void* const p,float f){ auto& s=*(P*)e->object; switch(op){ case effClose: delete &s; return 0; case effGetEffectName: case effGetProductString: strcpy((char*)p,"Old Drum"); return 1; case effGetVendorString: strcpy((char*)p,"Test"); return 1; case effGetPlugCategory: return kPlugCategSynth; case effCanDo: return !strcmp((char*)p,"receiveVstMidiEvent")||!strcmp((char*)p,"receiveVstEvents"); case effSetSampleRate: s.rate=f; return 1; case effGetVstVersion: return 2400; case effGetParamName: strcpy((char*)p,"Tone"); return 0; case effGetChunk: memcpy(s.mem,&s.k,4); *(void**)p=s.mem; return 4; case effSetChunk: memcpy(&s.k,p,4); return 1;
 case effProcessEvents: { auto* ev=(VstEvents*)p; for(int n=0;n<ev->numEvents;++n){ auto* m=(VstMidiEvent*)ev->events[n]; if(((unsigned char)m->midiData[0]&0xf0)==0x90&&m->midiData[2]){ s.hz=440*pow(2,(m->midiData[1]-69)/12.0); s.amp=m->midiData[2]/127.0; } } return 1; } } return 0; }
static void run(AEffect* e,float**,float** o,int n){ auto& s=*(P*)e->object; for(int i=0;i<n;++i){ float v=float(sin(s.ph)*s.amp*s.k); s.ph+=6.2832*s.hz/s.rate; s.amp*=0.9999; o[0][i]=0; o[1][i]=0; o[2][i]=v; o[3][i]=v*0.5f; } }
#ifdef _WIN32
#define OUT_ __declspec(dllexport)
#else
#define OUT_ __attribute__((visibility("default")))
#endif
extern "C" OUT_ AEffect* VSTPluginMain(audioMasterCallback){ auto* s=new P; memset(&s->e,0,sizeof(s->e)); auto& e=s->e; e.magic=0x56737450; e.dispatcher=disp; e.processReplacing=run; e.process=run; e.setParameter=[](AEffect* x,int,float v){((P*)x->object)->k=v;}; e.getParameter=[](AEffect* x,int){return ((P*)x->object)->k;}; e.numParams=1; e.numPrograms=1; e.numOutputs=4; e.numInputs=0; e.flags=effFlagsIsSynth|effFlagsCanReplacing|effFlagsProgramChunks; e.object=s; e.uniqueID=12345; e.version=1; return &e; }
