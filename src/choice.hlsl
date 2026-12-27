sampler2D s0:register(s0);sampler2D s1:register(s1);sampler2D s2:register(s2);
float4 c0_:register(c0);float4 c1_:register(c1);float4 c2_:register(c2);float4 c3_:register(c3);float4 E0:register(c6);float4 E1:register(c7);float4 R0:register(c4);float4 HP:register(c5);
#define T c0_.x
#define TT c0_.y
#define AR c0_.z
#define side c0_.w
#define op c1_.x
#define seam c1_.y
#define wv c1_.z
#define dim c1_.w
#define tint c2_.x
#define suck c2_.y
#define gr c2_.z
#define lm c2_.w
#define pk c3_.x
#define soak c3_.y
#define full c3_.z
#define e0 E0
#define e1 E1
static const float2 C=float2(.495,.47);
float gmod(float a,float b){return a-b*floor(a/b);}
float hsh(float2 p){p=frac(p*float2(123.34,456.21));p+=dot(p,p+45.32);return frac(p.x*p.y);}
float hn(float2 p){p-=289*floor((p+.5)/289);float a=(34*p.x+1)*p.x;a-=289*floor((a+.5)/289);a+=p.y;a=(34*a+1)*a;a-=289*floor((a+.5)/289);return (a+.5)/289;}   // whole numbers only: neighbours agree to the last bit
float n(float2 p){float2 i=floor(p);i=floor(i+.5);float2 f=p-i;f=f*f*(3.-2.*f);return lerp(lerp(hn(i),hn(i+float2(1,0)),f.x),lerp(hn(i+float2(0,1)),hn(i+1.),f.x),f.y);}
float fb(float2 p){return n(p)*.55+n(p*2.1+7.)*.28+n(p*4.3+3.)*.17;}
float lum(float3 c){return dot(c,float3(.3,.59,.11));}
float strand(float d,float w){return 1.-smoothstep(w*.5,w*1.6,abs(d));}
// wet black: height -> normal -> highlight
float3 goo(float2 q,float e){float2 w=q*5.+float2(0.,TT*.25);float a=fb(w+fb(w*1.3+TT*.2)*1.6),x=fb(w+float2(.05,0.)+fb((w+float2(.05,0.))*1.3+TT*.2)*1.6),y=fb(w+float2(0.,.05)+fb((w+float2(0.,.05))*1.3+TT*.2)*1.6);
 float3 N=normalize(float3((a-x)*9.+e,(a-y)*9.,1.));float sp=pow(max(dot(N,normalize(float3(-.45,-.6,.66))),0.),26.),rm=pow(1.-N.z,2.);
 return float3(.012,.011,.02)+float3(.62,.62,.8)*sp*1.25+float3(.30,.27,.46)*pow(max(dot(N,normalize(float3(.5,.45,.74))),0.),9.)*.55+float3(.17,.13,.36)*rm*1.1;}
// small tendrils of the chosen black plate: s runs along the edge, dep goes away from it; thick wet root, thin living tip
float sm2(float a,float b){float k=.006,q=max(k-abs(a-b),0.)/k;return max(a,b)+q*q*k*.25;}
float limbs(float s,float dep,float N,float sd,float span,float len,float z,float face){float m=-.02;
 if(dep<-.008||dep>len*1.3)return m;
 for(int j=0;j<10;j++){float k=float(j);if(k>=N)break;float a=hsh(float2(k+3.,sd)),b=hsh(float2(k+11.,sd+1.));float root=((k+.5+(a-.5)*.7)/N-.5)*2.*span;
  float L=len*(.32+.9*b*b)*z*(.95+.05*sin(TT*1.5+k*2.))*(1.-face*exp(-pow((root+.062)/.05,2.)))+.0005,D=max(dep,0.),g=smoothstep(0.,.05,D);
  float x=s-root-g*(.017*sin(D*40.+TT*1.25+k*2.1+sd)+.007*sin(D*88.-TT*1.9+k*4.3));
  float w=(.0024+.0032*a)*pow(clamp(1.-D/L,0.,1.),.65)*step(D,L)+.0095*exp(-D/.0060)*z;
  float v1=dep<0.?.0035*z-length(float2(max(abs(x)-w,0.),dep)):D>L?-length(float2(x,D-L))*.85:(w-abs(x))*.85;m=sm2(m,v1);}
 return m;}
float feel(float2 P,float2 B,float d,float z){
 if(d<.0005)return -.02;float2 q=abs(P)-B;                                                                 // climb out from behind the plate
 return q.x>q.y?limbs(P.y,q.x,5.,P.x<0.?2.:7.,B.y-.008,.062,z,0.):limbs(P.x,q.y,10.,P.y<0.?1.:5.,B.x-.012,P.y<0.?.068:.034,z,0.);}
// the light of the red side on the edge of the screen
float3 rims(float3 c,float2 v){float zr=e0.z*(1.-smoothstep(0.,.25,wv)),zb=e1.z;
 if(zr>.002){float x=v.x*AR,cr=pow(abs(v.y-.5)*2.,2.2),pl=.92+.08*sin(T*2.2);c+=float3(1.,.10,.11)*(exp(-x*11.)*(.10+.30*cr)+exp(-length(float2(x,min(v.y,1.-v.y)))*6.)*.24)*(.8+.4*n(float2(v.y*4.,T*.5)))*pl*zr;}
 if(zb>.002&&v.x>.5)c*=1.-.35*zb*exp(-(1.-v.x)*AR*6.);
 return c;}
// a portrait: place, half size; e = alpha, light, chosen. fr: 1 contour, 2 the hero rises above the plate, 3 low and wide
void card(inout float3 c,inout float K,float2 v,float4 r,float3 e,float i){float2 P=(v-r.xy)*float2(AR,1.),B=r.zw*float2(AR,1.);
 float R=.018,ov=0.;float2 a=abs(P)-B+R;float d=length(max(a,0.))+min(max(a.x,a.y),0.)-R,aa=.0009;
 float3 tc=i<.5?float3(1.,.17,.20):float3(.86,.84,1.);float in1=1.-smoothstep(-aa,aa,d);
 {float q=1.-.42*e.x*exp(-max(d,0.)*24.)*(1.-in1);c*=q;K*=q;}
 float Z1=e.z*e.x,pl=.93+.07*sin(T*2.6);
 if(i<.5&&Z1>.002){float dx=abs(P.x)-B.x,yy=(P.y+B.y*.35)/B.y,gl=0.;
  {float an=atan2(P.y+B.y*.2,abs(P.x)-B.x*.5);gl=exp(-max(d,0.)*24.)*smoothstep(.55,1.05,abs(P.x)/B.x)*(.30+.55*n(float2(an*9.+(P.x<0.?20.:0.),T*.8)))*exp(-yy*yy*.55);}
  c+=float3(1.,.13,.13)*gl*Z1*pl*(1.-in1);}
 float2 t=float2(P.x/(2.*B.x)+.5,(P.y+B.y+ov*2.*B.y)/(2.*B.y*(1.+ov)));float4 H=((float4)(0.));
 H=tex2Dlod(s0,float4(clamp(t.x,.002,.998),t.y,0.,max(0.,log2(HP.x))));float3 L=H.rgb;
 if(i<.5){float rd=clamp((L.r-L.b)*1.6,0.,1.);L*=1.-rd*float3(.06,.42,.30);L=pow(L,((float3)(1.1)));}
 float2 g=P/B;float b=clamp(1.-length(float2(g.x*.55+(i<.5?-.05:.05),g.y*.5+.15)),0.,1.);
 float3 lo=i<.5?float3(.10,.008,.016):float3(.028,.027,.045),hi=i<.5?float3(.40,.025,.045):float3(.17,.155,.25);float3 bg=lerp(lo,hi,b);
 if(i<.5){float2 w=P-float2(B.x*.30,-B.y*.45);float rr=length(w),an=atan2(w.y,w.x),se=6.28318/16.,a2=an+.16*sin(an*2.+1.),aa2=gmod(a2+se*.5,se)-se*.5,q=abs(aa2)/se*2.;
  float th=strand(aa2*rr,.0008),sg=(1.-pow(1.-q,2.2))*.11*rr,wd2=.026+rr*.05;float rg=strand(gmod(rr+sg+wd2*.5-.002*sin(T*.7),wd2)-wd2*.5,.0008);
  bg+=float3(.62,.10,.11)*max(th,rg)*(.34+.30*e.z)*smoothstep(.02,.07,rr);}
 else{float2 w0=P*8.5+float2(3.,1.);float tt=T*.045;float2 wa=float2(fb(w0+tt),fb(w0+float2(5.2,1.3)-tt));float ee1=.05,h0=n(w0*1.5+wa*2.4),hx=n((w0+float2(ee1,0.))*1.5+wa*2.4),hy=n((w0+float2(0.,ee1))*1.5+wa*2.4);
  float3 N1=normalize(float3((h0-hx)*9.,(h0-hy)*9.,1.));float s1=pow(max(dot(N1,normalize(float3(-.4,-.6,.7))),0.),6.),s2=pow(1.-N1.z,1.2);bg=bg*(.30+.45*h0)+float3(.085,.075,.15)*smoothstep(.38,.72,h0)+float3(.20,.18,.30)*s1*1.05+float3(.13,.10,.28)*s2*1.1;}
 float al=.96;{float q_=in1*e.x*al;c=lerp(c,bg*e.y,q_);K*=1.-q_;}
 float off=-.0008,wd=.0012;
 float ln=1.-smoothstep(wd,wd+aa*1.3,abs(d-off));float3 lc=lerp(((float3)(.95)),tc,e.z);{float q_=ln*e.x*lerp(.22,1.,e.z);c=lerp(c,lc,q_);K*=1.-q_;}
 float hm=in1;float dn=1.-.5*pow(smoothstep(.62,1.,t.y),1.5);
 float av=H.a*hm*e.x;c=c*(1.-av)+L*dn*e.y*hm*e.x;K*=1.-av;
 {float y=P.y-B.y-.020,w=B.x*lerp(.42,.96,e.z);{float q_=(1.-smoothstep(.0016,.0028,abs(y)))*(1.-smoothstep(w*.35,w,abs(P.x)))*e.x;c=lerp(c,i<.5?float3(.91,.12,.17):float3(.93,.92,1.),q_);K*=1.-q_;}}
 if(i>.5&&Z1>.002){float m=feel(P,B,d,Z1);if(m>-.008){float ee=.0009;float2 gd=(float2(feel(P+float2(ee,0.),B,d,Z1),feel(P+float2(0.,ee),B,d,Z1))-m)/ee;
  {float q=1.-.45*smoothstep(-.008,0.,m)*e.x;c*=q;K*=q;}float rim=1.-smoothstep(0.,.0065,m);float3 N=normalize(float3(-gd*rim*1.3,.6));
  float sp=pow(max(dot(N,normalize(float3(-.45,-.6,.66))),0.),12.),bk=pow(max(dot(N,normalize(float3(.7,.5,.5))),0.),5.);
  {float q_=smoothstep(-.0004,.0008,m)*e.x;c=lerp(c,float3(.014,.013,.022)+float3(.85,.85,1.)*sp*.95+float3(.30,.24,.58)*bk*.8,q_);K*=1.-q_;}}}}

static float PL=0,PE=9;
float arms(float a,float r,float N,float sd,float g){float rb=PE<8.?PE+(r-PE)*lerp(.24,1.,smoothstep(.12,.6,g)):r,bend=1.1*sin(rb*4.2+sd+TT*1.1)*smoothstep(0.,.35,rb)+.45*sin(rb*9.5-TT*2.2+sd*3.)*smoothstep(0.,.25,rb);
 float x=(a/6.28318+.5)*N+bend+sd,i=gmod(floor(x),N),q=abs(frac(x)-.5);
 float s1=hsh(float2(i,sd+2.)),tip=lerp(1.02+.2*s1,-.02-.05*s1,clamp(g*(1.25+.5*hsh(float2(i,sd+5.)))-.12*s1,0.,1.));float b1=hsh(float2(i,sd+7.));tip=min(tip,PE+.03-PL*(.45+.50*b1));float w=.010+.105*smoothstep(tip,tip+1.,r)+.55*pow(smoothstep(.5,1.,g),1.6)*(.35+r);w=min(w,(r-tip)*.16+.004)*lerp(.80,1.,smoothstep(.30,.75,g));if(r<tip)w=.0032-(tip-r)*1.1;
 return w-q*6.28318/N*max(r,.02);}
float smx(float a,float b){float k=.035,q=max(k-abs(a-b),0.)/k;return max(a,b)+q*q*k*.25;}
float creep(float2 p,float g){float r=length(p*float2(1.,.86)),a=atan2(p.y,p.x);float2 dr=normalize(p+1e-5),hf=float2((dr.x>0.?1.-C.x:C.x)*AR,dr.y>0.?1.-C.y:C.y);dr*=min(hf.x/max(abs(dr.x),1e-4),hf.y/max(abs(dr.y),1e-4));PE=length(dr*float2(1.,.86));float m=smx(arms(a,r,7.,1.,g),smx(arms(a,r,11.,4.3,g*.95),arms(a,r,17.,8.1,g*.88)));
 return m+(n(p*22.+TT)-.5)*.007;}

float3 grade(float3 r,float s,float k){float3 b=r;float3 R=lerp(r,lerp((float3)lum(r),r,1.12)*float3(1.1,.89,.87)+float3(.03,0,.004),k);
 float3 K=lerp(b,lerp((float3)lum(b),b,.55)*float3(.62,.62,.80)*.80,k);return lerp(R,K,s);}
float3 pic(float2 u,float z){float4 q=float4(u,0,0);return z>.5?tex2Dlod(s1,q).rgb:tex2Dlod(s0,q).rgb;}
// the two worlds, the seam between them, the ring of the red choice
float4 worldP(float2 v:TEXCOORD0):COLOR{float2 u=v,p=(u-C)*float2(AR,1);float r=length(p);
 u-=normalize(p+1e-5)/float2(AR,1)*-.03*suck*smoothstep(0,.15,r)*exp(-r*2.2);
 float yy=v.y*3,edge=C.x+seam*.05+(fb(float2(yy*1.3,T*.35))-.5)*.05+(n(float2(yy*5,T*.6))-.5)*.008;
 float ed=v.x-lerp(1.12,edge,op);float s=op>0?step(0,ed):0;float f=1,ring=0,z=0,k=max(op,tint);float2 du=0;
 float red=step(side,.5)*step(1e-5,wv);
 if(tint>.5&&op<=0)s=side;
 if(red>.5){f=r-(wv*(1.42+max(0,AR-1.7778)*.6)-.12);ring=exp(-f*f/.007225);float amp=.085*(1-smoothstep(.55,1.1,wv)*.6);float2 dir=normalize(p+1e-5)/float2(AR,1);
  du=dir*ring*sign(f)*-amp*min(1,abs(f)/.085*2);float f2=f+.2;du+=dir*exp(-f2*f2/.0016)*.014;if(f<0){s=side;z=1;}}
 float3 c;float q=ring*.35;c=float3(grade(pic(u+du*(1+q),z),s,k).r,grade(pic(u+du,z),s,k).g,grade(pic(u+du*(1-q),z),s,k).b);
 c*=1-dim*.5;c*=1-op*.42*smoothstep(.12,.55,abs(v.x-C.x)*1.4)*(red>.5?step(0,f):1);
 if(op>.001&&f>0){float w=.012+.05*pow(n(float2(yy*2.4,T*.45+9)),2);float x=ed,tn=step(0,x);
  if(x<.08&&x>-.08){float in1=smoothstep(w,w*.55,x)*tn;c=lerp(c,goo(float2(v.x*AR,v.y)*1.6,(x/w-.5)*2.4),in1);c+=float3(1,.09,.1)*exp(-abs(min(x,0))*150)*(1-tn)*.95*op;c+=float3(1,.55,.5)*exp(-abs(x)*900)*op;}}
 c=rims(c,v);
 if(red>.5){float fade=1-smoothstep(.72,1,wv);float3 tc=float3(1,.08,.1);c+=tc*exp(-abs(f)*20)*.42*fade;c+=lerp(tc,1,.6)*exp(-abs(f)*200)*.6*fade;c+=tc*.10*step(f,0)*exp(f*3)*fade;}
 float vg=length((v-.5)*float2(1,.85));c*=1-(.35*k)*smoothstep(.35,.8,vg);
 return float4(c,1);}
float4 cardP(float2 v:TEXCOORD0):COLOR{float3 c=0;float K=1;card(c,K,v,R0,E0.xyz,E0.w);return float4(c,1-K);}
// the tendrils: they look in from the edge while hovering, the very same ones attack after the choice
float4 creepP(float2 v:TEXCOORD0):COLOR{float2 p=(v-C)*float2(AR,1);float sm=lerp(1,smoothstep(-.05,.55,p.x),lm),g=gr*sm;PL=pk*sm;
 float dr=n(float2(v.x*7,3+T*.25))*.26+n(float2(v.x*23,5))*.10;float out1=lerp(-.42,1.12,soak*soak*(3-2*soak)*.55+soak*.45)+dr-v.y;
 float e=.004,m;float2 gd=0;[branch]if(full>.5)m=.05;else{m=creep(p,g);[branch]if(m>-.03)gd=(float2(creep(p+float2(e,0),g),creep(p+float2(0,e),g))-m)/e;}
 if(soak>0)m=min(m,-out1*.8);float sh=.75*smoothstep(-.03,0,m);float3 t=0;float a=smoothstep(0,.0035,m);
 [branch]if(m>0){float rim=1-smoothstep(0,.03,m);float3 G=goo(p*.55+float2(0,TT*.1),0);float3 N=normalize(float3(-gd*rim*1.5,.55));
  float sp=pow(max(dot(N,normalize(float3(-.45,-.6,.66))),0),14),bk=pow(max(dot(N,normalize(float3(.7,.5,.5))),0),5);t=G+float3(.75,.75,.95)*sp*rim*.8+float3(.20,.15,.42)*bk*rim*.55;}
 return float4(t*a,1-(1-sh)*(1-a));}
// our own pointer: the game hides the system's one
float4 pointP(float2 q:TEXCOORD0):COLOR{float2 a=float2(0,0),b=float2(0,1),c=float2(.71,.71);float d0=-q.x,d1=dot(q-float2(0,0),normalize(float2(1,-1))),d2=dot(q-float2(0,.96),normalize(float2(.38,.92)));
 float d=max(max(d0,d1),d2);float w=HP.y;float o=1-smoothstep(.07,.07+w,d),i=1-smoothstep(0,w,d);return float4(lerp(float3(.03,.03,.05),(float3)1,i)*o,o)*HP.z;}
// the heroes of the plates: the mesh of the pause menu, arms crossed. A: turn, time, mirror, black  B: camera x, y, 1/tan, aspect
struct Lv{float4 p:POSITION;float3 w:TEXCOORD0;float3 n:TEXCOORD1;float3 t:TEXCOORD2;float3 b:TEXCOORD3;float2 uv:TEXCOORD4;};
float3 rot(float3 a){a.x*=c0_.z;float c=cos(c0_.x),s=sin(c0_.x);return float3(a.x*c+a.z*s,a.y,a.z*c-a.x*s);}
Lv heroV(float3 P:POSITION,float3 N:NORMAL,float3 T0:TEXCOORD0,float3 Q:TEXCOORD1,float2 U:TEXCOORD2){Lv o;float3 p=P;float tm=c0_.y,br=sin(tm*1.5)*.5+.5;
 float ch=smoothstep(1.05,1.4,p.y)*(1-smoothstep(1.62,1.8,p.y));p+=N*float3(1,.4,1)*ch*br*.011;p.y+=smoothstep(1.,1.5,p.y)*br*.007;p.x+=sin(tm*.6)*.006*p.y;
 o.w=rot(p);o.n=rot(N);o.t=rot(T0);o.b=rot(Q);o.uv=U;float w=4-o.w.z;o.p=float4((o.w.x-c1_.x)*c1_.z/c1_.w,(o.w.y-c1_.y)*c1_.z,(w-1)*1.05,w);return o;}
float bx(float3 r,float3 d,float a,float e){return smoothstep(a,e,dot(r,d));}
float4 heroP(float3 w:TEXCOORD0,float3 nn:TEXCOORD1,float3 t:TEXCOORD2,float3 b:TEXCOORD3,float2 uv:TEXCOORD4):COLOR{float k1=c0_.w;float3 a=tex2D(s0,uv).rgb;a*=a;a=lerp(a,lerp(dot(a,float3(.3,.5,.2)).xxx,a,.35)*lerp(.3,1,smoothstep(.25,.6,min(a.r,a.g))),k1);
 float2 m=tex2D(s1,uv).xy*2-1;float z=sqrt(max(0,1-dot(m,m)));float3 N=normalize(normalize(t)*m.x+normalize(b)*m.y+normalize(nn)*z),E=normalize(float3(c1_.x,c1_.y,4)-w);
 float3 s=tex2D(s2,uv).rgb;s*=s;s=lerp(s,lerp(dot(s,float3(.34,.34,.34)).xxx,s,.3),k1);
 float3 key=normalize(float3(k1>.5?.62:-.62,.6,.75)),R=reflect(-E,N),sd=normalize(cross(float3(0,1,0),key)),bk=normalize(-key+float3(0,.35,0));
 float k=max(0,dot(N,key)*.85+.15),nv=saturate(1-max(0,dot(N,E)));float3 c=a*(float3(1,.95,.88)*k*k*3.1+float3(.22,.27,.38)*(.55+.45*N.y)+float3(.35,.42,.6)*max(0,dot(N,-sd))*.7);
 float3 H=float3(1,.96,.9)*(pow(max(0,dot(R,key)),9)*1.3+bx(R,normalize(key+sd*.8+float3(0,.5,0)),.86,.97)*1.6)+float3(.55,.68,1)*bx(R,normalize(-sd+key*.35+float3(0,.2,0)),.8,.97)*1.1+float3(.06,.07,.1)*(R.y*.5+.5);
 c+=H*s*lerp(2.3,1.05,k1)+H*pow(nv,4)*.35;c+=lerp(float3(1,.08,.1),float3(.5,.38,1),k1)*pow(nv,2.6)*(max(0,dot(N,normalize(sd+bk)))*1.5+max(0,dot(N,normalize(bk-sd)))*.9)*lerp(1,.6,k1);
 c*=.55+.45*smoothstep(0,1.1,abs(w.y));c=c*(2.51*c+.03)/(c*(2.43*c+.59)+.14);return float4(pow(max(c,0),1/2.2),1);}
