// Writes down everything ChucK knows about itself, for make_help.py. Only for making the help pages; not part of Twinlane.
// g++ -std=c++17 -D__PLATFORM_LINUX__ -D__DISABLE_MIDI__ ... docs.cpp -ltwinlane_chuck   (make_help.py does it)
#include "chuck.h"
#include <iostream>
static std::string flat (std::string s) { for (auto& c : s) if (c == '\n' || c == '\t' || c == '\r') c = ' '; return s; }
int main()
{
    ChucK ck; ck.setParam (CHUCK_PARAM_SAMPLE_RATE, 48000); ck.init(); ck.start(); auto* env = ck.vm()->env(); std::vector<Chuck_Type*> types; env->global()->get_types (types);
    for (auto* t : types)
    {
        if (t->array_depth > 0 || t->base_name.empty()) continue;
        std::cout << "class\t" << t->base_name << "\t" << (t->parent_type ? t->parent_type->base_name : "") << "\t" << (isa (t, env->ckt_uana) ? "analysis" : isa (t, env->ckt_ugen) ? "sound" : isa (t, env->ckt_event) ? "event" : "other") << "\t" << flat (t->doc) << "\n";
        for (auto& e : t->examples) std::cout << "example\t" << flat (e) << "\n";
        if (t->nspc == nullptr) continue; std::vector<Chuck_Func*> fs; t->nspc->get_funcs (fs); for (auto* first : fs) for (auto* f = first; f; f = f->next) { if (f->value_ref && f->value_ref->owner_class && f->value_ref->owner_class != t) continue; std::cout << "func\t" << (f->is_ctor ? "new" : f->is_static ? "static" : "member") << "\t" << f->base_name << "\t" << flat (f->signature (false, ! f->is_ctor)) << "\t" << flat (f->doc) << "\n"; }
        std::vector<Chuck_Value*> vs; t->nspc->get_values (vs); for (auto* v : vs) if (v->func_ref == nullptr && v->type && v->name[0] != '@') std::cout << "value\t" << (v->is_static ? "static" : "member") << "\t" << v->name << "\t" << v->type->name() << "\t" << flat (v->doc) << "\n";
    }
}
