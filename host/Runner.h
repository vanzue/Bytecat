#pragma once
namespace pixel {
inline unsigned period(float cpu){
    return cpu>=75?75:cpu>=45?110:cpu>=20?160:cpu>=8?240:0;
}
// Each row is a paw path over one stride. The far legs lead by two beats.
inline void runner(int frame,auto draw,const Palette& colors=terminal){
    const unsigned body=colors.accent[1];
    const unsigned shadow=colors.border;
    const unsigned outline=colors.background;
    constexpr int stride[]={4,3,1,-2,-4,-3,-1,2};
    constexpr int lift[]={1,0,0,0,1,2,3,2};
    constexpr int bounce[]={0,1,2,1,0,1,1,0};
    int f=frame&7, y=6+bounce[f];
    auto bar=[&](int x,int top,int width,int height,unsigned c){
        draw(x,top,width,height,c);
    };
    auto paw=[&](int hip,int phase,unsigned fill){
        int p=phase&7;
        int dx=stride[p],foot=15-lift[p];
        for(int i=0;i<=3;i++){
            int x=hip+dx*i/3, row=y+3+(foot-y-4)*i/3;
            bar(x-1,row-1,4,3,outline);
            bar(x,row,2,1,fill);
        }
        bar(hip+dx-1,foot-1,5,2,outline);
        bar(hip+dx,foot-1,3,1,fill);
    };
    for(int i=0;i<7;i++){
        int ty=y+1-i/2-bounce[(f+i)&7];
        bar(7-i,ty,3,4,outline);
        bar(8-i,ty+1,1,2,i>=5?colors.text:body);
    }
    paw(9,f+2,shadow); paw(15,f+6,shadow);
    bar(6,y,13,5,outline);bar(7,y-1,11,7,outline);
    bar(7,y+1,11,3,body);bar(8,y,9,5,body);
    bar(9,y+3,7,2,colors.text);
    bar(10,y,1,2,outline);bar(12,y,1,2,outline);
    paw(9,f+4,colors.text);paw(15,f,colors.text);
    constexpr const char* face[]={
        ".#.....#..",".##...##..",".#o###o#..",".#oooooo#.",
        "#oooooo#o#","#oo####pp#","#oo#####o#",".#ccccc##.","..#####..."};
    for(int row=0;row<9;row++) for(int col=0;col<10;col++){
        char c=face[row][col];
        if(c!='.') bar(13+col,y-6+row,1,1,color(c,colors));
    }
}
}

