// Fx.cs : everything that moves in the launcher. One clock (Tick), everything eases towards a target, nothing jumps.
using System;using System.Collections.Generic;using System.Linq;using System.Windows;using System.Windows.Controls;using System.Windows.Media;using System.Windows.Media.Animation;using System.Windows.Media.Imaging;using System.Windows.Shapes;
// A lit slab that flows from one element to the next.
class Slab{
 public readonly Rectangle R=new Rectangle{IsHitTestVisible=false};public double X,Y,W,H,A;double tx,ty,tw,th,ta;readonly double speed;bool placed;
 public Slab(Panel host,Brush fill,double skew,double k){R.Fill=fill;R.RenderTransformOrigin=new Point(.5,.5);R.RenderTransform=new SkewTransform(skew,0);speed=k;host.Children.Add(R);}
 public void To(double x,double y,double w,double h,double a){if(!placed||A<.02&&ta<.02){X=x;Y=y;W=w;H=h;placed=true;}tx=x;ty=y;tw=w;th=h;ta=a;}
 public void Fade(double a){ta=a;}
 public void Tick(double dt){double k=1-Math.Exp(-dt*speed);X+=(tx-X)*k;Y+=(ty-Y)*k;W+=(tw-W)*k;H+=(th-H)*k;A+=(ta-A)*k;Canvas.SetLeft(R,X);Canvas.SetTop(R,Y);R.Width=Math.Max(0,W);R.Height=Math.Max(0,H);R.Opacity=A;}
 public double Cover(double x,double w){double o=Math.Min(X+W,x+w)-Math.Max(X,x);return w<=0?0:Math.Max(0,Math.Min(1,o/w))*A;}
}
// Sparks: cold on the symbiote's side, warm on the red one.
class Sparks:FrameworkElement{
 struct P{public double X,Y,V,S,T,F;}readonly P[] p=new P[46];readonly Random r=new Random(7);double time;readonly Brush[] cold=Make(170,200,255),warm=Make(255,120,80);
 static Brush[] Make(byte r,byte g,byte b){return Enumerable.Range(0,16).Select(i=>{var c=new RadialGradientBrush(Color.FromArgb((byte)(i*11),r,g,b),Color.FromArgb(0,r,g,b));c.Freeze();return (Brush)c;}).ToArray();}
 public Sparks(){IsHitTestVisible=false;Width=1200;Height=675;for(int i=0;i<p.Length;i++)p[i]=New(r.NextDouble()*700);}
 P New(double y){return new P{X=r.NextDouble()*1200,Y=y,V=9+r.NextDouble()*20,S=1.4+r.NextDouble()*3.2,T=r.NextDouble()*6.3,F=.4+r.NextDouble()*.7};}
 public void Tick(double dt){time+=dt;for(int i=0;i<p.Length;i++){p[i].Y-=p[i].V*dt;p[i].X+=Math.Sin(time*p[i].F+p[i].T)*7*dt;if(p[i].Y<-8)p[i]=New(683);}InvalidateVisual();}
 protected override void OnRender(DrawingContext d){foreach(var q in p){double a=.5+.5*Math.Sin(time*q.F*1.7+q.T);a*=Math.Min(1,(683-q.Y)/120)*Math.Min(1,Math.Max(0,q.Y)/160);int i=(int)(a*15);if(i>0)d.DrawEllipse((q.X<560?cold:warm)[i],null,new Point(q.X,q.Y),q.S*2,q.S*2);}}
}
static class Ease{
 static readonly IEasingFunction Out=new CubicEase{EasingMode=EasingMode.EaseOut};
 public static DoubleAnimation D(double to,int ms,int wait=0){var a=new DoubleAnimation(to,TimeSpan.FromMilliseconds(ms)){EasingFunction=Out};if(wait>0)a.BeginTime=TimeSpan.FromMilliseconds(wait);return a;}
 public static Color Mix(Color a,Color b,double t){t=Math.Max(0,Math.Min(1,t));return Color.FromRgb((byte)(a.R+(b.R-a.R)*t),(byte)(a.G+(b.G-a.G)*t),(byte)(a.B+(b.B-a.B)*t));}
 // soft hover for small buttons
 public static void Hover(Button b,byte alpha){var br=new SolidColorBrush(Color.FromArgb(0,255,255,255));b.Background=br;b.MouseEnter+=(q,e)=>br.BeginAnimation(SolidColorBrush.ColorProperty,new ColorAnimation(Color.FromArgb(alpha,255,255,255),TimeSpan.FromMilliseconds(200)){EasingFunction=Out});b.MouseLeave+=(q,e)=>br.BeginAnimation(SolidColorBrush.ColorProperty,new ColorAnimation(Color.FromArgb(0,255,255,255),TimeSpan.FromMilliseconds(380)){EasingFunction=Out});}
 // fine grain: hides the steps of the dark gradients
 public static Brush Grain(){const int n=256;var px=new byte[n*n*4];var r=new Random(3);for(int i=0;i<n*n;i++){int v=r.Next(-4,5);byte a=(byte)Math.Abs(v);byte c=(byte)(v>0?a:0);px[i*4]=c;px[i*4+1]=c;px[i*4+2]=c;px[i*4+3]=a;}
  var b=BitmapSource.Create(n,n,96,96,PixelFormats.Pbgra32,null,px,n*4);b.Freeze();var t=new ImageBrush(b){TileMode=TileMode.Tile,Viewport=new Rect(0,0,n,n),ViewportUnits=BrushMappingMode.Absolute,Stretch=Stretch.None};t.Freeze();return t;}
}
