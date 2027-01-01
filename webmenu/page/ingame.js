// ingame.js : the menu inside the game (webmenu.dll). Real data comes from the game, every action goes back to it. In a plain browser this file does nothing.
if(window.classicUI||(window.chrome&&chrome.webview)){
const tell=s=>(window.classicUI||chrome.webview).postMessage(s),val={},X={combo:0,comboName:'',spiders:0,next:0,x:-2286,z:-312};window.X=X;let byPad=false,trig=[0,0],lastSuit=-1,opened=false;
// the scale only shows what the player did
{const m=id('mor');m.onpointerdown=null;m.style.cursor='default';m.style.pointerEvents='none'}
const O=(n,v,m,k,h,rs)=>({n,v,m,k:[].concat(k),h,rs}),Sw=(n,k,h,rs)=>({n,sw:1,k:[].concat(k),h,rs}),Nm=(n,k,hi,h,rs)=>({n,hi,k:[].concat(k),h,rs}),ix=a=>a.map((_,i)=>i),P1=(n,v,k,h,rs)=>O(n,v,ix(v),k,h,rs);
const Q0=()=>SET.flatMap(c=>c[1]);
function resList(v){if(v.res){const o=Q0().find(o=>o.k&&o.k[0]=='awl:VideoW');o.m=v.res;o.v=v.res.map(x=>(x/1e4|0)+' × '+x%1e4)}}
const SET=[['Экран',[P1('Язык',['Русский','English'],'Language','Язык игры, меню и подписей. Озвучка остаётся прежней.'),P1('Режим экрана',['Полный экран','Без рамки','Окно'],'Display','',1),O('Разрешение',['1280 × 720','1600 × 900','1920 × 1080','2560 × 1440'],[12800720,16000900,19201080,25601440],'awl:VideoW','Ниже разрешение, меньше работы видеокарте.',1),P1('Лимит кадров',['Нет','30','60','75','90','120','144','165','200','240'],'LimitIndex','Чем ниже лимит, тем меньше греется видеокарта.'),P1('Верт. синхронизация',['Как в игре','Выключена','Включена'],'SyncIndex','Убирает разрывы картинки, но добавляет задержку.',1),P1('Очередь кадров',['Авто','1 кадр','2 кадра','3 кадра'],'Latency','Меньше кадров в очереди: быстрее отклик, но возможны рывки.',1),P1('Запуск игры',['Главное меню','Сразу в игру','Ролики, потом игра'],'AutoStart','«Сразу в игру» загружает автосохранение без главного меню.',1),P1('Рендер',['Direct3D 9','Vulkan'],'Vulkan','Vulkan быстрее.',1),Sw('Счётчик кадров','Stats','Показывает кадры в углу экрана.')]],
['Графика',[P1('Качество',['Низкое','Среднее','Высокое','Своё'],'preset','Одним махом меняет тени, дальность, людей и машины. Ниже качество, больше кадров.'),P1('Текстуры',['Обычные','Чётче','Максимум'],'DetailIndex','Насколько резкими выглядят стены, дороги и костюмы.',1),P1('Чёткость вдали',['Как в игре','2x','4x','8x','16x'],'AFIndex','Дорога и стены остаются чёткими под острым углом.',1),P1('Дальность предметов',['Ближе','Средне','Далеко'],'ObjectRange','Башни, вывески и мелочь на крышах. «Ближе» прибавит кадров.'),Nm('Блеск костюмов','SuitGloss',200,'Блики и цветная обводка на красном и чёрном костюме.'),Nm('Стилизация','Stylize',150,'Мягкие ступени света и тонкая тушь, как в комиксе. 0 — обычная картинка.'),Nm('Затенение углов','CornerShade',150,'Мягкая тень в углах и под предметами.'),Nm('Резкость','Sharpness',100,'Подчёркивает мелкие детали.'),Sw('Сглаживание','Smoothing','Убирает лесенки на краях.'),Sw('Комнаты в окнах','Rooms','За стеклом видны настоящие комнаты.'),P1('Дальние тени',['Мало','Средне','Все'],'ShadowQuality','Тени мелких предметов вдали. «Мало» прибавит кадров.'),Sw('Тени','awl:VideoShadows','Тени домов, машин и людей.',1)]],
['Город',[Nm('Людей на улицах','CrowdDensity',120,'Сколько прохожих вокруг. Обычно 60 %.'),Nm('Машин','TrafficDensity',120,'Насколько плотное движение. Обычно 13 %.'),O('Толпа видна до',['200 м','300 м','450 м'],[200,300,450],['CrowdRange','CrowdRangeHigh'],'Как далеко видно людей.'),O('Машины видны до',['500 м','1000 м','1500 м'],[500,1000,1500],['TrafficRange','CarDraw'],'Как далеко видно машины.'),P1('Время суток',['Как в игре','Меняется','День','Закат','Ночь'],'CityTime','Можно остановить любимое время. Полные сутки длятся 72 минуты.'),P1('Погода',['Меняется','Ясно','Лёгкие облака','Облачно','Пасмурно','Дымка','Утренний туман','Густой туман','Морось','Дождь','Ливень','Гроза','Шторм','После дождя'],'Weather','Можно оставить одну погоду.'),P1('Смена погоды',['Редко','Обычно','Часто'],'WeatherSpeed','Как часто погода меняется сама.')]],
['Геймпад',[Nm('Вибрация','Rumble',100,'Сила вибрации.'),Sw('Упругие курки','TriggerFx','Курки DualSense сопротивляются при полёте.'),Sw('Курки чувствуют полёт','TriggerMotion','Курок тяжелее на скорости.'),Sw('Подсветка','Lightbar','Цвет DualSense следует за игрой.'),Sw('DualSense напрямую','DualSense','Полная поддержка геймпада PS5 без сторонних программ.',1)]],
['Управление',[Nm('Скорость мыши','awl:MouseSens',100,'Скорость поворота камеры. Изменится после перезапуска игры.'),...KEYSET[0][1]]],
['Бой',[...KEYSET[1][1],{n:'Сбросить раскладку',rst:1,k:[''],h:'Все клавиши и кнопки мыши станут такими, как были сначала.'}]],
['Звук',[Nm('Музыка','vol:0',100,'Громкость музыки. Запоминается вместе с сохранением.'),Nm('Звуки','vol:1',100,'Удары, паутина, город. Запоминается вместе с сохранением.'),Nm('Голоса','vol:2',100,'Речь героев. Запоминается вместе с сохранением.')]],
['Эффекты',[Nm('Размытие вдали','txt:sm3air.txt:3:1',200,'Дальние дома мягко уходят из фокуса.'),Nm('Дымка','txt:sm3air.txt:3:0',200,'Воздух между домами.'),Nm('Облачка на улицах','txt:sm3air.txt:3:2',200,'Пар и лёгкая дымка у земли.'),Nm('Размытие движения','MotionBlur',200,'Смаз при быстром полёте.'),Nm('Полёт из Spider-Man 3','txt:swingfeel.txt:1:0',100,'0 % возвращает родной полёт.'),{n:'Анимации из Spider-Man 3',sw:100,k:['txt:sm3anim.txt:1:0'],h:'Движения героя в полёте и на бегу.'},Sw('Компас','Compass','Тонкая полоса вверху: стороны света, где задание и сколько до него.'),Sw('Контуры врагов','outline','Обводка врагов в драке.'),Sw('Частицы','awl:VideoParticles','Искры, дым и осколки.',1),Sw('Спецэффекты игры','awl:VideoPostProcFx','Свечение и обработка кадра.',1)]]];
D.length=0;SET.forEach(c=>D.push([c[0],c[1].map(o=>[o.n,0,0,o.h+(o.rs?'<br><br>Изменится после перезапуска игры.':'')])]));cat=1;
let wt={};const put=(o,v)=>{if(o.k[0]=='Language')L10N.set(v);o.k.forEach(k=>{val[k]=v;clearTimeout(wt[k]);wt[k]=setTimeout(()=>tell('set '+k+' '+v),60)})};
ctl=(i,j)=>{const o=SET[i][1][j],c=$('span','ctl'),v=()=>val[o.k[0]]??0;
 if(o.kb||o.rst){const b=o.kb?keyCtl(o,val,tell):keyReset(val,tell);c.append(b);c.hit=()=>b.onclick();c.step=()=>{}}
 else if(o.v){c.classList.add('pick');const near=()=>o.m.reduce((b,x,q)=>Math.abs(x-v())<Math.abs(o.m[b]-v())?q:b,0),b=$('b',0,o.v[near()]);const st=d=>{const q=(near()+d+o.v.length)%o.v.length;put(o,o.m[q]);b.textContent=o.v[q]};for(const[d,g]of[[-1,'‹'],[1,'›']]){const x=$('button',0,g);x.ariaLabel=o.n+(d<0?': назад':': вперёд');x.onclick=()=>st(d);c.append(x);if(d<0)c.append(b)}c.step=st;c.hit=()=>st(1)}
 else if(o.sw){const b=$('button','sw');b.role='switch';b.ariaLabel=o.n;b.ariaChecked=v()>0;b.onclick=()=>{put(o,v()>0?0:o.sw);b.ariaChecked=v()>0};c.append(b);c.step=c.hit=b.onclick}
 else{const n=$('span','num',v()+' %'),x=$('input');x.type='range';x.max=o.hi;x.value=v();x.ariaLabel=o.n;x.oninput=()=>{put(o,+x.value);n.textContent=x.value+' %'};c.append(x,n);c.step=d=>{x.value=Math.max(0,Math.min(o.hi,+x.value+d*5));x.oninput()}}
 return c};
const open1=new Set();state=u=>own.has(u[0])?'own':open1.has(u[0])?'av':'';
buy=()=>{const u=by[sel];if(state(u)!='av'||xp<u[6])return;buy.id=sel;tell('buy '+sel)};
setSuit=(f=>i=>{f(i);marks()})(setSuit);
// the game keeps its texts in capitals
const NAMES='Гарлем|Люк|Кейдж|Манхэттен|Нью-Йорк|Кингпин|Фиск|Венум|Мэри|Джейн|Росомах|Электро|Рино|Стервятник|Вдов|Щит|Лунн|Тинкерер|Симбиот|Старк|Оскорп|Рыцар';
const nice=t=>(t||'').split('|').map(l=>{l=l.trim();if(l!=l.toUpperCase())return l;l=l.toLowerCase().replace(/[а-яёa-z]/,c=>c.toUpperCase());return l.replace(new RegExp('(^|[^а-яё])('+NAMES.toLowerCase()+')','g'),(m,a,b)=>a+b[0].toUpperCase()+b.slice(1))}).filter(Boolean).join('<br>');
// ---------- pages that differ from the mock-up
const me=d=>look(X.x,X.z,d,.95);
P.map=()=>{W.append(at($('div',0,X.mission?`<h1>${nice(X.mission)}</h1><p class="dim" style="font-size:22px;line-height:1.4;margin-top:14px">${nice(X.goal)}</p>`:`<h1>Нью-Йорк</h1><p class="dim" style="font-size:22px;line-height:1.4;margin-top:14px">Игра на паузе.</p>`),60,180,560));
 W.append(menu([['Продолжить игру'],['Показать меня на карте'],['Весь город']],0,i=>i==0?tell('resume'):i==1?me(760):look(-300,700,6200,1.2),67,400,330))};
let sv=[],svOk=1,svMsg='';const gsub=()=>pg=='game'&&P.game.p,backHint=()=>{const e=id('ht').lastElementChild;if(e&&e.lastChild)e.lastChild.textContent=window.L10N&&L10N.on?'Back':'Назад'};
P.game=()=>{P.game.p='';W.append(menu([['Продолжить'],['Сохранить игру'],['Загрузить игру'],['Громкость'],['Яркость и камера'],['Выйти в Windows']],0,i=>i==0?tell('resume'):i==1||i==2?slots(i==1):i==3?(cat=D.findIndex(d=>d[0]=='Звук'),go('set')):i==4?tell('options'):ask(),67,170,360));W.append(at($('div',0,'<h2>Автосохранение включено</h2><p class="dim" style="margin-top:10px;line-height:1.4">Игра сама сохраняется после заданий.<br>Что открывать при запуске, выбирается в настройках.</p>'),480,176,600))};
const when=s=>{const d=new Date(s.t),en=window.L10N&&L10N.on;return d.toLocaleDateString(en?'en':'ru',{day:'numeric',month:'long'})+', '+d.getHours()+':'+String(d.getMinutes()).padStart(2,'0')};
// the slots: the first one is the autosave, only the game writes there
function slots(save){W.innerHTML='';P.game.p=save?'save':'load';tell('saves');slotsDraw();cur=0}
function slotsDraw(){const save=P.game.p=='save';W.innerHTML='';W.append(at($('div',0,`<h1>${save?'Сохранить игру':'Загрузить игру'}</h1>`),60,160,800));const l=save?[1,2,3]:sv.map(s=>s.i),f=i=>sv.find(s=>s.i==i);
 if(save&&!svOk)W.append(at($('p','dim','Во время задания сохранить игру нельзя.'),60,240,800));else if(!save&&!l.length)W.append(at($('p','dim','Сохранений пока нет.'),60,240,800));
 const it=(save&&!svOk?[]:l.map(i=>[i?'Слот '+(i+1):'Автосохранение',f(i)?when(f(i)):'Пусто'])).concat([['Назад']]);
 W.append(menu(it,0,k=>{if(k==it.length-1)return draw();const i=l[k];if(save&&!f(i))return doSave(i);sure(save,i,f(i))},67,save&&!svOk?300:250,560));if(svMsg){W.append(at($('p',0,svMsg),67,250+it.length*50+24,700));svMsg=''}marks();backHint()}
function doSave(i){tell('save '+i)}
function sure(save,i,s){W.innerHTML='';P.game.p='sure';W.append(at($('div',0,`<h1>${save?'Записать поверх?':'Загрузить сохранение?'}</h1><p class="dim" style="font-size:20px;margin-top:12px">${when(s)}</p><p class="dim" style="font-size:20px;margin-top:8px">${save?'Старое сохранение в этом слоте сотрётся.':'Всё, что было после последнего сохранения, пропадёт.'}</p>`),60,180,900));cur=0;W.append(menu([['Отмена'],[save?'Записать':'Загрузить']],0,k=>k?(save?doSave(i):tell('load '+i)):slots(save),67,360,330));P.game.b=save;marks();backHint()}
function ask(){W.innerHTML='';W.append(at($('div',0,'<h1>Выйти в Windows?</h1><p class="dim" style="font-size:20px;margin-top:12px">Всё, что было после последнего сохранения, пропадёт.</p>'),60,180,800));W.append(menu([['Остаться'],['Выйти']],0,i=>i?tell('quit'):draw(),67,330,330));marks()}
P.status=(f=>()=>{f();const r=W.querySelectorAll('.st');const s=(e,b,t)=>{e.querySelector('b').textContent=b;if(t!=null)e.lastElementChild.textContent=t};s(r[0],X.combo,X.comboName||'ударов подряд');s(r[1],X.spiders,X.next>0?`До следующего уровня ещё ${X.next}. Они ускоряют полёт и увеличивают здоровье и особую шкалу.`:'Собраны все уровни.')})(P.status);
// the game has its own switch for auto upgrades, it is not ours
P.skills=(f=>()=>{f();W.querySelectorAll('.ctl').forEach(e=>e.remove())})(P.skills);
// ---------- pad and keys: one cursor
let row=0;const btn=()=>[...W.querySelectorAll('.mn button')],rows=()=>[...W.querySelectorAll('.row')];
function marks(){if(pg=='set'){const r=rows();row=Math.min(row,r.length-1);r[row]&&r[row].onmouseenter()}}
let cur=0;function mv(d){const b=btn();if(!b.length)return;cur=(cur+d+b.length)%b.length;b[cur].onmouseenter()}
const branch=d=>{const n=BR[suit].length,i=(br[suit]+d+n)%n;const z=zone;W.querySelectorAll('.mn button')[i].onclick();setZone(z)},tab=d=>go(PG[(PG.findIndex(p=>p[0]==pg)+d+PG.length)%PG.length][0]);
let key=k=>{if(keyWait)return keyStop(0);const v={up:[0,-1],down:[0,1],left:[-1,0],right:[1,0]}[k];
 if(k=='back'&&gsub())return gsub()=='sure'?slots(P.game.b):draw();if(k=='back')return W.querySelector('h1')&&W.querySelector('h1').textContent.startsWith('Выйти')?draw():tell('resume');if(k=='prev'||k=='next')return tab(k=='next'?1:-1);
 if(pg=='skills'){if(zone)v?v[1]?branch(v[1]):v[0]>0&&setZone(0):k=='ok'&&setZone(0);else if(v)skill(v)||v[0]<0&&setZone(1);else if(k=='ok')buy();if(k=='suit')setSuit(1-suit)}
 else if(pg=='allies'){if(v&&v[1]){ally=(ally+v[1]+AL.length)%AL.length;draw(1)}}
 else if(pg=='set'){const r=rows();if(k=='l2'||k=='r2'){cat=(cat+(k=='r2'?1:-1)+D.length)%D.length;row=0;draw()}else if(v&&v[1]){row=(row+v[1]+r.length)%r.length;r[row].onmouseenter()}else{const c=r[row]&&r[row].querySelector('.ctl');if(c)v?c.step(v[0]):k=='ok'&&c.hit&&c.hit()}}
 else if(v&&v[1])mv(v[1]);else if(k=='ok'){const b=btn()[cur];b&&b.onclick()}};
function skill(v){const n=[...W.querySelectorAll('.nd')],c=n.find(x=>x.dataset.i==sel);if(!c)return;let b=null,bd=1e9;for(const x of n){const dx=x.offsetLeft-c.offsetLeft,dy=x.offsetTop-c.offsetTop,a=dx*v[0]+dy*v[1],o=Math.abs(dx*v[1])+Math.abs(dy*v[0]);if(a>4&&a+o*2<bd){bd=a+o*2;b=x}}if(b)pickN(+b.dataset.i);return b}
// left of the tree are its sections: the arrow goes there and back
let zone=0;const setZone=z=>{zone=z;document.body.classList.toggle('zc',!!z&&pg=='skills')};{const e=document.createElement('style');e.textContent='.zc .nd.sel{box-shadow:0 0 0 2px #ffffff66}.zc .nd{opacity:.62}.mn .hi{transition:top .2s cubic-bezier(.3,1,.35,1),box-shadow .15s}.zc .mn .hi{box-shadow:0 0 0 3px #0a0c12,0 0 0 6px var(--ac)}';document.head.append(e)}
onkeydown=e=>{const k={ArrowUp:'up',ArrowDown:'down',ArrowLeft:'left',ArrowRight:'right',Enter:'ok',Space:'ok',Escape:'back',KeyQ:'suit',PageUp:'prev',PageDown:'next',Tab:e.shiftKey?'prev':'next',BracketLeft:'l2',BracketRight:'r2'}[e.code];if(k){e.preventDefault();who(false);if(e.repeat&&(k=='back'||k=='ok'))return;key(k)}};
onpointermove=(f=>e=>{who(false);f(e)})(onpointermove);
const who=p=>{if(p!=byPad){byPad=p;document.body.style.cursor=p?'none':'';hints()}};
const kb=t=>`<span class="kb">${t}</span>`;
function hints(){const l=byPad?{map:[['Стик','Повернуть'],['L2 R2','Ближе и дальше']],skills:[['←','Раздел'],['□','Костюм'],['✕','Изучить']],allies:[['↑↓','Выбрать']],set:[['L2 R2','Раздел'],['←→','Изменить']],status:[['Стик','Повернуть']]}:{map:[['ЛКМ','Повернуть'],['ПКМ','Двигать'],['Колесо','Ближе и дальше']],skills:[['Q','Костюм'],['Enter','Изучить']],status:[['Мышь','Повернуть']],set:[['[ ]','Раздел'],['←→','Изменить']]};
 id('ht').innerHTML=(l[pg]||[]).concat([[byPad?'○':'Esc','В игру']]).map(a=>`<span>${kb(a[0])}${a[1]}</span>`).join('');id('ht').style.display=pg=='skills'?'none':'flex';const n=nav.querySelectorAll(':scope>.kb');n[0].textContent=byPad?'L1':'PgUp';n[1].textContent=byPad?'R1':'PgDn'}
draw=(f=>q=>{f(q);if(!q)cur=0;setZone(q?zone:0);hints();marks()})(draw);
let ax={x:0,y:0,l:0,r:0};
// sounds: the game plays its own ones, and only when something has really changed
const sig=()=>[pg,suit,sel,zone,cur,row,cat,ally,br,P.game.p,W.querySelector('h1')&&W.querySelector('h1').textContent,JSON.stringify(val)].join('|');
key=(f=>k=>{const a=sig(),bu=pg=='skills'&&!zone&&k=='ok',can=bu&&state(by[sel])=='av'&&xp>=by[sel][6];f(k);const ch=sig()!=a;if(k=='back')tell('snd back');else if(k=='prev'||k=='next')tell('snd page');else if(bu)can||tell('snd deny');else if(k=='ok')tell('snd ok');else if(ch)tell('snd '+({up:'up',down:'down',left:'left',right:'right',l2:'left',r2:'right',suit:'page'}[k]||'up'))})(key);
{let hot=null;document.addEventListener('pointerover',e=>{const b=e.target.closest&&e.target.closest('.mn button,.nd,.al,.row');if(byPad||b==hot)return;hot=b;if(b)tell('snd up')});document.addEventListener('click',e=>{const b=e.target.closest&&e.target.closest('button');if(!b||!e.isTrusted||b.classList.contains('big'))return;tell(b.closest('#nav')||b.closest('.suit')?'snd page':'snd ok')},true)}
function bits(b){who(true);[[1,'up'],[2,'down'],[4,'left'],[8,'right'],[16,'back'],[0x100,'prev'],[0x200,'next'],[0x1000,'ok'],[0x2000,'back'],[0x4000,'suit']].forEach(([m,k])=>b&m&&key(k))}
{let l=0;const loop=t=>{const dt=Math.min(.05,(t-l)/1000);l=t;const x=Math.abs(ax.x)>7000?ax.x/32767:0,y=Math.abs(ax.y)>7000?ax.y/32767:0;if(A.mode=='city'){A.cam.az-=x*dt*1.8;A.t.el=Math.min(1.45,Math.max(.25,A.t.el+y*dt));A.t.d=Math.min(7500,Math.max(220,A.t.d*Math.exp((ax.l-ax.r)/255*dt*1.6)))}else if(A.mode=='hero'&&x)A.drag+=x*dt*3;requestAnimationFrame(loop)};requestAnimationFrame(loop)}
// ---------- the game speaks
const sees=m=>{if(m.t=='state'){const was=own.size,ob=bad>=50;Object.assign(X,m);if(m.xp!=null)xp=m.xp;if(m.bad!=null)bad=m.bad;const oa=[...open1].join();if(m.av){open1.clear();m.av.forEach(i=>open1.add(i));story.clear();m.story.forEach(i=>story.add(i))}if(m.own){own.clear();m.own.forEach(i=>own.add(i))}
  if(GL&&GL.me)GL.me[0]=X.x,GL.me[2]=X.z;
  if(m.suit!=null&&m.suit!=lastSuit){lastSuit=m.suit;suit=m.suit;sel=BR[suit][br[suit]][1][0]}
  head();theme();if(opened&&pg!='game'&&(pg=='map'&&sees.m!=m.mission+m.goal||own.size!=was||oa!=[...open1].join()||ob!=(bad>=50))){sees.m=m.mission+m.goal;pgDraw(1);marks();const e=buy.id!=null&&W.querySelector(`.nd[data-i="${buy.id}"]`);if(e&&own.has(buy.id))e.classList.add('pop');buy.id=null}}
 else if(m.t=='set'){Object.assign(val,m.v);resList(m.v);if(pg=='set'&&opened)draw(1)}
 else if(m.t=='saves'){sv=m.s;if(gsub()=='save'||gsub()=='load')slotsDraw()}
 else if(m.t=='cansave'){svOk=m.v;if(gsub()=='save')slotsDraw()}
 else if(m.t=='saved'){svMsg=m.i<0?'Сохранить не вышло.':'Сохранено.';tell(m.i<0?'snd deny':'snd ok');if(pg=='game'){P.game.p='save';cur=0;slotsDraw()}}
 else if(m.t=='open'){opened=true;pg='';go('map');me(760);window.pinsView&&pinsView();A.cam.d=1500;A.cam.x=X.x;A.cam.z=X.z}
 else if(m.t=='pad')bits(m.b);
 else if(m.t=='axis'){who(true);if(pg!='map'){if(m.l>120&&trig[0]<=120)key('l2');if(m.r>120&&trig[1]<=120)key('r2')}trig=[m.l,m.r];ax=m}
 else if(m.t=='go'){if(m.suit!=null){suit=m.suit;sel=BR[suit][br[suit]][1][0]}pg='';go(m.p)}};
(window.classicUI||chrome.webview).addEventListener('message',e=>sees(e.data));
window.onerror=(m,f,l)=>{tell('error '+m+' '+l)};
draw();tell('ready')}
