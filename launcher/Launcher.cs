// Launcher of WoS City: starts the game and edits its settings. No registry, no network. Files it writes:
//  image\pc\modern.ini [Video] (our mod), sm3air.txt / swingfeel.txt / sm3anim.txt / outline_off.txt (live switches of the mod),
//  %LOCALAPPDATA%\Activision\Spider-Man Web of Shadows\Config.xml (the game: size, shadows, particles, mouse, keys).
// Options for tests: --root <game dir with image\pc> --config <Config.xml> --selftest <dir for pictures>
using System;using System.Collections.Generic;using System.Diagnostics;using System.Globalization;using System.IO;using System.Linq;using System.Reflection;using System.Runtime.InteropServices;using System.Text;using System.Windows;using System.Windows.Controls;using System.Windows.Input;using System.Windows.Markup;using System.Windows.Media;using System.Windows.Media.Animation;using System.Windows.Media.Imaging;using System.Windows.Shapes;using Path=System.IO.Path;using System.Xml;
[assembly:AssemblyTitle("Web of Shadows")][assembly:AssemblyProduct("Web of Shadows")][assembly:AssemblyVersion("1.1.1.0")]
class Opt{public string Name,Hint;public string[] Vals;public int Min,Max;public string Unit;public bool Key;public Func<int> Get;public Action<int> Put;}
static class Store{
 [DllImport("kernel32",CharSet=CharSet.Unicode)]static extern uint GetPrivateProfileInt(string s,string k,int d,string f);
 [DllImport("kernel32",CharSet=CharSet.Unicode,SetLastError=true)]static extern bool WritePrivateProfileString(string s,string k,string v,string f);
 public static string Pc,Config;
 static string Ini{get{return Path.Combine(Pc,"modern.ini");}}
 public static int I(string k,int d){return (int)GetPrivateProfileInt("Video",k,d,Ini);}
 public static void I(string k,int d,int v){if(!WritePrivateProfileString("Video",k,v.ToString(),Ini))throw new IOException("modern.ini");}
 // ---- the game's own Config.xml
 const string Def="Version 7 VideoDesiredW 0 VideoDesiredH 0 VideoVSync 0 VideoParticles 1 VideoShadows 1 VideoPostProcFx 1 MouseSens 50 ActionLeft 286 ActionRight 288 ActionForward 273 ActionBackward 287 ActionSuit 314 ActionWallCrawl 272 ActionWallSprint 274 ActionTarget 271 ActionSwing 525 ActionJump 313 ActionShoot 300 ActionAttack 524 ActionWebStrike 302 ActionUpgrades 289 ActionAllyPrev 459 ActionAllyNext 461 ActionAllySummon 464 ActionAllyDismiss 456 ActionCenterCamera 526 VideoW 2560 VideoH 1440";
 static XmlDocument Load(){var x=new XmlDocument();if(File.Exists(Config)){x.Load(Config);return x;}
  var d=Def.Split(' ');var s=new StringBuilder("<?xml version=\"1.0\" encoding=\"utf-8\"?><r>");for(int i=0;i<d.Length;i+=2)s.Append("<s id=\""+d[i]+"\">"+d[i+1]+"</s>");x.LoadXml(s+"</r>");return x;}
 static XmlElement Node(XmlDocument x,string k){return x.DocumentElement.ChildNodes.OfType<XmlElement>().FirstOrDefault(e=>e.GetAttribute("id")==k);}
 public static int X(string k){var d=Def.Split(' ');int def=int.Parse(d[Array.IndexOf(d,k)+1]);try{var n=Node(Load(),k);double v;return n!=null&&double.TryParse(n.InnerText,NumberStyles.Float,CultureInfo.InvariantCulture,out v)?(int)v:def;}catch(XmlException){return def;}}
 public static void X(params object[] kv){
  XmlDocument x=Load();for(int i=0;i<kv.Length;i+=2){var n=Node(x,(string)kv[i]);if(n==null){n=x.CreateElement("s");n.SetAttribute("id",(string)kv[i]);x.DocumentElement.AppendChild(n);}n.InnerText=kv[i+1].ToString();}
  Directory.CreateDirectory(Path.GetDirectoryName(Config));if(File.Exists(Config)&&!File.Exists(Config+".before-launcher"))File.Copy(Config,Config+".before-launcher");
  string tmp=Config+".tmp";using(var w=XmlWriter.Create(tmp,new XmlWriterSettings{Indent=true,IndentChars="\t",Encoding=new UTF8Encoding(false)}))x.Save(w);
  if(File.Exists(Config))File.Replace(tmp,Config,null);else File.Move(tmp,Config);}
 // ---- small live files of the mod: numbers in one line
 static float[] Nums(string f,params float[] d){try{var p=File.ReadAllText(Path.Combine(Pc,f)).Split(new[]{' ','\r','\n','\t'},StringSplitOptions.RemoveEmptyEntries);for(int i=0;i<p.Length&&i<d.Length;i++)float.TryParse(p[i],NumberStyles.Float,CultureInfo.InvariantCulture,out d[i]);}catch(FileNotFoundException){}return d;}
 public static int F(string f,int n,int i){return (int)Math.Round(Nums(f,Enumerable.Repeat(1f,n).ToArray())[i]*100);}
 public static void F(string f,int n,int i,int v){var a=Nums(f,Enumerable.Repeat(1f,n).ToArray());a[i]=v/100f;File.WriteAllText(Path.Combine(Pc,f),string.Join(" ",a.Select(q=>q.ToString(CultureInfo.InvariantCulture)))+"\n");}
 public static bool Flag(string f){return File.Exists(Path.Combine(Pc,f));}
 public static void Flag(string f,bool on){f=Path.Combine(Pc,f);if(on)File.WriteAllText(f,"");else File.Delete(f);}
}
class Launcher:Window{
 [DllImport("user32")]static extern uint MapVirtualKey(uint c,uint t);
 const string Exe="Spider-Man Web of Shadows.exe";
 // ---- two languages: the words here are Russian, en.txt (text/build_ui.py) has the English ones
 static readonly Dictionary<string,string> En=Words();static bool english;
 static Dictionary<string,string> Words(){var d=new Dictionary<string,string>();using(var q=new StreamReader(Assembly.GetExecutingAssembly().GetManifestResourceStream("en.txt"),Encoding.UTF8)){string l;while((l=q.ReadLine())!=null){int i=l.IndexOf('=');if(i>0)d[l.Substring(0,i)]=l.Substring(i+1);}}return d;}
 static string Tr(string t){string v;if(!english||t==null)return t;if(En.TryGetValue(t,out v))return v;return t.EndsWith(" м")?t.Substring(0,t.Length-1)+"m":t;}
 void Relang(){F<Button>("PlayBtn").Content=F<Button>("PlaySmall").Content=Tr("Играть");F<Button>("B0").Content=Tr("Настройки");F<Button>("B3").Content=Tr("Управление");F<Button>("B4").Content=Tr("Геймпад");F<Button>("UpdateBtn").Content=english?"Update":"Обновить";ShowGameFolder();
  var tabs=F<StackPanel>("Tabs").Children;for(int i=0;i<tabs.Count;i++)((Button)tabs[i]).Content=Tr(i<Cats.Length?Cats[i]:"Назад");
  System.Windows.Automation.AutomationProperties.SetName(F<Button>("Min"),Tr("Свернуть"));System.Windows.Automation.AutomationProperties.SetName(F<Button>("Close"),Tr("Закрыть"));}
 static readonly string[] Cats={"Экран","Графика","Город","Управление","Геймпад","Эффекты"};
 readonly List<Opt>[] opts=Enumerable.Range(0,6).Select(i=>new List<Opt>()).ToArray();
 Grid ui;T F<T>(string n)where T:class{return (T)ui.FindName(n);}
 int cat=-1;Button wait;Opt waitOpt;
 // ---- options
 void Pick(int c,string n,string[] v,Func<int> g,Action<int> p,string h=null){opts[c].Add(new Opt{Name=n,Vals=v,Get=g,Put=p,Hint=h});}
 void Sw(int c,string n,Func<int> g,Action<int> p,string h=null){opts[c].Add(new Opt{Name=n,Get=g,Put=p,Hint=h});}
 void Num(int c,string n,int a,int b,string u,Func<int> g,Action<int> p,string h=null){opts[c].Add(new Opt{Name=n,Min=a,Max=b,Unit=u,Get=g,Put=p,Hint=h});}
 void IniPick(int c,string n,string k,int d,string v,string h=null){Pick(c,n,v.Split('|'),()=>Store.I(k,d),x=>Store.I(k,d,x),h);}
 void IniSw(int c,string n,string k,int d,string h=null){Sw(c,n,()=>Store.I(k,d),x=>Store.I(k,d,x),h);}
 void IniNum(int c,string n,string k,int d,int a,int b,string h=null){Num(c,n,a,b,"%",()=>Store.I(k,d),x=>Store.I(k,d,x),h);}
 void CfgSw(int c,string n,string k,string h=null){Sw(c,n,()=>Store.X(k),x=>Store.X(k,x),h);}
 static int Near(int[] a,int v){int b=0;for(int i=1;i<a.Length;i++)if(Math.Abs(a[i]-v)<Math.Abs(a[b]-v))b=i;return b;}
 [DllImport("user32")]static extern IntPtr GetDC(IntPtr h);[DllImport("user32")]static extern int ReleaseDC(IntPtr h,IntPtr d);[DllImport("gdi32")]static extern int GetDeviceCaps(IntPtr d,int i);
 // the sizes that fit this screen without stretching (settings.h has the same list)
 static void Sizes(out int[] W,out int[] H){var d=GetDC(IntPtr.Zero);int w=GetDeviceCaps(d,118),h=GetDeviceCaps(d,117);ReleaseDC(IntPtr.Zero,d);if(w<1024||h<600){w=2560;h=1440;}
  int[] c={1024,768,1280,720,1280,800,1280,960,1366,768,1440,900,1600,900,1600,1200,1680,1050,1920,1080,1920,1200,2560,1080,2560,1440,2560,1600,3200,1800,3440,1440,3840,1080,3840,1600,3840,2160,5120,1440};
  var a=new List<int>();var b=new List<int>();for(int i=0;i<c.Length;i+=2)if(c[i]<w&&c[i+1]<h&&Math.Abs((double)c[i]*h/((double)c[i+1]*w)-1)<.025){a.Add(c[i]);b.Add(c[i+1]);}a.Add(w);b.Add(h);W=a.ToArray();H=b.ToArray();}
 // one switch for the heavy things (gamemenu.h has the same table)
 static readonly string[] PK="ObjectRange ShadowQuality CornerShade Rooms CrowdDensity TrafficDensity MaxPeds CrowdRange CrowdRangeHigh TrafficRange CarDraw TrafficCars".Split(' ');
 static readonly int[][] PV={new[]{0,0,0,0,35,35,50,200,200,500,500,700},new[]{1,1,100,1,60,60,100,300,300,1000,1000,1300},new[]{2,2,100,1,60,60,170,450,450,1500,1500,1900}};
 static int Preset(){for(int q=0;q<3;q++)if(PK.Select((k,i)=>Store.I(k,k=="TrafficDensity"?13:PV[2][i])==PV[q][i]).All(b=>b))return q;return 3;}
 void Build(){
  Pick(0,"Язык",new[]{"Русский","English"},()=>Store.I("Language",1),v=>{Store.I("Language",0,v);english=v==1;Relang();Show(cat);},"Язык игры, меню и подписей. Озвучка остаётся прежней");
  IniPick(0,"Режим экрана","Display",1,"Полный экран|Без рамки|Окно");
  int[] W,H;Sizes(out W,out H);
  Pick(0,"Разрешение",W.Select((w,i)=>w+" × "+H[i]).ToArray(),()=>Near(W.Select((w,i)=>w*10000+H[i]).ToArray(),Store.X("VideoW")*10000+Store.X("VideoH")),i=>Store.X("VideoW",W[i],"VideoH",H[i],"VideoDesiredW",0,"VideoDesiredH",0),"Ниже разрешение, меньше работы видеокарте");
  IniPick(0,"Запуск игры","AutoStart",0,"Главное меню|Сразу в игру|Ролики, потом игра","«Сразу в игру» загружает автосохранение без меню. Зажми Shift при запуске, чтобы меню открылось");
  IniPick(0,"Лимит кадров","LimitIndex",2,"Нет|30|60|75|90|120|144|165|200|240");
  IniPick(0,"Верт. синхронизация","SyncIndex",0,"Как в игре|Выключена|Включена");
  IniPick(0,"Очередь кадров","Latency",0,"Авто|1 кадр|2 кадра|3 кадра","Меньше кадров в очереди: быстрее отклик, но возможны рывки");
  IniPick(0,"Рендер","Vulkan",1,"Direct3D 9|Vulkan","Vulkan быстрее. Direct3D 9 пригодится, если Vulkan не запускается");
  IniSw(0,"Счётчик кадров","Stats",0);

  Pick(1,"Качество",new[]{"Низкое","Среднее","Высокое","Своё"},Preset,q=>{if(q<3)for(int i=0;i<PK.Length;i++)Store.I(PK[i],0,PV[q][i]);},"Одним махом меняет тени, дальность, людей и машины. Ниже качество, больше кадров");
  IniPick(1,"Текстуры","DetailIndex",0,"Обычные|Чётче|Максимум");
  IniPick(1,"Чёткость вдали","AFIndex",4,"Как в игре|2x|4x|8x|16x","Чёткость дорог и стен под острым углом");
  IniPick(1,"Дальность предметов","ObjectRange",2,"Ближе|Средне|Далеко","Башни, вывески и мелочь на крышах. «Ближе» прибавит кадров");
  CfgSw(1,"Тени","VideoShadows");
  IniPick(1,"Дальние тени","ShadowQuality",2,"Мало|Средне|Все","Тени мелких предметов вдали. «Мало» прибавит кадров");
  IniNum(1,"Затенение углов","CornerShade",100,0,150);
  IniNum(1,"Резкость","Sharpness",35,0,100);
  IniSw(1,"Сглаживание","Smoothing",1);
  IniSw(1,"Комнаты в окнах","Rooms",1);

  IniNum(2,"Люди","CrowdDensity",60,0,120,"Сколько людей на улицах. Обычно 60%");
  IniNum(2,"Машины","TrafficDensity",13,0,120,"Сколько машин на дорогах. Обычно 13%");
  int[] P={200,300,450},T={500,1000,1500},N={700,1300,1900};
  Pick(2,"Толпа видна до",P.Select(v=>v+" м").ToArray(),()=>Near(P,Store.I("CrowdRange",450)),i=>{Store.I("CrowdRange",0,P[i]);Store.I("CrowdRangeHigh",0,P[i]);});
  Pick(2,"Машины видны до",T.Select(v=>v+" м").ToArray(),()=>Near(T,Store.I("TrafficRange",1500)),i=>{Store.I("TrafficRange",0,T[i]);Store.I("CarDraw",0,T[i]);Store.I("TrafficCars",0,N[i]);});
  IniPick(2,"Время суток","CityTime",1,"Как в игре|Меняется|День|Закат|Ночь","«Меняется»: полные сутки за 72 минуты");
  IniPick(2,"Погода","Weather",0,"Меняется|Ясно|Лёгкие облака|Облачно|Пасмурно|Дымка|Утренний туман|Густой туман|Морось|Дождь|Ливень|Гроза|Шторм|После дождя");
  IniPick(2,"Смена погоды","WeatherSpeed",1,"Редко|Обычно|Часто");

  Num(3,"Чувствительность мыши",0,100,"",()=>Store.X("MouseSens"),v=>Store.X("MouseSens",v));
  var keys="Forward Вперёд Backward Назад Left Влево Right Вправо Jump Прыжок Swing Полёт_на_паутине Attack Удар Shoot Выстрел_паутиной WebStrike Рывок_на_паутине Target Захват_цели Suit Смена_костюма WallCrawl Ползти_по_стене WallSprint Бег_по_стене CenterCamera Камера_за_спину Upgrades Улучшения".Split(' ');
  for(int i=0;i<keys.Length;i+=2){string k="Action"+keys[i];opts[3].Add(new Opt{Name=keys[i+1].Replace('_',' '),Key=true,Get=()=>Store.X(k),Put=v=>Bind(k,v),Hint="Нажми на кнопку, потом на новую клавишу или кнопку мыши"});}

  IniNum(4,"Вибрация","Rumble",100,0,100);
  IniSw(4,"DualSense напрямую","DualSense",1,"Полная поддержка геймпада PS5 без сторонних программ");
  IniSw(4,"Упругие курки","TriggerFx",1,"Только для DualSense");
  IniSw(4,"Курки чувствуют полёт","TriggerMotion",1,"Только для DualSense: курок тяжелее на скорости");
  IniSw(4,"Подсветка геймпада","Lightbar",1,"Только для DualSense");

  Num(5,"Размытие вдали",0,200,"%",()=>Store.F("sm3air.txt",3,1),v=>Store.F("sm3air.txt",3,1,v));
  Num(5,"Дымка",0,200,"%",()=>Store.F("sm3air.txt",3,0),v=>Store.F("sm3air.txt",3,0,v));
  Num(5,"Облачка на улицах",0,200,"%",()=>Store.F("sm3air.txt",3,2),v=>Store.F("sm3air.txt",3,2,v));
  IniNum(5,"Размытие в движении","MotionBlur",100,0,200);
  Num(5,"Полёт из Spider-Man 3",0,100,"%",()=>Store.F("swingfeel.txt",1,0),v=>Store.F("swingfeel.txt",1,0,v),"0% возвращает родной полёт Web of Shadows");
  Sw(5,"Анимации из Spider-Man 3",()=>Store.F("sm3anim.txt",1,0)>0?1:0,v=>Store.F("sm3anim.txt",1,0,v*100));
  Sw(5,"Контуры врагов",()=>Store.Flag("outline_off.txt")?0:1,v=>Store.Flag("outline_off.txt",v==0));
  CfgSw(5,"Частицы","VideoParticles");
  CfgSw(5,"Спецэффекты игры","VideoPostProcFx");
 }
 static readonly string[] Acts="Left Right Forward Backward Suit WallCrawl WallSprint Target Swing Jump Shoot Attack WebStrike Upgrades AllyPrev AllyNext AllySummon AllyDismiss CenterCamera".Split(' ');
 static void Bind(string k,int v){   // a key that is taken swaps places with the old one
  int old=Store.X(k);foreach(var a in Acts)if("Action"+a!=k&&Store.X("Action"+a)==v){Store.X(k,v,"Action"+a,old);return;}Store.X(k,v);}
 // ---- key names: 256 + scan code of the key, 524.. = mouse
 static readonly Dictionary<int,string> Names=MakeNames();
 static Dictionary<int,string> MakeNames(){var d=new Dictionary<int,string>();
  Action<int,string> row=(s,t)=>{foreach(var n in t.Split(' '))d[s++]=n;};
  row(1,"Esc 1 2 3 4 5 6 7 8 9 0 - = Backspace Tab Q W E R T Y U I O P [ ] Enter Ctrl A S D F G H J K L ; ' ` Shift \\ Z X C V B N M , . / Правый_Shift Num* Alt Пробел CapsLock F1 F2 F3 F4 F5 F6 F7 F8 F9 F10 NumLock ScrollLock Num7 Num8 Num9 Num- Num4 Num5 Num6 Num+ Num1 Num2 Num3 Num0 Num.");
  d[87]="F11";d[88]="F12";d[0x9c]="Num Enter";d[0x9d]="Правый Ctrl";d[0xb5]="Num/";d[0xb8]="Правый Alt";d[0xc7]="Home";d[0xc8]="Вверх";d[0xc9]="PageUp";d[0xcb]="Влево";d[0xcd]="Вправо";d[0xcf]="End";d[0xd0]="Вниз";d[0xd1]="PageDown";d[0xd2]="Insert";d[0xd3]="Delete";
  d[268]="ЛКМ";d[269]="ПКМ";d[270]="Колесо";d[271]="Мышь 4";d[272]="Мышь 5";return d;}
 static string KeyName(int v){string s;return Names.TryGetValue(v-256,out s)?Tr(s.Replace('_',' ')):(english?"Code ":"Код ")+v;}
 static int Code(Key k){uint sc=MapVirtualKey((uint)KeyInterop.VirtualKeyFromKey(k),4);if(sc==0)return 0;int c=(int)(sc&0x7f);if((sc&0xff00)==0xe000)c|=0x80;
  if(k>=Key.Left&&k<=Key.Down||k>=Key.PageUp&&k<=Key.Home||k==Key.Insert||k==Key.Delete)c|=0x80;return Names.ContainsKey(c)?256+c:0;}
 void Captured(int code){var b=wait;var o=waitOpt;wait=null;if(code>0)Try(()=>o.Put(code));Show(cat);}
 protected override void OnPreviewKeyDown(KeyEventArgs e){
  if(wait!=null){e.Handled=true;var k=e.Key==Key.System?e.SystemKey:e.Key;if(k==Key.Escape)Captured(0);else{int c=Code(k);if(c>0)Captured(c);}return;}
  if(e.Key==Key.Escape){if(cat>=0)Home();else Leave();e.Handled=true;}base.OnPreviewKeyDown(e);}
 protected override void OnPreviewMouseDown(MouseButtonEventArgs e){
  if(wait!=null){e.Handled=true;Captured(524+(e.ChangedButton==MouseButton.Left?0:e.ChangedButton==MouseButton.Right?1:e.ChangedButton==MouseButton.Middle?2:e.ChangedButton==MouseButton.XButton1?3:4));return;}base.OnPreviewMouseDown(e);}
 // ---- pages
 void Try(Action a){try{a();}catch(Exception x){Say(Tr("Не удалось сохранить: ")+x.Message);}}
 void Say(string s){F<TextBlock>("Hint").Text=Tr(s)??"";}
 string Rest(){return Running()?"Игра запущена. Часть настроек подействует после её перезапуска":"";}
 FrameworkElement Control(Opt o){
  var st=ui.Resources;int v=o.Get();
  if(o.Vals!=null){v=Math.Max(0,Math.Min(v,o.Vals.Length-1));var t=new TextBlock{Text=Tr(o.Vals[v]),Width=136,TextAlignment=TextAlignment.Center,FontWeight=FontWeights.SemiBold,VerticalAlignment=VerticalAlignment.Center};
   Func<int,string,Button> mk=(d,s)=>{var b=new Button{Style=(Style)st["Plain"],Content=s,Width=32,Height=34,FontSize=22,HorizontalContentAlignment=HorizontalAlignment.Center};System.Windows.Automation.AutomationProperties.SetName(b,Tr(o.Name)+": "+Tr(d<0?"назад":"вперёд"));Ease.Hover(b,50);b.Click+=(q,e)=>{v=(v+d+o.Vals.Length)%o.Vals.Length;t.Text=Tr(o.Vals[v]);Slip(t,d*14);Try(()=>o.Put(v));};return b;};
   var p=new StackPanel{Orientation=Orientation.Horizontal};p.Children.Add(mk(-1,"‹"));p.Children.Add(t);p.Children.Add(mk(1,"›"));return p;}
  if(o.Key){var b=new Button{Style=(Style)st["Key"],Content=KeyName(v),MinWidth=110};Ease.Hover(b,50);b.Click+=(q,e)=>{wait=b;waitOpt=o;b.Content=Tr("Нажми…");Say("Esc отменяет");};return b;}
  if(o.Unit!=null){var t=new TextBlock{Text=v+o.Unit,Width=52,TextAlignment=TextAlignment.Right,VerticalAlignment=VerticalAlignment.Center};var s=new Slider{Style=(Style)st["Slide"],Minimum=o.Min,Maximum=o.Max,Value=v,SmallChange=1,LargeChange=5,IsSnapToTickEnabled=true,TickFrequency=1};System.Windows.Automation.AutomationProperties.SetName(s,Tr(o.Name));
   s.ValueChanged+=(q,e)=>{t.Text=(int)s.Value+o.Unit;Try(()=>o.Put((int)s.Value));};var p=new StackPanel{Orientation=Orientation.Horizontal};p.Children.Add(s);p.Children.Add(t);return p;}
  var c=new CheckBox{Style=(Style)st["Switch"],IsChecked=v!=0};System.Windows.Automation.AutomationProperties.SetName(c,Tr(o.Name));c.Click+=(q,e)=>Try(()=>o.Put(c.IsChecked==true?1:0));return c;}
 void Slip(UIElement t,double from){if(still)return;var m=new TranslateTransform(from,0);t.RenderTransform=m;m.BeginAnimation(TranslateTransform.XProperty,Ease.D(0,240));t.Opacity=.15;t.BeginAnimation(OpacityProperty,Ease.D(1,260));}
 void MakeTabs(){var tabs=F<StackPanel>("Tabs");
  for(int i=0;i<=Cats.Length;i++){int k=i;var b=new Button{Style=(Style)ui.Resources["Slant"],Content=Tr(i<Cats.Length?Cats[i]:"Назад"),Padding=new Thickness(24,0,24,0),Height=50};b.Click+=(q,e)=>{if(k<Cats.Length)Show(k);else Home();};tabs.Children.Add(b);}}
 void Show(int n){
  bool first=cat<0;int dir=first?0:Math.Sign(n-cat);cat=n;overRow=null;
  var rows=F<System.Windows.Controls.Primitives.UniformGrid>("Rows");rows.Children.Clear();int at=0;
  foreach(var o in opts[n]){var opt=o;var g=new Grid{Height=n==3?44:46,Background=Brushes.Transparent,Margin=new Thickness(0,0,40,0)};g.Children.Add(new TextBlock{Text=Tr(o.Name),VerticalAlignment=VerticalAlignment.Center});var c=Control(o);c.HorizontalAlignment=HorizontalAlignment.Right;c.VerticalAlignment=VerticalAlignment.Center;g.Children.Add(c);
   g.Children.Add(new Border{Height=1,Background=new SolidColorBrush(Color.FromArgb(38,255,255,255)),VerticalAlignment=VerticalAlignment.Bottom});
   g.MouseEnter+=(q,e)=>{overRow=g;if(wait==null)Say(opt.Hint??Rest());};g.MouseLeave+=(q,e)=>{if(overRow==g)overRow=null;if(wait==null)Say(Rest());};rows.Children.Add(g);
   if(!still){int d=(at/2)*28+(first?120:0);var m=new TranslateTransform(dir*26,dir==0?14:0);g.RenderTransform=m;g.Opacity=0;g.BeginAnimation(OpacityProperty,Ease.D(1,300,d));m.BeginAnimation(TranslateTransform.XProperty,Ease.D(0,340,d));m.BeginAnimation(TranslateTransform.YProperty,Ease.D(0,340,d));}at++;}
  Say(Rest());if(first){Swap("Home","Set");Move(176,-112);}}
 void Home(){cat=-1;wait=null;overRow=null;Say(Rest());Swap("Set","Home");Move(388,0);}
 void Swap(string from,string to){var a=(FrameworkElement)ui.FindName(from);var b=(FrameworkElement)ui.FindName(to);b.Visibility=Visibility.Visible;a.IsHitTestVisible=false;b.IsHitTestVisible=true;
  if(still){a.BeginAnimation(OpacityProperty,null);b.BeginAnimation(OpacityProperty,null);a.Opacity=0;b.Opacity=1;a.Visibility=Visibility.Collapsed;return;}
  var o=Ease.D(0,180);o.Completed+=(q,e)=>{if(!a.IsHitTestVisible)a.Visibility=Visibility.Collapsed;};a.BeginAnimation(OpacityProperty,o);b.BeginAnimation(OpacityProperty,Ease.D(1,320,60));}
 bool still;
 void Move(double h,double y){var t=F<TranslateTransform>("Faces");var b=F<Grid>("Banner");
  if(still||!SystemParameters.ClientAreaAnimation){b.BeginAnimation(HeightProperty,null);t.BeginAnimation(TranslateTransform.YProperty,null);b.Height=h;t.Y=y;return;}
  b.BeginAnimation(HeightProperty,Ease.D(h,480));t.BeginAnimation(TranslateTransform.YProperty,Ease.D(y,480));}
 // ---- motion: one clock, everything eases
 Slab lit,litGlow,tabLit,tabOver,rowLit,smallLit;readonly List<Slab> plates=new List<Slab>();Button[] homeB;FrameworkElement overRow;Button overHome;Sparks sparks;double time,mx=600,my=300,lx=600,ly=300,small;readonly Stopwatch clock=Stopwatch.StartNew();double lastT;
 static readonly Color Ink=Color.FromRgb(23,24,28);
 static void Tint(Button b,double k){var br=b.Foreground as SolidColorBrush;var c=Ease.Mix(Colors.White,Ink,k);if(br==null||br.IsFrozen){b.Foreground=new SolidColorBrush(c);return;}if(br.Color!=c)br.Color=c;}
 void MakeFx(){
  MakeTabs();Relang();homeB=new[]{F<Button>("PlayBtn"),F<Button>("B0"),F<Button>("B3"),F<Button>("B4"),F<Button>("UpdateBtn")};var hf=F<Canvas>("HomeFx");var sf=F<Canvas>("SetFx");
  foreach(var b in homeB){plates.Add(new Slab(hf,new SolidColorBrush(Color.FromArgb(34,255,255,255)),-13.45,60));var bb=b;b.MouseEnter+=(q,e)=>overHome=bb;b.MouseLeave+=(q,e)=>{if(overHome==bb)overHome=null;};b.GotKeyboardFocus+=(q,e)=>{if(e.KeyboardDevice.IsKeyDown(Key.Tab))overHome=bb;};}
  litGlow=new Slab(hf,new SolidColorBrush(Color.FromRgb(255,96,80)),-13.45,9);litGlow.R.Effect=new System.Windows.Media.Effects.BlurEffect{Radius=46,RenderingBias=System.Windows.Media.Effects.RenderingBias.Performance};
  var sheen=new LinearGradientBrush(Colors.White,Color.FromRgb(226,226,232),90);sheen.Freeze();lit=new Slab(hf,sheen,-13.45,13);
  var rowB=new LinearGradientBrush(Color.FromArgb(46,255,255,255),Color.FromArgb(10,255,255,255),0);rowB.Freeze();rowLit=new Slab(sf,rowB,0,15);
  tabOver=new Slab(sf,new SolidColorBrush(Color.FromArgb(52,255,255,255)),-13.45,15);tabLit=new Slab(sf,sheen,-13.45,12);smallLit=new Slab(sf,sheen,-13.45,14);
  Ease.Hover(F<Button>("Min"),50);Ease.Hover(F<Button>("Close"),70);F<Rectangle>("Grain").Fill=Ease.Grain();sparks=new Sparks();F<Canvas>("Air").Children.Add(sparks);
  ui.PreviewMouseMove+=(q,e)=>{var p=e.GetPosition(ui);mx=p.X;my=p.Y;};}
 static Rect Box(FrameworkElement b,Visual host){return b.TransformToAncestor((Visual)VisualTreeHelper.GetParent(host)).TransformBounds(new Rect(0,0,b.ActualWidth,b.ActualHeight));}
 void Tick(double dt){
  time+=dt;double k=1-Math.Exp(-dt*5);lx+=(mx-lx)*k;ly+=(my-ly)*k;
  var l=F<Ellipse>("Light");Canvas.SetLeft(l,lx-380);Canvas.SetTop(l,ly-380);
  double px=(lx-600)/600,py=(ly-337)/337;var bm=F<TranslateTransform>("BlackMove");var rm=F<TranslateTransform>("RedMove");bm.X=-px*9+intro*-150;bm.Y=-py*6;rm.X=-px*9+intro*150;rm.Y=-py*6;
  F<Ellipse>("EyeB").Opacity=.45+.35*Math.Sin(time*1.1);F<Ellipse>("EyeR").Opacity=.45+.35*Math.Sin(time*1.1+2.4);
  F<TranslateTransform>("Shine").X=-300+(time%7)/2.2*1100;sparks.Tick(dt);
  if(F<Grid>("Home").Visibility==Visibility.Visible){var on=overHome??homeB[0];
   for(int i=0;i<homeB.Length;i++){var r=Box(homeB[i],F<Canvas>("HomeFx"));if(r.Width<=0)return;plates[i].To(r.X,0,r.Width,92,1);plates[i].Tick(dt);
    if(homeB[i]==on){double g=overHome!=null?4:0;lit.To(r.X-g,-g,r.Width+2*g,92+2*g,1);litGlow.To(r.X-4,2,r.Width+8,96,overHome!=null?.75:.4+.12*Math.Sin(time*1.6));}}
   lit.Tick(dt);litGlow.Tick(dt);foreach(var b in homeB){var r=Box(b,F<Canvas>("HomeFx"));Tint(b,lit.Cover(r.X+r.Width*.25,r.Width*.5));}}
  if(cat>=0){var fx=F<Canvas>("SetFx");var tabs=F<StackPanel>("Tabs").Children;bool over=false;
   for(int i=0;i<tabs.Count;i++){var b=(Button)tabs[i];var r=Box(b,fx);if(r.Width<=0)return;if(i==cat)tabLit.To(r.X+3,0,r.Width-6,50,1);if(b.IsMouseOver&&i!=cat){tabOver.To(r.X+3,0,r.Width-6,50,1);over=true;}}
   if(!over)tabOver.Fade(0);tabLit.Tick(dt);tabOver.Tick(dt);foreach(Button b in tabs){var r=Box(b,fx);Tint(b,tabLit.Cover(r.X+r.Width*.25,r.Width*.5));}
   if(overRow!=null&&overRow.IsVisible&&overRow.ActualWidth>0){var r=Box(overRow,fx);rowLit.To(r.X-12,r.Y,r.Width+24,r.Height,1);}else rowLit.Fade(0);rowLit.Tick(dt);
   var ps=F<Button>("PlaySmall");var s=Box(ps,fx);small+=((ps.IsMouseOver?1:0)-small)*(1-Math.Exp(-dt*10));smallLit.To(s.X+3-3*small,0,s.Width-6+6*small,50+4*small,1);smallLit.Tick(dt);Tint(ps,1);}}
 double intro=0;
 int frames;long lastFilm;void OnFrame(object q,EventArgs e){frames++;double t=clock.Elapsed.TotalSeconds,dt=Math.Min(.05,t-lastT);if(dt<.004)return;lastT=t;if(WindowState==WindowState.Minimized)return;intro*=Math.Exp(-dt*5);Tick(dt);}
 void Intro(){intro=1;ui.Opacity=0;ui.BeginAnimation(OpacityProperty,Ease.D(1,450));var h=F<Grid>("Home");var m=new TranslateTransform(0,26);h.RenderTransform=m;m.BeginAnimation(TranslateTransform.YProperty,Ease.D(0,650,120));CompositionTarget.Rendering+=OnFrame;}
 static string FolderPref{get{return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"WoSCity","selected-game-v2.txt");}}
 static string ReadGameFolder(){try{if(File.Exists(FolderPref)){string path=File.ReadAllText(FolderPref).Trim();if(Path.IsPathRooted(path)&&File.Exists(Path.Combine(path,Exe)))return path;}}catch{}return null;}
 static string ChooseGameFolder(string initial){
  var pick=new Microsoft.Win32.OpenFileDialog{Title="Select Spider-Man Web of Shadows.exe",Filter="Web of Shadows game|Spider-Man Web of Shadows.exe",CheckFileExists=true,Multiselect=false};
  if(Directory.Exists(initial))pick.InitialDirectory=initial;
  if(pick.ShowDialog()!=true)return null;if(!String.Equals(Path.GetFileName(pick.FileName),Exe,StringComparison.OrdinalIgnoreCase))return null;
  return Path.GetDirectoryName(pick.FileName);
 }
 static void SaveGameFolder(string pc){try{Directory.CreateDirectory(Path.GetDirectoryName(FolderPref));File.WriteAllText(FolderPref,pc);}catch{}}
 void ShowGameFolder(){F<TextBlock>("SelectedGameFolder").Text=(english?"Game folder: ":"Папка игры: ")+Store.Pc;F<TextBlock>("SelectedGameFolder").ToolTip=Store.Pc;F<Button>("ChangeGameFolder").Content=english?"Change folder":"Сменить папку";}
 void ChooseAnotherGame(){if(updating)return;string p=ChooseGameFolder(Store.Pc);if(p==null)return;Store.Pc=p;SaveGameFolder(p);english=Store.I("Language",1)==1;Relang();ShowGameFolder();updateMessage="";Say(Rest());}
 bool updating; string updateMessage="";
 void UpdateStatus(string text){updateMessage=text;Say(text);}
 void StartUpdate(){
  if(updating)return;
  if(Running()){UpdateStatus(english?"Close the game before updating.":"Закрой игру перед обновлением.");return;}
  updating=true;foreach(string n in new[]{"UpdateBtn","PlayBtn","PlaySmall","B0","B3","B4","ChangeGameFolder"})F<Button>(n).IsEnabled=false;
  UpdateStatus(english?"Checking GitHub releases...":"Проверяю релизы GitHub...");
  string pc=Store.Pc; var worker=System.Threading.Tasks.Task.Factory.StartNew(()=>{try{return UpdateEngine.Run(pc,Running,s=>Dispatcher.BeginInvoke(new Action(()=>UpdateStatus(s))));}catch(Exception ex){return (english?"Update failed: ":"Ошибка обновления: ")+ex.Message;}});
  worker.ContinueWith(t=>Dispatcher.BeginInvoke(new Action(()=>{updating=false;foreach(string n in new[]{"UpdateBtn","PlayBtn","PlaySmall","B0","B3","B4","ChangeGameFolder"})F<Button>(n).IsEnabled=true;F<Button>("UpdateBtn").Content=english?"Update":"Обновить";ShowGameFolder();UpdateStatus(t.IsFaulted?"Update failed.":t.Result);})));
 }

 bool leaving;void Leave(){if(updating||leaving)return;leaving=true;var a=Ease.D(0,320);a.Completed+=(q,e)=>{CompositionTarget.Rendering-=OnFrame;Close();};ui.BeginAnimation(OpacityProperty,a);}
 // ---- start
 static bool Running(){string me=Path.Combine(Store.Pc,Exe);foreach(var p in Process.GetProcessesByName(Path.GetFileNameWithoutExtension(Exe))){try{if(string.Equals(p.MainModule.FileName,me,StringComparison.OrdinalIgnoreCase))return true;}catch(Exception){return true;}}return false;}
 bool Play(){if(updating)return false;
  if(Running()){Say("Игра уже запущена");return false;}
  string f=Path.Combine(Store.Pc,Exe);if(!File.Exists(f)){Say(Tr("Не нашёл игру: ")+f);return false;}
  string no=Setup.Install(f);if(no!=null){MessageBox.Show(this,Tr(no),"Web of Shadows",MessageBoxButton.OK,MessageBoxImage.Warning);return false;}
  try{if(!File.Exists(Store.Config))Store.X("Version",7);Process.Start(new ProcessStartInfo(f){WorkingDirectory=Store.Pc,UseShellExecute=false});return true;}catch(System.ComponentModel.Win32Exception win){Say(win.NativeErrorCode==740?(english?"Windows requires elevation for the game (740). Check its compatibility settings and the installation folder. No elevation was requested.":"Windows требует повышения прав для игры (740). Проверьте параметры совместимости и папку установки. Лаунчер не запрашивал повышения прав."):win.Message);return false;}catch(Exception x){Say(Tr("Игра не запустилась: ")+x.Message);return false;}}
 static Stream Res(string n){return Assembly.GetExecutingAssembly().GetManifestResourceStream(n);}
 static BitmapSource Pic(string n){var b=new BitmapImage();b.BeginInit();b.CacheOption=BitmapCacheOption.OnLoad;b.StreamSource=Res(n);b.EndInit();b.Freeze();return b;}
 Launcher(){
  Title="Web of Shadows";WindowStyle=WindowStyle.None;ResizeMode=ResizeMode.CanMinimize;SizeToContent=SizeToContent.WidthAndHeight;WindowStartupLocation=WindowStartupLocation.CenterScreen;Background=Brushes.Black;UseLayoutRounding=true;
  using(var s=Res("ui.xaml"))ui=(Grid)XamlReader.Load(s);Icon=BitmapFrame.Create(Res("app.ico"),BitmapCreateOptions.None,BitmapCacheOption.OnLoad);
  F<Image>("Black").Source=Pic("black.png");F<Image>("Red").Source=Pic("red.png");Content=ui;
  double k=Math.Min(1,Math.Min(SystemParameters.WorkArea.Width/1200,SystemParameters.WorkArea.Height/675));if(k<1)ui.LayoutTransform=new ScaleTransform(k,k);
  english=Store.I("Language",1)==1;Build();F<Grid>("Banner").MouseLeftButtonDown+=(q,e)=>{if(e.ButtonState==MouseButtonState.Pressed)DragMove();};
  RoutedEventHandler play=(q,e)=>{if(Play())Leave();};F<Button>("PlayBtn").Click+=play;F<Button>("PlaySmall").Click+=play;
  F<Button>("B0").Click+=(q,e)=>Show(0);F<Button>("B3").Click+=(q,e)=>Show(3);F<Button>("B4").Click+=(q,e)=>Show(4);F<Button>("UpdateBtn").Click+=(q,e)=>StartUpdate();F<Button>("ChangeGameFolder").Click+=(q,e)=>ChooseAnotherGame();Closing+=(q,e)=>{if(updating)e.Cancel=true;};
  F<Button>("Min").Click+=(q,e)=>WindowState=WindowState.Minimized;F<Button>("Close").Click+=(q,e)=>Leave();MakeFx();Loaded+=(q,e)=>Intro();
  Activated+=(q,e)=>{if(wait==null&&!updating)Say(String.IsNullOrEmpty(updateMessage)?Rest():updateMessage);};Say(Rest());}
 // ---- self test: no window, pictures of every page, every option changed and read back
 void SelfTest(string dir){
  still=true;Content=null;var log=new StringBuilder();Action<string> shot=n=>{ui.Measure(new Size(1200,675));ui.Arrange(new Rect(0,0,1200,675));ui.UpdateLayout();Tick(5);Tick(5);ui.UpdateLayout();var r=new RenderTargetBitmap(1200,675,96,96,PixelFormats.Pbgra32);r.Render(ui);var p=new PngBitmapEncoder();p.Frames.Add(BitmapFrame.Create(r));using(var f=File.Create(Path.Combine(dir,n+".png")))p.Save(f);};
  shot("home");for(int c=0;c<6;c++){Show(c);shot("page"+c);}
  int bad=0,all=0;for(int c=0;c<6;c++)foreach(var o in opts[c]){int was=o.Get();var tries=o.Vals!=null?Enumerable.Range(0,o.Vals.Length).ToArray():o.Key?new[]{256+48,524}:o.Unit!=null?new[]{o.Min,(o.Min+o.Max)/2,o.Max}:new[]{0,1};
   foreach(int v in tries.Concat(new[]{was})){all++;o.Put(v);if(o.Get()!=v){bad++;log.AppendLine("BAD "+o.Name+" "+v+" -> "+o.Get());}}}
  log.AppendLine(all+" writes, "+bad+" bad");foreach(var k in new[]{Key.W,Key.Space,Key.Up,Key.LeftShift,Key.RightCtrl,Key.F5,Key.Enter,Key.Delete})log.Append(k+"="+Code(k)+" "+KeyName(Code(k))+"; ");
  log.AppendLine();foreach(var a in Acts)log.Append(a+"="+KeyName(Store.X("Action"+a))+"; ");log.AppendLine("\nplay: "+Play());File.WriteAllText(Path.Combine(dir,"log.txt"),log.ToString());}
 // ---- real window outside the screen, never focused: clicks through the pages, changes one of each kind, then Play
 void Quiet(string log){ShowActivated=false;ShowInTaskbar=false;WindowStartupLocation=WindowStartupLocation.Manual;Left=-4000;Top=0;var o=new StringBuilder();int step=0;
  Action<Button> click=b=>b.RaiseEvent(new RoutedEventArgs(System.Windows.Controls.Primitives.ButtonBase.ClickEvent));
  Func<DependencyObject,IEnumerable<DependencyObject>> all=null;all=d=>Enumerable.Range(0,VisualTreeHelper.GetChildrenCount(d)).Select(i=>VisualTreeHelper.GetChild(d,i)).SelectMany(c=>new[]{c}.Concat(all(c)));
  Closed+=(q,e)=>{o.AppendLine("closed at step "+step);File.WriteAllText(log,o.ToString());};
  var t=new System.Windows.Threading.DispatcherTimer{Interval=TimeSpan.FromMilliseconds(600)};t.Tick+=(q,e)=>{var rows=F<System.Windows.Controls.Primitives.UniformGrid>("Rows");var tabs=F<StackPanel>("Tabs");
   o.AppendLine(step+": size "+ActualWidth+"x"+ActualHeight+" banner "+F<Grid>("Banner").ActualHeight+" rows "+rows.Children.Count);
   switch(step++){case 0:overHome=homeB[2];mx=1000;var film=new System.Windows.Threading.DispatcherTimer{Interval=TimeSpan.FromMilliseconds(45)};int fr=0;film.Tick+=(a,b)=>{var rt=new RenderTargetBitmap(1200,675,96,96,PixelFormats.Pbgra32);rt.Render(ui);var pe=new PngBitmapEncoder();pe.Frames.Add(BitmapFrame.Create(rt));using(var f=File.Create(log+"."+fr.ToString("00")+".png"))pe.Save(f);o.AppendLine("film "+fr+" "+(int)clock.ElapsedMilliseconds+" x "+(int)lit.X+" frames "+frames);if(++fr==4){click(F<Button>("B0"));}if(fr==9)click((Button)tabs.Children[3]);if(fr==14)click((Button)tabs.Children[0]);if(fr>=15){film.Stop();frames=0;lastFilm=clock.ElapsedMilliseconds;t.Start();}};t.Stop();film.Start();break;case 1:click(all(rows).OfType<Button>().ElementAt(1));o.AppendLine("Display "+Store.I("Display",-1));click((Button)tabs.Children[1]);break;
    case 2:all(rows).OfType<Slider>().First().Value=77;o.AppendLine("CornerShade "+Store.I("CornerShade",-1));click((Button)tabs.Children[3]);break;
    case 3:click(all(rows).OfType<Button>().First());o.AppendLine("waiting "+(wait!=null));Captured(256+48);o.AppendLine("Forward "+Store.X("ActionForward"));click((Button)tabs.Children[6]);break;
    case 4:o.AppendLine("fps "+frames*1000.0/(clock.ElapsedMilliseconds-lastFilm)+" home "+F<Grid>("Home").IsVisible);t.Stop();click(F<Button>("PlayBtn"));break;}};Loaded+=(q,e)=>t.Start();}
 [STAThread]static int Main(string[] a){
  Func<string,string> arg=n=>{int i=Array.IndexOf(a,n);return i>=0&&i+1<a.Length?a[i+1]:null;};
  string me=AppDomain.CurrentDomain.BaseDirectory,root=arg("--root")??me;Store.Pc=File.Exists(Path.Combine(root,Exe))?root:Path.Combine(root,"image","pc");
  if(arg("--root")==null&&Array.IndexOf(a,"--install")<0&&Array.IndexOf(a,"--remove")<0){
   string saved=ReadGameFolder();if(saved!=null)Store.Pc=saved;
   else{string chosen=ChooseGameFolder(Store.Pc);if(chosen==null)return 0;Store.Pc=chosen;SaveGameFolder(chosen);}
  }
  Store.Config=arg("--config")??Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"Activision","Spider-Man Web of Shadows","Config.xml");
  // EN unless explicitly selected in modern.ini.
  if(Array.IndexOf(a,"--install")>=0||Array.IndexOf(a,"--remove")>=0){string f=Path.Combine(Store.Pc,Exe);bool del=Array.IndexOf(a,"--remove")>=0;string r=!File.Exists(f)?"Не нашёл игру: ":Running()?"Игра уже запущена":del?Setup.Remove(f):Setup.Install(f);
   if(r!=null)Console.Error.WriteLine(r);if(Array.IndexOf(a,"--silent")<0)MessageBox.Show(r??(del?"Мод удалён, игра снова как была. Лаунчер и эту папку можно стереть.\n\nThe mod is removed, the game is as it was.":"Готово / Done"),"Web of Shadows");return r==null?0:2;}
  var app=new Application();try{var w=new Launcher();string t=arg("--selftest");if(t!=null){w.SelfTest(t);return 0;}string q=arg("--quiet");if(q!=null)w.Quiet(q);app.Run(w);return 0;}
  catch(Exception x){string t=arg("--selftest")??arg("--quiet");if(t!=null&&!Directory.Exists(t))File.WriteAllText(t+".error",x.ToString());else if(t!=null)File.WriteAllText(Path.Combine(t,"log.txt"),x.ToString());else MessageBox.Show(x.Message,"Web of Shadows");return 1;}}
}
