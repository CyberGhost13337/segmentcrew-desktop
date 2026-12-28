# Generate the multi-resolution ICO directly from the same simple geometry as the SVG.
# No graphics packages, external assets, or image metadata are involved.
$ErrorActionPreference = 'Stop'
Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Collections.Generic;
public static class SegmentCrewIconBuilder {
    static bool Polygon(double x,double y,double[] p) {
        bool inside=false;
        for(int i=0,j=p.Length-2;i<p.Length;j=i,i+=2)
            if((p[i+1]>y)!=(p[j+1]>y) && x<(p[j]-p[i])*(y-p[i+1])/(p[j+1]-p[i+1])+p[i]) inside=!inside;
        return inside;
    }
    static bool Rounded(double x,double y,double inset,double radius) {
        if(x<inset||y<inset||x>16-inset||y>16-inset) return false;
        double dx=Math.Max(inset+radius-x,Math.Max(0,x-(16-inset-radius)));
        double dy=Math.Max(inset+radius-y,Math.Max(0,y-(16-inset-radius)));
        return dx*dx+dy*dy<=radius*radius;
    }
    static readonly double[][] Green = {
        new double[]{2.2,3,5.8,3,6.4,3.6,5.8,4.2,2.2,4.2,1.6,3.6},
        new double[]{2.2,7,5.8,7,6.4,7.6,5.8,8.2,2.2,8.2,1.6,7.6},
        new double[]{2.2,11,5.8,11,6.4,11.6,5.8,12.2,2.2,12.2,1.6,11.6},
        new double[]{9.8,7,13.2,7,13.8,7.6,13.2,8.2,9.8,8.2,9.2,7.6}};
    static readonly double[][] Ivory = {
        new double[]{6,4.2,6.6,3.6,7.2,4.2,7.2,6.6,6.6,7.2,6,6.6},
        new double[]{1.2,8.6,1.8,8,2.4,8.6,2.4,11,1.8,11.6,1.2,11},
        new double[]{8.8,3.6,9.4,3,10,3.6,10,6.6,9.4,7.2,8.8,6.6},
        new double[]{13,3.6,13.6,3,14.2,3.6,14.2,6.6,13.6,7.2,13,6.6},
        new double[]{13,8.6,13.6,8,14.2,8.6,14.2,11.6,13.6,12.2,13,11.6}};
    static int Color(double x,double y) {
        if(!Rounded(x,y,0,3.25)) return -1;
        int color=Rounded(x,y,.5,2.75)?0x10232b:0x5b7880;
        foreach(var p in Green) if(Polygon(x,y,p)) color=0x5dff9b;
        foreach(var p in Ivory) if(Polygon(x,y,p)) color=0xf1fff8;
        if((x>=5.6&&x<=10.4&&y>=14&&y<=14.8) ||
           (x>=6.4&&x<=9.6&&y>=13.6&&y<=14) ||
           (y<=13.6&&(x-8)*(x-8)+(y-13.6)*(y-13.6)<=2.56)) color=0xffbd59;
        return color;
    }
    static byte[] Image(int size) {
        using(var stream=new MemoryStream()) using(var w=new BinaryWriter(stream)) {
            int stride=((size+31)/32)*4;
            w.Write(40);w.Write(size);w.Write(size*2);w.Write((short)1);w.Write((short)32);
            w.Write(0);w.Write(size*size*4+stride*size);w.Write(0);w.Write(0);w.Write(0);w.Write(0);
            byte[] alpha=new byte[size*size];
            for(int y=size-1;y>=0;y--) for(int x=0;x<size;x++) {
                int r=0,g=0,b=0,a=0;
                for(int sy=0;sy<4;sy++) for(int sx=0;sx<4;sx++) {
                    int c=Color((x+(sx+.5)/4)*16/size,(y+(sy+.5)/4)*16/size);
                    if(c<0) continue;r+=(c>>16)&255;g+=(c>>8)&255;b+=c&255;a++;
                }
                byte opacity=(byte)(a*255/16);alpha[y*size+x]=opacity;
                w.Write((byte)(a>0?b/a:0));w.Write((byte)(a>0?g/a:0));w.Write((byte)(a>0?r/a:0));w.Write(opacity);
            }
            for(int y=size-1;y>=0;y--) {
                byte[] mask=new byte[stride];
                for(int x=0;x<size;x++) if(alpha[y*size+x]==0) mask[x/8]|=(byte)(128>>(x%8));
                w.Write(mask);
            }
            return stream.ToArray();
        }
    }
    public static void Build(string path) {
        int[] sizes={16,20,24,32,40,48,64,128,256};var images=new List<byte[]>();
        foreach(int size in sizes) images.Add(Image(size));
        using(var w=new BinaryWriter(File.Create(path))) {
            w.Write((short)0);w.Write((short)1);w.Write((short)sizes.Length);
            int offset=6+16*sizes.Length;
            for(int i=0;i<sizes.Length;i++) {
                w.Write((byte)(sizes[i]==256?0:sizes[i]));w.Write((byte)(sizes[i]==256?0:sizes[i]));
                w.Write((short)0);w.Write((short)1);w.Write((short)32);w.Write(images[i].Length);w.Write(offset);
                offset+=images[i].Length;
            }
            foreach(var image in images) w.Write(image);
        }
    }
}
'@
[SegmentCrewIconBuilder]::Build((Join-Path (Split-Path $PSScriptRoot -Parent) 'assets\segmentcrew.ico'))
