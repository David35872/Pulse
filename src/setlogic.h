#pragma once
static U allowedBits(D count,D block){
 if(block>=MAXCPU/64||block*64>=count)return 0;
 D left=count-block*64;return left>=64?~(U)0:((U)1<<left)-1;
}
static D slotAt(D block,D col,D row){return block*64+col*8+row;}
static I parseHex(Str text,D block,D count,U*out){
 Str p=text;U v=0;D digits=0;
 while(*p==L' ')p++;
 Str prefix=p;D n=0;
 while(*p>=L'0'&&*p<=L'9'){if(n<10000)n=n*10+(*p-L'0');p++;}
 if(*p==L'/'){if(p==prefix||n!=block)return 0;p++;}else p=prefix;
 if(*p==L'0'&&(p[1]==L'x'||p[1]==L'X'))p+=2;
 while(*p&&*p!=L' '){
  W c=*p++;D d;
  if(c>=L'0'&&c<=L'9')d=c-L'0';
  else if(c>=L'a'&&c<=L'f')d=c-L'a'+10;
  else if(c>=L'A'&&c<=L'F')d=c-L'A'+10;
  else return 0;
  if(++digits>16)return 0;
  v=(v<<4)|d;
 }
 while(*p==L' ')p++;
 if(*p||!digits||!allowedBits(count,block)||(v&~allowedBits(count,block)))return 0;
 *out=v;return 1;
}
