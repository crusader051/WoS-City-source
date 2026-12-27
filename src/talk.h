// talk.h (inside fog::hudring): a talk with somebody. The game's window at the bottom is left out; its letters are read off (they are drawn one by one) and laid out again:
// what the other one says stands beside his head, the answers beside the hero's. A frame behind the game, which nobody can see. Needs our letters (gametext); without them the game keeps its window.
struct TalkLine{float x,y;DWORD c;std::string s;float end;};struct TalkL{float x,x1,y;DWORD c;BYTE ch;};
static std::vector<TalkL> tkIn;static int talkAt=-9;static double tkT0=0;
static std::string tkName,tkBody;static std::vector<std::string> tkAns;static int tkSel=0;static std::string tkBtn[2];
static float tkNpc[3]={},tkCand[3]={},tkBest=99;static int tkSeen=-9,tkBoneAt=-9;
static bool talking(){return frameNo-talkAt<=1;}
static bool tkFont(){return gametext::on&&gametext::sheet[0]&&gametext::sheet[1]&&gametext::F.size()>12;}
static const int* tkG(BYTE c){return (const int*)&gametext::F[12]+(c<32?0:c-32)*7;}
// how tall somebody is: the highest point of his mesh as it was made (upright), put where his first bone is and taken over that bone's height
static std::unordered_map<unsigned long long,float> tkTall;static float tkUp=0,tkCandUp=0;
static float talkTall(Dev d,const Info& in,INT b,UINT mi,UINT nv){IDirect3DVertexBuffer9* v=nullptr;UINT o=0,st=0;d->GetStreamSource(0,&v,&o,&st);if(!v)return 0;unsigned long long key=((unsigned long long)(uintptr_t)v<<20)^(unsigned long long)((b+(INT)mi)*7919u+nv+o);auto it=tkTall.find(key);if(it!=tkTall.end()){v->Release();return it->second;}
 float top=0;int off=-1,ty=-1;IDirect3DVertexDeclaration9* dc=nullptr;d->GetVertexDeclaration(&dc);if(dc){D3DVERTEXELEMENT9 e[70];UINT c=70;if(SUCCEEDED(dc->GetDeclaration(e,&c)))for(UINT i=0;i+1<c;i++)if(!e[i].Usage&&!e[i].UsageIndex&&!e[i].Stream){off=e[i].Offset;ty=e[i].Type;}dc->Release();}
 float sc[3]={1,1,1},ad[3]={};for(int i=0;i<3;i++){if(in.ds>=0)sc[i]=rawV[in.ds*4+i];if(in.db>=0)ad[i]=rawV[in.db*4+i];}const float* R=rawV+in.bone*4+4;void* q=nullptr;if(off>=0&&st&&nv&&nv<30000&&(ty==D3DDECLTYPE_FLOAT3||ty==D3DDECLTYPE_SHORT4N||ty==D3DDECLTYPE_SHORT4)&&SUCCEEDED(v->Lock(o+(b+(INT)mi)*st,nv*st,&q,D3DLOCK_READONLY))){top=-99;for(UINT i=0;i<nv;i++){const BYTE* z=(const BYTE*)q+i*st+off;float y=0;for(int k=0;k<3;k++)y+=R[k]*((ty==D3DDECLTYPE_FLOAT3?((const float*)z)[k]:((const short*)z)[k]*(ty==D3DDECLTYPE_SHORT4N?1/32767.f:1.f))*sc[k]+ad[k]);top=std::max(top,y);}v->Unlock();}
 char l[120];sprintf(l,"talk: mesh nv %u type %d ds %d db %d row %.2f %.2f %.2f top %.3f bone y %.3f hero y %.3f",nv,ty,in.ds,in.db,R[0],R[1],R[2],top,rawV[in.bone*4+7],((const float*)0x10F96E0)[1]);logLine(l);
 v->Release();tkTall[key]=top;return top;}
// a skinned mesh near the hero while they talk: the first bone stands where its owner stands
static void talkBody(Dev d,const Info& in,INT bv,UINT mi,UINT nv){const int bone=in.bone;if(!talking()||bone<0)return;const float* b=rawV+bone*4;const float* h=(const float*)0x10F96E0;float r=hypotf(b[3]-h[0],b[11]-h[2]);if(r<.45f||r>4.5f||fabsf(b[7]-h[1])>2.5f)return;
 if(tkBoneAt!=frameNo){if(tkBest<9){float g=tkSeen<talkAt-30||hypotf(tkCand[0]-tkNpc[0],tkCand[2]-tkNpc[2])>1.2f?1:.2f;for(int i=0;i<3;i++)tkNpc[i]+=(tkCand[i]-tkNpc[i])*g;tkUp=g==1?tkCandUp:std::max(tkUp,tkCandUp);tkSeen=frameNo;}tkBest=99;tkCandUp=0;tkBoneAt=frameNo;}
 float tall=talkTall(d,in,bv,mi,nv);if(tall>.2f&&tall<3&&(tkBest>9||hypotf(b[3]-tkCand[0],b[11]-tkCand[2])<.3f))tkCandUp=std::max(tkCandUp,b[7]+tall);
 if(r<tkBest){tkBest=r;tkCand[0]=b[3];tkCand[1]=b[7];tkCand[2]=b[11];}}
static void talkLetter(Dev d,const float* f,std::vector<TalkL>& tkIn){DWORD c=((const DWORD*)f)[3]&0xffffff;if(!c)return;IDirect3DBaseTexture9* t=nullptr;d->GetTexture(0,&t);int n=t==gametext::sheet[0]?0:t==gametext::sheet[1]?1:-1;if(t)t->Release();if(n<0)return;
 static std::unordered_map<int,BYTE> m[2];if(m[n].empty()){size_t one=224*28+224*16+1536*1536;const int* g=(const int*)&gametext::F[12+(one)*n];for(int i=223;i>=0;i--)m[n][g[i*7]*1024+g[i*7+1]]=BYTE(i+32);}
 auto it=m[n].find(int(f[4]*512+.5f)*1024+int(f[5]*512+.5f));if(it==m[n].end())return;const int* g=(const int*)&gametext::F[12+(size_t)(224*44+1536*1536)*n]+(it->second-32)*7;float k=(f[13]-f[1])/std::max(1,g[3]);tkIn.push_back({f[0]-g[4]*k*.9f,f[6],f[1]-g[5]*k,c,it->second});}
static std::string tkTrim(std::string s){while(!s.empty()&&s.back()==' ')s.pop_back();size_t i=0;while(i<s.size()&&s[i]==' ')i++;return s.substr(i);}
static BYTE tkLow(BYTE c){return c>=0xc0&&c<=0xdf?c+32:c==0xa8?0xb8:c>='A'&&c<='Z'?c+32:c;}
static std::string tkCase(std::string s,bool words){bool caps=true,first=true;for(char c:s)if(tkLow((BYTE)c)==(BYTE)c&&((BYTE)c>=0xe0||(c>='a'&&c<='z')))caps=false;if(!caps||s.find('.')!=std::string::npos)return s;for(char& c:s){BYTE l=tkLow((BYTE)c);if(!first)c=(char)l;first=words&&(c==' '||(c=='-'&&false));}return s;}   // the game shouts names and buttons
static void talkRead(){   // letters -> lines -> name, words, answers, buttons
 std::vector<TalkLine> L;for(auto& a:tkIn){TalkLine* l=nullptr;for(auto& q:L)if(fabsf(q.y-a.y)<4&&(a.y<400||a.x-q.end<25)&&a.x>q.end-12)l=&q;if(!l){L.push_back({a.x,a.y,a.c,"",a.x});l=&L.back();}else if(a.x-l->end>2.2f&&!l->s.empty()&&l->s.back()!=' '&&a.ch!=' ')l->s+=' ';l->s+=(char)a.ch;l->end=a.x1;}
 std::stable_sort(L.begin(),L.end(),[](const TalkLine& a,const TalkLine& b){return fabsf(a.y-b.y)<4?a.x<b.x:a.y<b.y;});
#ifndef PLAY_BUILD
 {static std::string was;std::string s;char t[80];for(auto& l:L){sprintf(t,"%.0f %.0f %06lx ",l.x,l.y,(unsigned long)l.c);s+=t+l.s+"\n";}if(s!=was){was=s;if(FILE* f=fopen("talk.txt","w")){fputs(s.c_str(),f);fclose(f);}}}
#endif
 std::string nm,bd,bt[2];std::vector<std::string> an;int sel=0,nb=0;bool first=true;
 for(auto& l:L){std::string s=tkTrim(l.s);if(s.empty())continue;if(l.y>400){if(nb<2)bt[nb++]=s;continue;}if(first&&l.x>75){nm=s;first=false;continue;}first=false;
  if(l.y>340&&s.size()>1&&s[0]=='-'&&(l.c!=0xffffff||!bd.empty())){if(l.c==0xff0000)sel=(int)an.size();an.push_back(tkTrim(s.substr(1)));}else if(!an.empty())an.back()+=" "+s;else bd+=(bd.empty()?"":" ")+s;}
#ifndef PLAY_BUILD
 if(FILE* f=fopen("talkdemo.txt","rb")){char b[600];std::vector<std::string> v;while(fgets(b,600,f)){std::string q=b;while(!q.empty()&&(q.back()=='\n'||q.back()=='\r'))q.pop_back();v.push_back(q);}fclose(f);if(v.size()>2){nm=v[0];bd=v[1];an.assign(v.begin()+2,v.end());sel=int(clk()/3)%(int)an.size();}}
#endif
 if(bd!=tkBody)tkT0=std::max(tkT0,clk()-.12);tkName=tkCase(nm,true);tkBody=bd;tkAns=an;tkSel=sel;tkBtn[0]=tkCase(bt[0],false);tkBtn[1]=tkCase(bt[1],false);tkIn.clear();}
// \1 in a line = room for the picture of a button
static const float ICONW=46;
static float tkWide(const std::string& s,float px){float w=0;for(char c:s)w+=c==1?ICONW:tkG((BYTE)c)[6]+1.2f;return w*px/42;}
static std::vector<std::string> tkWrap(const std::string& s,float px,float w){std::vector<std::string> o;std::string l;size_t i=0;while(i<s.size()){size_t e=s.find(' ',i);if(e==std::string::npos)e=s.size();std::string q=s.substr(i,e-i);if(!l.empty()&&tkWide(l+" "+q,px)>w){o.push_back(l);l=q;}else l+=(l.empty()?"":" ")+q;i=e+1;}if(!l.empty())o.push_back(l);return o;}
static std::vector<std::string> tkEven(const std::string& s,float px,float w){auto o=tkWrap(s,px,w);if(o.size()<2)return o;float a=w*.5f,b=w;for(int i=0;i<7;i++){float m=(a+b)/2;if(tkWrap(s,px,m).size()>o.size())a=m;else b=m;}return tkWrap(s,px,b);}   // lines of about one length
struct TalkPen{Pen& p;Dev d;float al;
 void pill(float x0,float y0,float x1,float y1,DWORD c,float a,float r=13){float hw=(x1-x0)/2,hh=(y1-y0)/2,m=14;const float A[4]={((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f,a*al},B[4]={hw,hh,std::min(r,hh),al};oPC(d,0,A,1);oPC(d,1,B,1);oSPS(d,psPill);p.quad(x0-m,y0-m,x1+m,y1+m,-hw-m,-hh-m,hw+m,hh+m);}
 void tail(float x,float y,float hx,float hy,DWORD c){const float s=hx>x?1.f:-1.f,tx=x+s*24,ty=y+std::clamp((hy-y)*.45f,-11.f,14.f),A[4]={((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f,al},B[4]={tx,ty,x-s*2,y};oPC(d,0,A,1);oPC(d,1,B,1);oSPS(d,psSeg);float x0=std::min(x-s*2,tx+s*2),x1=std::max(x-s*2,tx+s*2);p.quad(x0,y-26,x1,y+26,x0,y-26,x1,y+26);}
 void text(const std::string& s,float x,float y,float px,DWORD c){const float A[4]={((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f,al};oPC(d,0,A,1);oSPS(d,psType);d->SetTexture(0,gametext::sheet[0]);float k=px/42;y-=26*k;   // y = the middle of the capitals
  for(char ch:s){if(ch==1){x+=ICONW*k;continue;}const int* g=tkG((BYTE)ch);if(ch!=' ')p.quad(x+g[4]*k,y+g[5]*k,x+(g[4]+g[2])*k,y+(g[5]+g[3])*k,g[0]/512.f,g[1]/512.f,(g[0]+g[2])/512.f,(g[1]+g[3])/512.f);x+=(g[6]+1.2f)*k;}}
 void icon(int code,float x,float y,float r){IDirect3DTexture9* t=glyphs::one(d,glyphs::id(code,glyphs::dev(),true));if(!t)return;const float A[4]={1,1,1,al};oPC(d,0,A,1);oSPS(d,psPic);d->SetTexture(0,t);p.quad(x-r,y-r,x+r,y+r,0,0,1,1);}};
static void talkShow(Dev d){if(talkAt==frameNo)return;if(frameNo-talkAt>3){tkT0=clk();tkIn.clear();tkBody.clear();tkName.clear();tkAns.clear();tkSeen=-999;talkAt=frameNo;return;}talkAt=frameNo;talkRead();if(tkBody.empty()&&tkAns.empty())return;
 float t=std::clamp((float)(clk()-tkT0)/.2f,0.f,1.f);t=1-(1-t)*(1-t)*(1-t);Pen p(d);if(!p.ok)return;d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);TalkPen q{p,d,t};const float W=p.cw(),up=8*(1-t);
 float M[16];const bool cam=marks::vpFn&&marks::vpFn(M);auto at=[&](const float* w,float hi,float* o){if(!cam)return false;auto pr=[&](float y,float& X,float& Y){float a=M[0]*w[0]+M[1]*y+M[2]*w[2]+M[3],b=M[4]*w[0]+M[5]*y+M[6]*w[2]+M[7],c=M[12]*w[0]+M[13]*y+M[14]*w[2]+M[15];if(c<.2f)return false;X=(a/c*.5f+.5f)*W;Y=(.5f-b/c*.5f)*900;return true;};
  float x2,y2;if(!pr(w[1]+hi,o[0],o[1])||!pr(w[1]+hi-.3f,x2,y2))return false;o[2]=std::clamp(hypotf(x2-o[0],y2-o[1])/.3f,60.f,900.f);return o[0]>W*.04f&&o[0]<W*.96f&&o[1]>30&&o[1]<800;};
 const float* h=(const float*)0x10F96E0;static float sh[3],sn[3];static bool okH=false,okN=false;float a[3],b[3];const bool fresh=clk()-tkT0<.03;bool nh=at(h,.92f,a),nn=false;float npc[3]={tkNpc[0],h[1],tkNpc[2]};if(frameNo-tkSeen<20)nn=at(npc,tkUp>h[1]+.3f&&tkUp<h[1]+2.2f?tkUp-.13f-h[1]:.95f,b);
 auto ease=[&](float* s,const float* v,bool was){float g=fresh||!was||fabsf(s[0]-v[0])+fabsf(s[1]-v[1])>90?1:.18f;for(int i=0;i<3;i++)s[i]+=(v[i]-s[i])*g;};if(nh)ease(sh,a,okH);if(nn)ease(sn,b,okN);okH=nh;okN=nn;
 const bool left=nn&&nh?sn[0]<=sh[0]:nn?sn[0]<W*.5f:nh?sh[0]>W*.5f:true;   // which side the other one stands on
 // the other one: his name on white, his words on dark under it, both pushed to his side
 {const float px=22,lh=30;auto ln=tkEven(tkBody,px,470);float w=0;for(auto& s:ln)w=std::max(w,tkWide(s,px));w+=46;const float nw=tkWide(tkName,21)+42,bh=ln.size()*lh+26,all=std::max(w,nw);float e,y;
  if(nn){float g=sn[2]*.24f;e=left?sn[0]-g-38:sn[0]+g+38;y=sn[1]-14;}else{e=left?W*.05f+all:W*.95f-all;y=560;}
  if(left)e=std::max(e,48+all);else e=std::min(e,W-48-all);y=std::clamp(y,70.f,830-bh);bool line=nn&&!tkName.empty();
  if(nn){float g=sn[2]*.24f;if(left?e>sn[0]-g-14:e<sn[0]+g+14){y=std::min(sn[1]+sn[2]*.45f+30,830-bh);line=false;}}   // no room beside him: under his face
  auto box=[&](float ww,float yy,float hh,DWORD c,float al){if(left)q.pill(e-ww,yy,e,yy+hh,c,al);else q.pill(e,yy,e+ww,yy+hh,c,al);};
  if(!tkName.empty()){box(nw,y-19+up,38,0xf3f5fa,1);if(line)q.tail(e,y+up,sn[0],sn[1],0xf3f5fa);q.text(tkName,(left?e-nw:e)+21,y+up,21,0x0c0e15);}
  if(!ln.empty()){float y0=y+30+up;box(w,y0,bh,0x0a0c14,.80f);for(size_t i=0;i<ln.size();i++)q.text(ln[i],(left?e-w:e)+23,y0+13+lh*(i+.5f),px,0xeef1f7);}}
 // the hero: his answers, the chosen one red
 if(!tkAns.empty()){struct R{std::vector<std::string> l;float w,h,px;};std::vector<R> r;float all=0,H=0;for(size_t i=0;i<tkAns.size();i++){R x;x.px=(int)i==tkSel?22.5f:21;x.l=tkEven(tkAns[i],x.px,480);x.w=0;for(auto& s:x.l)x.w=std::max(x.w,tkWide(s,x.px));x.w+=44;x.h=x.l.size()*28+18;all=std::max(all,x.w);H+=x.h+10;r.push_back(x);}
  float s,y;bool line=nh;if(nh){float g=sh[2]*.26f;s=left?sh[0]+g+40:sh[0]-g-40;y=sh[1]-36;}else{s=left?W*.95f-all:W*.05f+all;y=560;}
  if(left)s=std::min(s,W-48-all);else s=std::max(s,48+all);y=std::clamp(y,60.f,800-H);if(nh){float g=sh[2]*.26f;if(left?s<sh[0]+g+10:s>sh[0]-g-10){y=std::min(sh[1]+sh[2]*.45f+30,800-H);line=false;}}
  y+=up;float ty0=y+r[0].h/2;for(size_t i=0;i<r.size();i++){const bool on_=(int)i==tkSel;if(on_)ty0=y+r[i].h/2;const float x0=left?s:s-r[i].w;q.pill(x0,y,x0+r[i].w,y+r[i].h,on_?0xe01c26:0x0a0c14,on_?1:.80f);for(size_t j=0;j<r[i].l.size();j++)q.text(r[i].l[j],x0+22,y+9+28*(j+.5f),r[i].px,on_?0xffffff:0xc6cddb);y+=r[i].h+10;}
  if(line)q.tail(s,ty0,sh[0],sh[1],0xe01c26);
  float x=left?s+4:s-all;static const int code[2]={glyphs::A,glyphs::B};for(int i=0;i<2;i++)if(!tkBtn[i].empty()){q.icon(code[i],x+15,y+20,15);q.text(tkBtn[i],x+38+1.5f,y+21.5f,18,0x05060a);q.text(tkBtn[i],x+38,y+20,18,0xffffff);x+=38+tkWide(tkBtn[i],18)+30;}}
 else if(!tkBtn[0].empty()){float x=W*.5f-60;q.icon(glyphs::A,x,850,15);q.text(tkBtn[0],x+24.5f,851.5f,18,0x05060a);q.text(tkBtn[0],x+23,850,18,0xffffff);}
}
// ---- a mission is about to begin (and the game's other questions of that kind): the same glass, but in the upper half and over a dimmed, stopped picture.
// Ours: the name large in the middle, a red line under it, what is to be done, the choices in a row.
static int msAt=-9;static double msT0=0;static std::vector<TalkL> msIn;static bool missionOn(){return frameNo-msAt<=1;}
static void missionShow(Dev d){
#ifndef PLAY_BUILD
 {static int w=-1;const int c=*(int*)(*(BYTE**)(*(BYTE**)0x102cffc+0xe8)+0x168);if(c!=w){w=c;char l[60];sprintf(l,"choice now %d",c);logLine(l);}}
#endif
 if(msAt==frameNo)return;if(frameNo-msAt>3){msT0=clk();msIn.clear();msAt=frameNo;return;}msAt=frameNo;struct Row{float y;std::vector<TalkLine> w;};std::vector<Row> R;
 for(auto& a:msIn){Row* q=nullptr;for(auto& z:R)if(fabsf(z.y-a.y)<4)q=&z;if(!q){R.push_back({a.y,{}});q=&R.back();}const bool bar=a.y>170;TalkLine* l=q->w.empty()?nullptr:&q->w.back();if(!l||(bar&&(a.x-l->end>14||a.x<l->end-4||l->c!=a.c))){q->w.push_back({a.x,a.y,a.c,"",a.x});l=&q->w.back();}else if(a.x-l->end>2.2f&&l->s.back()!=' '&&a.ch!=' ')l->s+=' ';l->s+=(char)a.ch;l->end=a.x1;}
 
#ifndef PLAY_BUILD
 {static size_t w=0;if(msIn.size()!=w){w=msIn.size();for(auto& q:R){std::string l;char z[60];sprintf(z,"msrow y %.1f x %.1f..%.1f: ",q.y,q.w.empty()?0:q.w[0].x,q.w.empty()?0:q.w.back().end);l=z;for(auto& k:q.w)l+="["+k.s+"]";logLine(l.c_str());}}}
#endif
 msIn.clear();std::stable_sort(R.begin(),R.end(),[](const Row& a,const Row& b){return a.y<b.y;});
 std::string title;std::vector<std::string> body,hint;std::vector<TalkLine> pick;for(auto& q:R){if(q.y<170){if(q.w.empty())continue;std::string t=tkTrim(q.w[0].s);if(t.empty())continue;if(title.empty())title=t;else body.push_back(t);}else for(auto& l:q.w){l.s=tkTrim(l.s);if(l.s.empty())continue;if(l.x<190)hint.push_back(tkCase(l.s,false));else pick.push_back(l);}}
 if(title.empty())return;
 auto byX=[](const TalkLine& a,const TalkLine& b){return a.x<b.x;};std::stable_sort(pick.begin(),pick.end(),byX);
 // one sentence the game broke in two is put together again; "New mission - go there" becomes the small line above the name and the errand below it
 for(size_t i=1;i<body.size();)if((BYTE)body[i][0]>=0xe0||(body[i][0]>='a'&&body[i][0]<='z')){body[i-1]+=' ';body[i-1]+=body[i];body.erase(body.begin()+i);}else i++;
 std::string over;if(!body.empty())for(const char* k:{"\315\356\342\356\345 \344\356\357\356\353\355\350\362\345\353\374\355\356\345 \347\340\344\340\355\350\345","\315\356\342\356\345 \347\340\344\340\355\350\345","\315\356\342\340\377 \343\356\355\352\340 \361 \362\360\376\352\340\354\350","New sub mission","New Mission","New trick race","\315\356\342\340\377 \354\350\361\361\350\377","\315\356\342\340\377 \357\356\344\354\350\361\361\350\377","\315\356\342\340\377 \362\360\376\352-\343\356\355\352\340"}){const size_t n=strlen(k);if(body[0].compare(0,n,k)==0&&(body[0].size()==n||body[0][n]==' '||body[0][n]==':')){over=k;size_t j=n;while(j<body[0].size()&&(body[0][j]==' '||body[0][j]=='-'||body[0][j]==':'||(BYTE)body[0][j]==0x96||(BYTE)body[0][j]==0x97))j++;body[0]=body[0].substr(j);if(body[0].empty())body.erase(body.begin());else{BYTE& c=(BYTE&)body[0][0];if(c>=0xe0)c-=32;}break;}}
 // the offer of a mission: the game says "Continue / Exit" there, which sounds like leaving the game
 {TalkLine *go=nullptr,*no=nullptr;for(auto& l:pick){if(l.s=="\317\360\356\344\356\353\346\350\362\374"||l.s=="Continue")go=&l;if(l.s=="\302\373\351\362\350"||l.s=="Exit"||l.s=="Quit")no=&l;}if(go&&no&&pick.size()==2&&title.find("\307\340\344\340\355\350\345")==std::string::npos&&title.compare(0,8,"Mission ")){const bool e=gametext::english();go->s=e?"Let's go":"\315\340\367\340\362\374";no->s=e?"Not now":"\315\345 \361\345\351\367\340\361";}}
 Pen p(d);if(!p.ok)return;d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);const float t0=(float)(clk()-msT0),W=p.cw(),mid=W/2;auto step=[&](float a,float n){float t=std::clamp((t0-a)/n,0.f,1.f);return 1-(1-t)*(1-t)*(1-t);};TalkPen q{p,d,1};
 auto line=[&](const std::string& s,float y,float px,DWORD c,float al){q.al=al;const float w=tkWide(s,px);q.text(s,mid-w/2+1.5f,y+2,px,0x05060a);q.text(s,mid-w/2,y,px,c);};
 float px=62;while(px>34&&tkWide(title,px)>W*.8f)px-=2;auto T=tkEven(title,px,W*.84f);float y=250-(T.size()-1)*px*.6f;const float a=step(0,.35f);if(!over.empty())line(over,y-px*.5f-30,24,0xff5a62,a);for(auto& s:T){line(s,y+10*(1-a),px,0xffffff,a);y+=px*1.18f;}
 y+=-px*1.18f+px*.5f+34;{const float g=step(.12f,.45f),h=std::clamp(tkWide(T[0],px)*.42f,190.f,420.f)*g;q.al=g;const float A[4]={.88f,.11f,.15f,g},B[4]={mid,h,y,2.2f};oPC(d,0,A,1);oPC(d,1,B,1);oSPS(d,psRule);if(h>1)p.quad(mid-h,y-4,mid+h,y+4,mid-h,y-4,mid+h,y+4);}
 // the game types the goals letter by letter: a line comes out when it is whole, so that nothing creeps about
 struct Typed{std::string s;double t,out;};static std::vector<Typed> ty;static double tyFor=0;if(tyFor!=msT0){tyFor=msT0;ty.clear();}while(ty.size()<body.size())ty.push_back({"",clk(),0});
 y+=46;for(size_t i=0;i<body.size();i++){std::string& b=body[i];Typed& w=ty[i];if(w.s!=b){w.s=b;w.t=clk();}if(!w.out&&(i+1<body.size()||clk()-w.t>.15))w.out=clk();if(!w.out)break;const float g=std::min(step(.2f,.3f),std::clamp((float)(clk()-w.out)/.3f,0.f,1.f));
  const bool goal=b.size()>2&&b[0]=='-',done=goal&&(title=="\307\340\344\340\355\350\345 \342\373\357\356\353\355\345\355\356"||title.compare(0,16,"Mission Complete")==0);if(goal){b=tkTrim(b.substr(1));BYTE& c=(BYTE&)b[0];if(c>=0xe0)c-=32;}bool first=true;   // what was done in the mission: with a red tick
  for(auto& s:tkWrap(b,27,W*.72f)){const float yy=y+8*(1-g);line(s,yy,27,0xe2e7f1,g);if(done&&first){const float A[4]={1,.29f,.33f,g},B[4]={p.k,0,0,0},x=mid-tkWide(s,27)/2-24;oPC(d,0,A,1);oPC(d,1,B,1);oSPS(d,psTick);p.quad(x-11,yy-11,x+11,yy+11,-11,-11,11,11);}first=false;y+=40;}}
 y=std::max(y+38,480.f);const float g=step(.32f,.25f);float all=0;for(auto& l:pick)all+=tkWide(l.s,27)+64;float x=mid-all/2+32;for(auto& l:pick){const float w=tkWide(l.s,27);const bool on_=l.c==0xffffff;q.al=g;q.text(l.s,x+1.5f,y+2,27,0x05060a);q.text(l.s,x,y,27,on_?0xffffff:0xa4adbd);if(on_)q.pill(x,y+24,x+w,y+28,0xe01c26,1,2);x+=w+64;}
 float hw=0;for(auto& s:hint)hw+=38+tkWide(s,18)+30;x=mid-hw/2+15;y+=84;for(size_t i=0;i<hint.size();i++){q.al=g*.85f;q.icon(i+1<hint.size()?glyphs::DPAD:glyphs::A,x+15,y,15);q.text(hint[i],x+38,y,18,0xcfd6e4);x+=38+tkWide(hint[i],18)+30;}
}
// ---- the title of a story mission: the game slides a black band with honeycomb ends across the picture, the hero of the scene is behind it.
// Ours: the name alone, a red line under it and a soft shadow, nothing is covered. The band's own way in and out drives the fade.
static int stAt=-9;static double stT0=0;static float stY=0,stK=1;static std::vector<TalkL> stIn;
// the buttons inside its words: the game puts them where its own small letters leave a gap; ours stand in the gap of our line. x, y = the game's place, X, Y, r = ours
struct StIcon{float x,y,X,Y,r,a;};static std::vector<StIcon> stIc,stTo;
static bool stripIcon(float x,float y,StIcon& to){if(frameNo-stAt>1||fabsf(y-stY)>34*std::max(stK,.4f))return false;for(auto& i:stIc)if(fabsf(i.x-x)<4&&fabsf(i.y-y)<4){x=i.x;y=i.y;goto got;}stIc.push_back({x,y,0,0,0,0});
 got:to.a=0;float b=14;for(auto& i:stTo){const float r=hypotf(i.x-x,i.y-y);if(r<b){b=r;to=i;}}return true;}
static bool stripLetter(const float* f){return frameNo-stAt<=1&&fabsf(f[1]+8-stY)<34*std::max(stK,.4f);}
static void stripShow(Dev d){stY=(1-rawV[7])*240;stK=fabsf(rawV[0])/.5859f;if(stAt==frameNo)return;if(frameNo-stAt>3){stT0=0;stIn.clear();stIc.clear();stTo.clear();stAt=frameNo;return;}stAt=frameNo;
 {float h=0;for(auto& i:stIc){size_t at=stIn.size();float best=1e9f;int row=-1;for(size_t k=0;k<stIn.size();k++){const float dy=fabsf(stIn[k].y+7-i.y);if(dy<best-3){best=dy;row=(int)k;}}   // the line it stands in, then the place by x
   if(row<0)continue;const float ry=stIn[row].y;at=row;for(size_t k=0;k<stIn.size();k++)if(fabsf(stIn[k].y-ry)<9){if(stIn[k].x<i.x)at=k+1;}TalkL l=stIn[row];l.x=i.x-5;l.x1=i.x+5;l.y=ry;l.ch=1;stIn.insert(stIn.begin()+at,l);(void)h;}}
 std::vector<TalkLine> R;for(auto& a:stIn){TalkLine* q=nullptr;for(auto& z:R)if(fabsf(z.y-a.y)<9)q=&z;if(!q){R.push_back({a.x,a.y,a.c,"",a.x});q=&R.back();}else if(a.x-q->end>2.2f&&!q->s.empty()&&q->s.back()!=' '&&a.ch!=' ')q->s+=' ';if(a.ch==1&&!q->s.empty()&&q->s.back()!=' ')q->s+=' ';q->s+=(char)a.ch;if(a.ch==1)q->s+=' ';q->end=a.x1;}
 stIn.clear();std::stable_sort(R.begin(),R.end(),[](const TalkLine& a,const TalkLine& b){return a.y<b.y;});std::string t;for(auto& l:R){std::string w=tkTrim(l.s);if(!w.empty())t+=(t.empty()?"":" ")+w;}
 if(t.empty()){stIc.clear();return;}if(stT0==0)stT0=clk();Pen p(d);if(!p.ok)return;d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);
 const float t0=(float)(clk()-stT0),mid=p.cw()/2,slide=std::clamp((1.1f-rawV[7])/.3f,0.f,1.f);auto step=[&](float a,float n){float t=std::clamp((t0-a)/n,0.f,1.f);return 1-(1-t)*(1-t)*(1-t);};TalkPen q{p,d,1};
 float px=t.size()>44?40.f:62.f;auto T=tkEven(t,px,p.cw()*.72f);float w=0;for(auto& l:T)w=std::max(w,tkWide(l,px));const float a=step(0,.4f)*slide,h=T.size()*px*1.16f,top=138;float y=top+px*.55f;
 {const float A[4]={.01f,.012f,.02f,.62f*a},B[4]={mid,top+h/2+8,w*.62f+170,h/2+96};oPC(d,0,A,1);oPC(d,1,B,1);oSPS(d,psGlow);p.quad(mid-B[2],B[1]-B[3],mid+B[2],B[1]+B[3],mid-B[2],B[1]-B[3],mid+B[2],B[1]+B[3]);}
 std::sort(stIc.begin(),stIc.end(),[](const StIcon& a,const StIcon& b){return fabsf(a.y-b.y)>7?a.y<b.y:a.x<b.x;});stTo.clear();
 for(auto& l:T){const float lw=tkWide(l,px),yy=y+10*(1-a);{float x=mid-lw/2;for(char c:l){const float s=tkWide(std::string(1,c),px);if(c==1&&stTo.size()<stIc.size()){StIcon i=stIc[stTo.size()];i.X=(x+s/2)/p.cw()*2-1;i.Y=1-yy/450;i.r=px*.56f;i.a=a;stTo.push_back(i);}x+=s;}}q.al=a;q.text(l,mid-lw/2+1.5f,yy+2,px,0x05060a);q.text(l,mid-lw/2,yy,px,0xffffff);y+=px*1.16f;}
 y+=-px*1.16f+px*.5f+26;const float g=step(.12f,.5f),hw=std::clamp(w*.42f,150.f,420.f)*g;const float A[4]={.88f,.11f,.15f,g*slide},B[4]={mid,hw,y,2.2f};oPC(d,0,A,1);oPC(d,1,B,1);oSPS(d,psRule);if(hw>1)p.quad(mid-hw,y-4,mid+hw,y+4,mid-hw,y-4,mid+hw,y+4);
 stIc.clear();
}
// the pieces of the band: known by their own sizes, whatever place and scale the script gives them
static bool stripPiece(UINT nv,UINT pc_){auto is=[&](int i,float v){return fabsf(rawV[i]-v)<.0012f;};if(rawV[0]>-.15f||rawV[7]<-.1f||!(is(22,.07758f)||(nv==16&&is(22,.07911f))))return false;
 switch(nv*100+pc_){case 1620:case 707:case 402:return is(20,2.2145f);case 1726:return is(20,1.218f);case 706:case 1219:return is(20,.5911f);case 604:return is(20,.5911f)||is(20,.5059f);case 806:return is(20,.515f);}return false;}
// true = a piece of the game's window, not drawn
static bool talkDraw(Dev d,UINT nv,UINT pc_){
#ifndef PLAY_BUILD
 if(nv==16&&pc_==20){static float w=0;if(fabsf(w-rawV[7])+fabsf(rawV[0]+.5859f)>.004f||fabsf(w-rawV[7])>.004f){w=rawV[7];char l[120];sprintf(l,"bar: f%d c0 %.4f %.4f c1 %.4f sc %.4f %.4f",frameNo,rawV[0],rawV[3],rawV[7],rawV[20],rawV[22]);logLine(l);}}
#endif
if(!on||busy||!uiQuad()||!tkFont())return false;auto is=[&](int i,float v,float e){return fabsf(rawV[i]-v)<e;};if(!build(d)||!psPill)return false;
 if(is(0,-.5859f,.01f)){static const BYTE K[8][2]={{17,28},{7,6},{6,5},{7,7},{6,4},{12,19},{8,7},{16,20}};bool ok=nv==4&&pc_==2&&is(20,.118f,.001f)&&is(22,.03551f,.0006f);if(!ok&&(is(22,.2168f,.0012f)||(nv==16&&is(22,.2189f,.0006f))))for(auto& k:K)ok|=k[0]==nv&&k[1]==pc_;if(ok&&rawV[7]>.45f&&rawV[7]<.54f){missionShow(d);return true;}if(ok&&rawV[7]<-.2f){talkShow(d);return true;}}
 if(stripPiece(nv,pc_)){stripShow(d);return true;}
 if(msAt==frameNo&&rawV[7]>0&&rawV[7]<.8f)return true;
 return talking()&&rawV[7]<-.2f&&rawV[7]>-.88f;}
