/* Csound looks for plug-ins in folders. Twinlane has none for it, so every folder is empty. */
#pragma once
typedef struct { int none; } DIR; struct dirent { char d_name[260]; };
static __inline DIR* opendir (const char* n) { (void) n; return 0; }
static __inline struct dirent* readdir (DIR* d) { (void) d; return 0; }
static __inline int closedir (DIR* d) { (void) d; return 0; }
