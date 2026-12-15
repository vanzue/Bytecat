using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;
using System.Runtime.InteropServices;

// Present native BGRA frames on a neutral background without exposing a user's desktop.
class StoreScreens {
    static void Render(string frame, string output, int top, int bottom, int light) {
        using(var input=new BinaryReader(File.OpenRead("obj/"+frame+".bin"))){
            int w=input.ReadInt32(), h=input.ReadInt32();
            if(w<=0 || h<=0 || w>4096 || h>4096 || input.BaseStream.Length!=8+4*w*h)
                throw new InvalidDataException(frame);
            var fmt=PixelFormat.Format32bppPArgb;
            using(var card=new Bitmap(w,h,fmt))
            using(var screen=new Bitmap(1920,1080,PixelFormat.Format24bppRgb))
            using(var g=Graphics.FromImage(screen)){
                var pixels=card.LockBits(new Rectangle(0,0,w,h),ImageLockMode.WriteOnly,fmt);
                Marshal.Copy(input.ReadBytes(w*h*4),0,pixels.Scan0,w*h*4);
                card.UnlockBits(pixels);
                var bounds=new Rectangle(0,0,1920,1080);
                using(var bg=new LinearGradientBrush(bounds,ColorOf(top),ColorOf(bottom),60f))
                    g.FillRectangle(bg,bounds);
                g.SmoothingMode=SmoothingMode.AntiAlias;
                for(int i=0;i<5;i++){
                    int y=380+i*93;
                    using(var wave=new GraphicsPath())
                    using(var brush=new SolidBrush(Color.FromArgb(24+i*5,ColorOf(light)))){
                        wave.AddBezier(-5,y+300,770,y-700,1170,y+530,1930,y-180);
                        wave.AddLine(1930,1081,-5,1081);
                        wave.CloseFigure();
                        g.FillPath(brush,wave);
                    }
                }
                int scale=Math.Max(1,Math.Min(1400/w,920/h));
                int dw=w*scale,dh=h*scale;
                if(dw>1920 || dh>1080)throw new InvalidDataException("Export at a lower DPI");
                g.InterpolationMode=InterpolationMode.NearestNeighbor;
                g.PixelOffsetMode=PixelOffsetMode.Half;
                g.DrawImage(card,new Rectangle((1920-dw)/2,(1080-dh)/2,dw,dh),0,0,w,h,GraphicsUnit.Pixel);
                screen.Save("dist/StoreListing/"+output+".png",ImageFormat.Png);
            }
        }
    }
    static Color ColorOf(int c){return Color.FromArgb(unchecked((int)0xff000000)|c);}
    static void Main(){
        Directory.CreateDirectory("dist/StoreListing");
        Render("theme-3-0-12","01-Graphite",0x637483,0x283341,0x966e58);
        Render("theme-0-0-12","02-Terminal",0x44716b,0x223d46,0x4c8f93);
        Render("theme-1-1-12","03-Midnight",0x555a8b,0x27365b,0x6489a7);
        Render("theme-2-2-12","04-Ember",0x975b49,0x3f3444,0xb68761);
    }
}
