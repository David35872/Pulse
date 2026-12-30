#pragma once
typedef struct {
 D size;H owner,instance;Str filter;W*custom;D customSize,index;
 W*file;D maxFile;W*fileTitle;D titleSize;Str directory,title;
 D flags;S offset,extension;Str defaultExt;L data;H hook;Str templateName;
 H reserved;D unused,extra;
} GameOpenFile;
_Static_assert(sizeof(GameOpenFile)==152&&offsetof(GameOpenFile,flags)==96,"OPENFILENAMEW x64");
