using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;
using System.Runtime.InteropServices;

// Format the same native, offscreen frames for Store, README and a silent short.
// The desktop, taskbar, real performance counters and user profile are never captured.
class StoreScreens {
    const string Frames="obj/Launch/";
    static readonly string[] Titles={"You type.\nPaws tap.","A high five.\nA tiny gift.","The next day,\na familiar star.","PC stats,\none click away.","A little company.\nNo chores."};
    static readonly string[] Copy={
        "A pixel cat for the corner of your screen.",
        "Click your cat and see what turns up.",
        "Look between those ears.",
        "Click the tray cat to check your PC.\nClick again to hide the charts.",
        "Get Bytecat for Windows 11"};
    static readonly int[] Tints={0x36435a,0x634038,0x583e3a,0x314451,0x433744};
    static readonly int[] Accents={0xffc28b,0xffce82,0xffc799,0x9fe0da,0xffbe87};
    static Color ColorOf(int c){return Color.FromArgb(unchecked((int)0xff000000)|c);}
    static Bitmap Read(int index){
        using(var input=new BinaryReader(File.OpenRead(Frames+index.ToString("D3")+".bin"))){
            int w=input.ReadInt32(),h=input.ReadInt32();
            if(w<=0 || h<=0 || w>2048 || h>2048 || input.BaseStream.Length!=8+4*w*h)
                throw new InvalidDataException("Invalid native frame: "+index);
            var fmt=PixelFormat.Format32bppPArgb;
            var card=new Bitmap(w,h,fmt);
            var pixels=card.LockBits(new Rectangle(0,0,w,h),ImageLockMode.WriteOnly,fmt);
            Marshal.Copy(input.ReadBytes(w*h*4),0,pixels.Scan0,w*h*4);
            card.UnlockBits(pixels);
            return card;
        }
    }
    static void Text(Graphics g,string line,float x,float y,float size,int color,bool bold,bool center){
        using(var font=new Font(bold?"Segoe UI Semibold":"Segoe UI",size,FontStyle.Regular,GraphicsUnit.Pixel))
        using(var brush=new SolidBrush(ColorOf(color)))
        using(var format=new StringFormat(StringFormat.GenericTypographic)){
            format.Alignment=center?StringAlignment.Center:StringAlignment.Near;
            g.DrawString(line,font,brush,new PointF(x,y),format);
        }
    }
    static void Place(Graphics g,Bitmap art,int x,int y,int width){
        int height=(int)Math.Round((double)art.Height*width/art.Width);
        g.InterpolationMode=InterpolationMode.NearestNeighbor;
        g.PixelOffsetMode=PixelOffsetMode.Half;
        g.DrawImage(art,new Rectangle(x-width/2,y-height/2,width,height),0,0,art.Width,art.Height,GraphicsUnit.Pixel);
    }
    static Bitmap Canvas(int scene,bool vertical){
        int w=vertical?1080:1920,h=vertical?1920:1080;
        var image=new Bitmap(w,h,PixelFormat.Format32bppRgb);
        using(var g=Graphics.FromImage(image)){
            using(var bg=new LinearGradientBrush(new Rectangle(0,0,w,h),ColorOf(0x161820),ColorOf(Tints[scene]),vertical?67f:26f))
                g.FillRectangle(bg,0,0,w,h);
            int x=vertical?540:128;
            int accent=Accents[scene];
            g.TextRenderingHint=System.Drawing.Text.TextRenderingHint.AntiAliasGridFit;
            Text(g,"B Y T E C A T",x,vertical?206:128,vertical?35:32,accent,true,vertical);
            var lines=Titles[scene].Split('\n');
            float size=vertical?100:105;
            Text(g,lines[0],x,vertical?350:311,size,0xfff7eb,true,vertical);
            Text(g,lines[1],x,vertical?468:433,size,accent,true,vertical);
            Text(g,Copy[scene],x,vertical?1370:634,vertical?42:39,0xf3edeb,false,vertical);
            string note=scene==3?"Sample readings":scene==2?"Time compressed":scene==4?"Free  /  No account":"Reaction preview";
            Text(g,vertical?note:"Windows 11    /    "+note,x,vertical?1565:912,vertical?29:27,0xc4bfcb,false,vertical);
        }
        return image;
    }
    static void Still(int shot,int frame,string file){
        using(var image=Canvas(shot,false))
        using(var g=Graphics.FromImage(image))
        using(var cat=Read(frame)){
            Place(g,cat,1410,540,shot==2?942:shot==3?762:792);
            image.Save("dist/StoreListing/"+file+".png",ImageFormat.Png);
        }
    }
    static void Main(string[] args){
        Directory.CreateDirectory("dist/StoreListing");
        Still(0,4,"01-Typing");Still(1,39,"02-High-Five");
        Still(2,65,"03-Window-Seat");Still(3,96,"04-Monitor");
        if(args.Length==0 || args[0]!="--motion")return;
        Directory.CreateDirectory(Frames+"hero");Directory.CreateDirectory(Frames+"short");
        for(int shot=0;shot<5;shot++)using(var canvas=Canvas(shot,true)){
            for(int i=0;i<32;i++){
                int index=shot*32+i;
                string file=index.ToString("D3")+".png";
                using(var art=Read(index)){
                    if(shot<3)using(var hero=new Bitmap(624,368))using(var hg=Graphics.FromImage(hero)){
                        hg.Clear(ColorOf(0x1b1b24));
                        Place(hg,art,312,184,shot==2?624:352);
                        hero.Save(Frames+"hero/"+file,ImageFormat.Png);
                    }
                    using(var image=(Bitmap)canvas.Clone())using(var g=Graphics.FromImage(image)){
                        Place(g,art,540,shot==3?960:925,shot==2?936:shot==3?666:792);
                        image.Save(Frames+"short/"+file,ImageFormat.Png);
                    }
                }
            }
        }
    }
}
