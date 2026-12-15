using System;
using System.IO;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Collections.Generic;

class Icons {
    static readonly int[] sizes={16,20,24,32,40,48,64,96,128,256};
    static Bitmap Make(int n,bool setup) {
        var bmp=new Bitmap(n,n,PixelFormat.Format32bppArgb);
        using(var g=Graphics.FromImage(bmp)){
            float f=n/32f;
            g.SmoothingMode=SmoothingMode.AntiAlias;
            using(var bg=new LinearGradientBrush(new Point(0,0),new Point(n,n),
                    Color.FromArgb(33,56,59),Color.FromArgb(5,10,16)))
            using(var panel=new GraphicsPath()){
                float d=15*f;
                panel.AddArc(0,0,d,d,180,90);panel.AddArc(n-d,0,d,d,270,90);
                panel.AddArc(n-d,n-d,d,d,0,90);panel.AddArc(0,n-d,d,d,90,90);panel.CloseFigure();
                g.FillPath(bg,panel);
                using(var pen=new Pen(Color.FromArgb(110,137,191,179),Math.Max(1,f*.32f)))
                    g.DrawPath(pen,panel);
            }
            g.SmoothingMode=SmoothingMode.None;
            Func<int,int> px=v=>(int)Math.Round(v*f,MidpointRounding.AwayFromZero);
            Action<int,int,int,int,int> rect=(x,y,w,h,col)=>{
                using(var brush=new SolidBrush(Color.FromArgb(col|unchecked((int)0xff000000))))
                    g.FillRectangle(brush,px(x),px(y),Math.Max(1,px(x+w)-px(x)),Math.Max(1,px(y+h)-px(y)));
            };
            int mint=0x79f6be,cyan=0x75cfd8,black=0x09161c;
            for(int side=0;side<2;side++){
                Action<int,int,int,int,int> b=(x,y,w,h,c)=>rect(side==0?x:32-x-w,y,w,h,c);
                b(5,6,3,15,mint);b(8,8,2,13,mint);b(10,10,6,12,mint);
                b(7,20,9,3,0x6cebd0);b(9,23,7,2,0x6ce0d2);b(12,25,4,2,cyan);
                b(7,11,1,2,0x299b87);b(8,12,1,1,0x299b87);
                b(7,14,9,6,black);b(9,13,7,8,black);b(11,21,5,2,black);
                b(10,15,3,4,mint);b(10,15,2,1,0xd6fff3);
                b(2,17,3,2,cyan);b(3,21,3,1,cyan);
                if(n>=32){b(13,20,1,1,cyan);b(14,21,2,1,cyan);}
            }
            if(setup){
                rect(20,19,12,12,black);rect(19,21,13,9,black);
                rect(21,21,11,10,0x84caff);rect(22,30,9,2,0x84caff);
                rect(25,22,3,6,black);rect(23,25,7,1,black);rect(24,26,5,1,black);
                rect(26,28,1,1,black);rect(23,29,7,1,black);
            }
        }
        return bmp;
    }
    static void Write(string file,bool setup){
        var data=new List<byte[]>();
        foreach(var n in sizes)using(var b=Make(n,setup))using(var m=new MemoryStream()){
            b.Save(m,ImageFormat.Png);data.Add(m.ToArray());
            if(n==256)b.Save("docs/"+file+".png",ImageFormat.Png);
        }
        using(var w=new BinaryWriter(File.Create("packaging/"+file+".ico"))){
            w.Write((ushort)0);w.Write((ushort)1);w.Write((ushort)sizes.Length);
            int offset=6+16*sizes.Length;
            for(int i=0;i<sizes.Length;i++){
                w.Write((byte)sizes[i]);w.Write((byte)sizes[i]);w.Write((ushort)0);
                w.Write((ushort)1);w.Write((ushort)32);w.Write(data[i].Length);w.Write(offset);
                offset+=data[i].Length;
            }
            foreach(var bytes in data)w.Write(bytes);
        }
    }
    static void Main(string[] args){
        if(args.Length==1){
            Directory.CreateDirectory(args[0]);
            foreach(int size in new[]{44,50,88,100,150,300}){
                using(var image=Make(size,false))
                    image.Save(Path.Combine(args[0],"Logo"+size+".png"),ImageFormat.Png);
            }
            return;
        }
        Write("Bytecat",false);Write("Setup",true);
    }
}
