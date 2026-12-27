// Real models of the game (same mesh, two costume textures) and its real city, drawn with WebGL2
const GL=(()=>{
const cv=document.getElementById('gl'),g=cv.getContext('webgl2',{antialias:true,alpha:false});if(!g)return null;
const buf=s=>Uint8Array.from(atob(s),c=>c.charCodeAt(0)).buffer;
const sh=(v,f)=>{const p=g.createProgram();for(const[t,s]of[[g.VERTEX_SHADER,v],[g.FRAGMENT_SHADER,f]]){const o=g.createShader(t);g.shaderSource(o,'#version 300 es\nprecision highp float;\n'+s);g.compileShader(o);if(!g.getShaderParameter(o,g.COMPILE_STATUS))throw Error(g.getShaderInfoLog(o));g.attachShader(p,o)}g.linkProgram(p);if(!g.getProgramParameter(p,g.LINK_STATUS))throw Error(g.getProgramInfoLog(p));const u={};return{p,u:n=>u[n]??(u[n]=g.getUniformLocation(p,n))}};
const HV=`layout(location=0)in vec3 P;layout(location=1)in vec3 N;layout(location=2)in vec3 T;layout(location=3)in vec3 B;layout(location=4)in vec2 U;
uniform mat4 vp;uniform vec3 at;uniform float yaw,mir,flip,time;out vec3 w,n,t,b;out vec2 uv;
vec3 r(vec3 a){a.x*=mir;float c=cos(yaw),s=sin(yaw);return vec3(a.x*c+a.z*s,a.y,a.z*c-a.x*s);}
void main(){vec3 p=P;float br=sin(time*1.5)*.5+.5;                         // quiet breathing: chest and shoulders only
 float ch=smoothstep(1.05,1.4,p.y)*(1.-smoothstep(1.62,1.8,p.y));p+=N*vec3(1,.4,1)*ch*br*.011;p.y+=smoothstep(1.,1.5,p.y)*br*.007;p.x+=sin(time*.6)*.006*p.y;
 w=r(p)+at;n=r(N);t=r(T);b=r(B);uv=U;w.y*=flip;n.y*=flip;t.y*=flip;b.y*=flip;gl_Position=vp*vec4(w,1);}`;
const HF=`in vec3 w,n,t,b;in vec2 uv;uniform sampler2D dT,nT,sT;uniform vec3 eye,ac,keyD;uniform float dim,flip,black,ref;out vec4 o;
float box(vec3 r,vec3 d,float a,float e){return smoothstep(a,e,dot(r,d));}
void main(){vec3 a=texture(dT,uv).rgb;a*=a;if(black>.5)a=mix(vec3(dot(a,vec3(.3,.5,.2))),a,.35)*mix(.3,1.,smoothstep(.25,.6,min(a.r,a.g)));vec3 q=texture(nT,uv).rgb;vec2 m=q.xy*2.-1.;float z=sqrt(max(0.,1.-dot(m,m)));
 vec3 N=normalize(normalize(t)*m.x+normalize(b)*m.y+normalize(n)*z);vec3 E=normalize(eye-w);vec3 s=texture(sT,uv).rgb;s*=s;if(black>.5)s=mix(vec3(dot(s,vec3(.34))),s,.3);
 vec3 R=reflect(-E,N);vec3 side=normalize(cross(vec3(0,1,0),keyD));vec3 bk=normalize(-keyD+vec3(0,.35,0));
 float k=max(0.,dot(N,keyD)*.85+.15);vec3 c=a*(vec3(1.,.95,.88)*k*k*3.1+vec3(.22,.27,.38)*(.55+.45*N.y)+vec3(.35,.42,.6)*max(0.,dot(N,-side))*.7);
 float f=pow(1.-max(0.,dot(N,E)),4.);
 vec3 L=vec3(1.,.96,.9)*(pow(max(0.,dot(R,keyD)),9.)*1.3+box(R,normalize(keyD+side*.8+vec3(0,.5,0)),.86,.97)*1.6)+vec3(.55,.68,1.)*box(R,normalize(-side+keyD*.35+vec3(0,.2,0)),.8,.97)*1.1+vec3(.06,.07,.1)*(R.y*.5+.5);
 c+=L*s*(black>.5?1.05:2.3);c+=L*f*.35;
 float rim=pow(1.-max(0.,dot(N,E)),2.6);c+=ac*rim*(max(0.,dot(N,normalize(side+bk)))*1.5+max(0.,dot(N,normalize(bk-side)))*.9)*(black>.5?.6:1.);
 c*=mix(vec3(1),vec3(.55,.62,.95),1.-min(1.,dim*1.4))*dim;c*=.55+.45*smoothstep(0.,1.1,abs(w.y));
 if(flip<0.)c*=ref*exp(w.y*2.1);
 c=c*(2.51*c+.03)/(c*(2.43*c+.59)+.14);o=vec4(pow(max(c,0.),vec3(1./2.2)),1);}`;
const QV=`out vec2 q;void main(){q=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);gl_Position=vec4(q,1,1);}`;
const BF=`in vec2 q;uniform mat4 iv;uniform vec3 eye,ac,p0,p1,foc;uniform float lit,time;out vec4 o;
float hs(vec2 p){return fract(sin(dot(p,vec2(12.98,78.23)))*43758.5);}
void main(){vec4 a=iv*vec4(q,1,1);vec3 d=normalize(a.xyz/a.w-eye);vec3 c=vec3(.0065,.0075,.012);
 vec3 h=normalize(foc+vec3(0,.5,0)-eye);float g=max(0.,dot(d,h));c+=ac*pow(g,22.)*.17*lit+ac*pow(g,5.)*.022*lit;
 if(d.y<-.001){float t=-eye.y/d.y;vec3 p=eye+d*t;float r=length(p.xz-foc.xz);float pool=exp(-r*r*.5);vec3 fl=vec3(.012,.014,.02)+vec3(.09,.095,.11)*pool*lit+ac*pool*.05*lit;
  float s0=exp(-dot(p.xz-p0.xz,p.xz-p0.xz)*5.),s1=exp(-dot(p.xz-p1.xz,p.xz-p1.xz)*5.);fl*=1.-.8*max(s0,s1);
  float ring=smoothstep(.014,.0,abs(r-1.02))*.35+smoothstep(.007,.0,abs(r-1.1))*.18;fl+=ac*ring*lit;
  c=mix(c,fl,exp(-t*.085));}
 c+=(hs(gl_FragCoord.xy+time)-.5)*.004;o=vec4(pow(max(c,0.),vec3(1./2.2)),1);}`;
const CV=`layout(location=0)in vec4 P;uniform mat4 vp;out vec3 w;void main(){w=P.xyz*.25;gl_Position=vp*vec4(w,1);}`;
const CF=`in vec3 w;uniform vec3 eye,ac,me;uniform float time,far;out vec4 o;
void main(){vec3 n=normalize(cross(dFdx(w),dFdy(w)));if(dot(n,eye-w)<0.)n=-n;float h=clamp((w.y+15.)/210.,0.,1.);
 vec3 c=mix(vec3(.014,.028,.055),vec3(.10,.20,.36),pow(h,.75));c*=.42+.62*max(0.,n.y)+.45*max(0.,dot(n,normalize(vec3(.6,.2,.75))));
 if(w.y<-9.)c=vec3(.03,.06,.11);
 float r=length(w.xz-me.xz),pu=fract(time*.33)*260.;c+=ac*smoothstep(16.,0.,abs(r-pu))*(1.-pu/260.)*.55+ac*exp(-r*r*.0009)*.16;
 float d=length(eye-w);c=mix(vec3(.0065,.0075,.012),c,exp(-pow(d/far,2.)));o=vec4(pow(c,vec3(1./2.2)),1);}`;
const DV=`uniform mat4 vp;uniform float time,px;uniform vec3 foc;out float a;float h(float n){return fract(sin(n*91.7)*4375.5);}
void main(){float i=float(gl_VertexID);vec3 p=vec3(h(i)*6.-3.,mod(h(i+7.)*2.6+time*.03*(h(i+3.)+.3),2.6),h(i+11.)*6.-3.);p.x+=sin(time*.2+i)*.12;gl_Position=vp*vec4(p,1);gl_PointSize=px*(1.+h(i+5.)*2.)*1.6/gl_Position.w;a=(.1+.35*h(i+2.))*smoothstep(0.,.3,p.y)*smoothstep(2.6,2.,p.y);}`;
const DF=`in float a;uniform vec3 ac;out vec4 o;void main(){float r=length(gl_PointCoord-.5);o=vec4(mix(vec3(1),ac,.35)*a*smoothstep(.5,.05,r),1);}`;
// symbiote mass: one field says when each point gets swallowed, so it really grows with the scale
const GF=`in vec2 q;uniform sampler2D F;uniform float amt,time;uniform vec3 ac;out vec4 o;
float f(vec2 p){return texture(F,vec2(p.x,1.-p.y)).r;}
void main(){vec2 p=q*.5+.5;p+=vec2(sin(p.y*9.+time*.55)+sin(p.y*21.-time*.8)*.4,(cos(p.x*13.+time*.45)+sin(p.x*27.+time*.7)*.4)*1.6)*.0028;
 float G=amt*(1.+.018*sin(time*.9)),h=G-f(p);vec2 e=vec2(1./800.,1./450.)*1.1;vec2 g=vec2(f(p+vec2(e.x,0))-f(p-vec2(e.x,0)),f(p+vec2(0,e.y))-f(p-vec2(0,e.y)));
 float a=smoothstep(0.,max(.012,fwidth(h)*1.2),h);vec3 n=normalize(vec3(g*4.2/sqrt(max(h,0.)+.02),1.));
 float s1=pow(max(0.,dot(n,normalize(vec3(-.45,.75,.62)))),26.),s2=pow(max(0.,dot(n,normalize(vec3(.8,-.15,.5)))),12.),rim=pow(1.-n.z,1.6);
 vec3 c=vec3(.012,.012,.02)+vec3(.62,.66,.82)*s1*.75+ac*s2*.34+ac*rim*.10;
 float shd=smoothstep(-.34,0.,h)*.55*min(1.,amt*3.);float A=max(a,shd);o=vec4(c*a,A)*smoothstep(0.,.05,amt);}`;
const H=sh(HV,HF),GQ=sh(QV,GF),Q=sh(QV,BF),C=sh(CV,CF),D=sh(DV,DF);
const vao=(v,i,fn)=>{const a=g.createVertexArray();g.bindVertexArray(a);g.bindBuffer(g.ARRAY_BUFFER,g.createBuffer());g.bufferData(g.ARRAY_BUFFER,buf(v),g.STATIC_DRAW);g.bindBuffer(g.ELEMENT_ARRAY_BUFFER,g.createBuffer());const d=buf(i);g.bufferData(g.ELEMENT_ARRAY_BUFFER,d,g.STATIC_DRAW);fn();return[a,d.byteLength]};
const hero=vao(HERO.v,HERO.i,()=>[3,3,3,3,2].reduce((o,n,k)=>{g.enableVertexAttribArray(k);g.vertexAttribPointer(k,n,g.FLOAT,false,56,o);return o+n*4},0));
const city=vao(CITY.v,CITY.i,()=>{g.enableVertexAttribArray(0);g.vertexAttribPointer(0,4,g.SHORT,false,8,0)});const empty=g.createVertexArray();
const ani=g.getExtension('EXT_texture_filter_anisotropic');
const tex=u=>{const t=g.createTexture(),i=new Image;g.bindTexture(g.TEXTURE_2D,t);g.texImage2D(g.TEXTURE_2D,0,g.RGBA,1,1,0,g.RGBA,g.UNSIGNED_BYTE,new Uint8Array([10,10,12,255]));i.onload=()=>{g.bindTexture(g.TEXTURE_2D,t);g.pixelStorei(g.UNPACK_COLORSPACE_CONVERSION_WEBGL,0);g.texImage2D(g.TEXTURE_2D,0,g.RGBA,g.RGBA,g.UNSIGNED_BYTE,i);g.generateMipmap(g.TEXTURE_2D);g.texParameteri(g.TEXTURE_2D,g.TEXTURE_MIN_FILTER,g.LINEAR_MIPMAP_LINEAR);if(ani)g.texParameterf(g.TEXTURE_2D,ani.TEXTURE_MAX_ANISOTROPY_EXT,8)};i.src=u;return t};
const TX=HERO.t.map(m=>m.map(s=>s.map(tex)));
const gooT=g.createTexture();g.bindTexture(g.TEXTURE_2D,gooT);g.texImage2D(g.TEXTURE_2D,0,g.R16F,800,450,0,g.RED,g.HALF_FLOAT,new Uint16Array(buf(GOO)));for(const[k,v]of[[g.TEXTURE_MIN_FILTER,g.LINEAR],[g.TEXTURE_MAG_FILTER,g.LINEAR],[g.TEXTURE_WRAP_S,g.CLAMP_TO_EDGE],[g.TEXTURE_WRAP_T,g.CLAMP_TO_EDGE]])g.texParameteri(g.TEXTURE_2D,k,v);
let goo=0;function gooDraw(t){if(goo<.004)return;g.disable(g.DEPTH_TEST);g.enable(g.BLEND);g.blendFunc(g.ONE,g.ONE_MINUS_SRC_ALPHA);g.useProgram(GQ.p);g.bindVertexArray(empty);g.activeTexture(g.TEXTURE0);g.bindTexture(g.TEXTURE_2D,gooT);g.uniform1i(GQ.u('F'),0);g.uniform1f(GQ.u('amt'),goo);g.uniform1f(GQ.u('time'),t);g.uniform3fv(GQ.u('ac'),[.45,.36,1]);g.drawArrays(g.TRIANGLES,0,3);g.disable(g.BLEND)}
const mul=(a,b)=>{const o=new Float32Array(16);for(let c=0;c<4;c++)for(let r=0;r<4;r++)for(let k=0;k<4;k++)o[c*4+r]+=a[k*4+r]*b[c*4+k];return o};
const sub=(a,b)=>a.map((x,i)=>x-b[i]),nrm=a=>{const l=Math.hypot(...a);return a.map(x=>x/l)},crs=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]],dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
function view(eye,to,fov,ox,oy,n,f){const z=nrm(sub(eye,to)),x=nrm(crs([0,1,0],z)),y=crs(z,x),t=1/Math.tan(fov/2),as=cv.width/cv.height;
 const V=new Float32Array([x[0],y[0],z[0],0,x[1],y[1],z[1],0,x[2],y[2],z[2],0,-dot(x,eye),-dot(y,eye),-dot(z,eye),1]),P=new Float32Array([t/as,0,0,0,0,t,0,0,-ox,-oy,(f+n)/(n-f),-1,0,0,2*f*n/(n-f),0]);
 // inverse of projection*view, for the backdrop rays
 const iP=new Float32Array([as/t,0,0,0,0,1/t,0,0,0,0,0,(n-f)/(2*f*n),as/t*ox,oy/t,-1,(f+n)/(2*f*n)]),iV=new Float32Array([x[0],x[1],x[2],0,y[0],y[1],y[2],0,z[0],z[1],z[2],0,...eye,1]);iP[12]=as/t*ox*-1;iP[13]=-oy/t;return{vp:mul(P,V),iv:mul(iV,iP),eye}}
// red stands at one side and black at the other, turned half a circle: yin and yang
const ST=[{at:[-.3,0,.42],yaw:-.27,mir:1},{at:[.3,0,-.42],yaw:Math.PI+.27,mir:-1}];
const S={mode:'city',suit:0,ac:[1,.08,.1],drag:0,az:0,mx:0,my:0,cam:{az:.7,el:.78,d:760,x:-2290,z:-312},t:{d:760,x:-2290,z:-312,el:.78},shot:'skills'};
let from=null,k=1,cur=null,last=0,yawA=.3;
const shots={skills0:{az:0,el:.02,d:1.92,to:[-.3,1.605,.42],ox:.62,oy:0,dim:[1,.13]},skills1:{az:Math.PI,el:.02,d:1.92,to:[.3,1.605,-.42],ox:.62,oy:0,dim:[.13,1]},
 status:{az:1.42,el:.05,d:5.3,to:[0,1.2,0],ox:.42,oy:0,dim:[1,1]},far:{az:.9,el:.1,d:9,to:[0,1,0],ox:.5,oy:0,dim:[0,0]}};
const mix=(a,b,t)=>a+(b-a)*t,E=t=>t<.5?16*t**5:1-(-2*t+2)**5/2;
function target(){return shots[S.shot=='skills'?'skills'+S.suit:S.shot]}
function go(shot,suit){const a=target();if(shot)S.shot=shot;if(suit!=null)S.suit=suit;const b=target();if(a!==b||!cur){from=cur?{...cur}:{...shots.far,az:b.az+.9};let d=(b.az-from.az)%(2*Math.PI);if(d>Math.PI+.01)d-=2*Math.PI;if(d<-Math.PI-.01)d+=2*Math.PI;from.az=b.az-d;k=0;S.drag=0}}
function heroes(t,dt){const b=target();k=Math.min(1,k+dt/1.05);const e=E(k),f=from||b;const L=q=>mix(f[q],b[q],e);cur={az:L('az'),el:L('el'),d:L('d')+Math.sin(Math.PI*e)*.9,ox:L('ox'),oy:L('oy'),to:f.to.map((x,i)=>mix(x,b.to[i],e)),dim:f.dim.map((x,i)=>mix(x,b.dim[i],e))};if(k==1)cur.d=b.d;
 let dm=cur.dim;if(S.shot=='status')dm=[mix(.16,1,S.good),mix(1,.16,S.good)].map((x,i)=>mix(f.dim[i],x,e));cur.dim=dm;
 S.drag*=S.held?1:Math.exp(-dt*1.6);const az=cur.az+Math.sin(t*.23)*.045+S.mx*.05,el=cur.el+Math.sin(t*.17)*.008-S.my*.02,ce=Math.cos(el),to=cur.to,eye=[to[0]+Math.sin(az)*ce*cur.d,to[1]+Math.sin(el)*cur.d,to[2]+Math.cos(az)*ce*cur.d];
 const c=view(eye,to,.62,cur.ox,cur.oy,.1,60),fo=[to[0],0,to[2]];
 g.disable(g.DEPTH_TEST);g.disable(g.BLEND);g.useProgram(Q.p);g.bindVertexArray(empty);g.uniformMatrix4fv(Q.u('iv'),false,c.iv);g.uniform3fv(Q.u('eye'),eye);g.uniform3fv(Q.u('ac'),S.ac);g.uniform3fv(Q.u('foc'),fo);g.uniform3fv(Q.u('p0'),ST[0].at);g.uniform3fv(Q.u('p1'),ST[1].at);g.uniform1f(Q.u('lit'),Math.min(1,dm[0]+dm[1]));g.uniform1f(Q.u('time'),t%10);g.drawArrays(g.TRIANGLES,0,3);gooDraw(t);
 g.enable(g.DEPTH_TEST);g.useProgram(H.p);g.bindVertexArray(hero[0]);g.uniformMatrix4fv(H.u('vp'),false,c.vp);g.uniform3fv(H.u('eye'),eye);g.uniform3fv(H.u('ac'),S.ac);
 const fw=nrm([Math.sin(az),0,Math.cos(az)]),rt=[fw[2],0,-fw[0]],kd=nrm([fw[0]*.75-rt[0]*.6,.62,fw[2]*.75-rt[2]*.6]);g.uniform3fv(H.u('keyD'),kd);['dT','nT','sT'].forEach((n,i)=>g.uniform1i(H.u(n),i));
 for(const flip of[-1,1]){if(flip>0)g.clear(g.DEPTH_BUFFER_BIT);g.uniform1f(H.u('flip'),flip);g.uniform1f(H.u('ref'),.33);
  ST.forEach((s,i)=>{g.uniform3fv(H.u('at'),s.at);g.uniform1f(H.u('yaw'),s.yaw+(i==S.suit||S.shot=='status'?S.drag:0));g.uniform1f(H.u('mir'),s.mir);g.uniform1f(H.u('dim'),dm[i]);g.uniform1f(H.u('black'),i);g.uniform1f(H.u('time'),t+i*1.9);
   for(const[o,n,m]of HERO.g){TX[m][i].forEach((x,j)=>{g.activeTexture(g.TEXTURE0+j);g.bindTexture(g.TEXTURE_2D,x)});g.drawElements(g.TRIANGLES,n,g.UNSIGNED_SHORT,o*2)}})}
 g.enable(g.BLEND);g.blendFunc(g.ONE,g.ONE);g.depthMask(false);g.useProgram(D.p);g.bindVertexArray(empty);g.uniformMatrix4fv(D.u('vp'),false,c.vp);g.uniform1f(D.u('time'),t);g.uniform1f(D.u('px'),cv.height/260);g.uniform3fv(D.u('ac'),S.ac);g.drawArrays(g.POINTS,0,150);g.depthMask(true);g.disable(g.BLEND)}
const ME=[-2286,2,-312];let pin=null;
function cityDraw(t,dt){const c=S.cam,T=S.t,e=1-Math.exp(-dt*7);c.d+=(T.d-c.d)*e;c.x+=(T.x-c.x)*e;c.z+=(T.z-c.z)*e;c.el+=(T.el-c.el)*e;if(!S.held)c.az+=dt*.012;
 const ce=Math.cos(c.el),eye=[c.x+Math.sin(c.az)*ce*c.d,Math.sin(c.el)*c.d,c.z+Math.cos(c.az)*ce*c.d],v=view(eye,[c.x,20,c.z],.75,.3,0,5,14000);
 g.enable(g.DEPTH_TEST);g.clearColor(.1,.108,.135,1);g.clearColor(.099,.106,.131,1);g.clear(g.COLOR_BUFFER_BIT|g.DEPTH_BUFFER_BIT);g.useProgram(C.p);g.bindVertexArray(city[0]);g.uniformMatrix4fv(C.u('vp'),false,v.vp);g.uniform3fv(C.u('eye'),eye);g.uniform3fv(C.u('ac'),S.ac);g.uniform3fv(C.u('me'),ME);g.uniform1f(C.u('time'),t);g.uniform1f(C.u('far'),c.d*2.6+500);g.drawElements(g.TRIANGLES,city[1]/4,g.UNSIGNED_INT,0);gooDraw(t);
 const p=[ME[0],45,ME[2],1],m=v.vp,q=[0,1,3].map(r=>m[r]*p[0]+m[4+r]*p[1]+m[8+r]*p[2]+m[12+r]);pin=q[2]>0?[(q[0]/q[2]*.5+.5)*1600,(.5-q[1]/q[2]*.5)*900]:null;S.at=(x,y,z)=>{const q=[0,1,3].map(r=>m[r]*x+m[4+r]*y+m[8+r]*z+m[12+r]);return q[2]>0?[(q[0]/q[2]*.5+.5)*1600,(.5-q[1]/q[2]*.5)*900]:null}}
function frame(ms){const t=ms/1000,dt=Math.min(.05,t-last||.016);last=t;const r=cv.getBoundingClientRect(),d=Math.min(2,devicePixelRatio||1),W=Math.max(2,Math.round(r.width*d)),Hh=Math.max(2,Math.round(r.height*d));if(cv.width!=W||cv.height!=Hh){cv.width=W;cv.height=Hh}
 g.viewport(0,0,W,Hh);S.ac=S.ac.map((x,i)=>x+(S.acT[i]-x)*(1-Math.exp(-dt*5)));goo+=((S.goo||0)-goo)*(1-Math.exp(-dt*3.2));if(S.mode=='city')cityDraw(t,dt);else if(S.mode=='off'){g.clearColor(.0392,.047,.0706,1);g.clear(g.COLOR_BUFFER_BIT|g.DEPTH_BUFFER_BIT);gooDraw(t)}else if(S.mode=='hero'){g.clear(g.DEPTH_BUFFER_BIT);heroes(t,dt)}S.after&&S.after(pin,t);S.stop||requestAnimationFrame(frame)}
S.acT=[1,.08,.1];S.good=.5;requestAnimationFrame(frame);return{S,go,frame,me:ME,skip(){k=1}}})();
