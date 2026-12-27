// the marks on the map of the pause: X.marks = [[picture, x, z], ...] from the game; 40 = the mission, it pulses and stays at the edge when it is out of sight
if(window.X){const X=window.X;const st=document.createElement('style');st.textContent=`#gp{position:absolute;inset:0;pointer-events:none}#gp div{position:absolute;left:0;top:0;width:0;height:0}#gp img{position:absolute;width:34px;height:34px;left:-17px;top:-17px}
#gp .m img{width:56px;height:56px;left:-28px;top:-28px}#gp .m::before{content:"";position:absolute;left:-19px;top:-19px;width:38px;height:38px;border:3px solid #fff;border-radius:7px;animation:gp 1.7s cubic-bezier(.23,1,.32,1) infinite}
@keyframes gp{from{transform:rotate(45deg) scale(1);opacity:.9}to{transform:rotate(45deg) scale(2.3);opacity:0}}#gp span{position:absolute;left:-60px;width:120px;top:30px;text-align:center;font-size:20px;font-weight:600;color:#fff;text-shadow:0 1px 6px #05060c,0 0 2px #05060c}
@media(prefers-reduced-motion:reduce){#gp .m::before{animation:none;opacity:.5}}`;document.head.append(st);
const p=document.getElementById('pin'),box=document.createElement('div');box.id='gp';p.before(box);let key='',P=[];
const dist=m=>{const d=Math.hypot(m[1]-X.x,m[2]-X.z);return d<1000?Math.round(d)+' м':(d/1000).toFixed(1).replace('.',',')+' км'};
const was=A.after;A.after=(q,t)=>{was&&was(q,t);const on=pg=='map'&&A.at&&X.marks;box.hidden=!on;if(!on)return;const k=JSON.stringify([X.marks,X.x|0,X.z|0]);
 if(k!=key){key=k;box.replaceChildren();P=X.marks.map(m=>{const e=document.createElement('div'),i=document.createElement('img');i.src='marks/'+m[0]+'.webp';i.alt=m[0]==40?'Задание':'Событие';e.append(i);if(m[0]==40){e.className='m';const s=document.createElement('span');s.textContent=dist(m);e.append(s)}box.append(e);return{e,m}}).sort((a,b)=>(a.m[0]==40)-(b.m[0]==40));P.forEach(o=>box.append(o.e))}
 for(const{e,m}of P){let s=A.at(m[1],24,m[2]);const main=m[0]==40;
  if(main){if(!s)s=[800,870];const cx=800,cy=500,dx=s[0]-cx,dy=s[1]-cy,f=Math.min(1,730/Math.max(1,Math.abs(dx)),(dy<0?310:330)/Math.max(1,Math.abs(dy)));s=[cx+dx*f,cy+dy*f]}
  const v=s&&s[0]>30&&s[0]<1570&&s[1]>150&&s[1]<880;e.hidden=!v;e.style.display=v?'':'none';if(v)e.style.transform=`translate(${s[0].toFixed(1)}px,${s[1].toFixed(1)}px)`}};
// the map opens on the way to the mission: both ends are in sight
window.pinsView=()=>{const m=(X.marks||[]).find(m=>m[0]==40);if(!m){A.t.x=X.x;A.t.z=X.z;return}const d=Math.hypot(m[1]-X.x,m[2]-X.z);if(d>2600){A.t.x=X.x;A.t.z=X.z;return}A.t.x=(X.x+m[1])/2;A.t.z=(X.z+m[2])/2;A.t.d=Math.max(760,Math.min(3600,d*1.75))}}
