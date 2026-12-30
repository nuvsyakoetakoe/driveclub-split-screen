/* SPDX-License-Identifier: GPL-2.0-only
 * Offline BC7 mode 6 encoder for opaque RGB24 menu artwork. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void put(uint8_t *dst, int *pos, unsigned value, int bits) {
    for (int b=0;b<bits;b++,(*pos)++)
        dst[*pos/8] |= ((value>>b)&1u)<<(*pos%8);
}

static int distance(const int *a,const int *b) {
    int sum=0;
    for (int c=0;c<3;c++) sum+=(a[c]-b[c])*(a[c]-b[c]);
    return sum;
}

static void encode(uint8_t *dst,int p[16][3]) {
    static const int weight[]={0,4,9,13,17,21,26,30,34,38,43,47,51,55,60,64};
    int lo=0,hi=0,span=-1;
    for (int i=0;i<16;i++) for (int j=0;j<i;j++) {
        int d=distance(p[i],p[j]);
        if (d>span) { span=d;lo=i;hi=j; }
    }
    int a[3],b[3],idx[16];
    memcpy(a,p[lo],sizeof(a));memcpy(b,p[hi],sizeof(b));
    for (int pass=0;pass<4;pass++) {
        int colors[16][3];
        for (int c=0;c<3;c++) {a[c]|=1;b[c]|=1;}
        for (int k=0;k<16;k++) for (int c=0;c<3;c++)
            colors[k][c]=((64-weight[k])*a[c]+weight[k]*b[c]+32)/64;
        int aa=0,ab=0,bb=0,ap[3]={0},bp[3]={0};
        for (int i=0;i<16;i++) {
            int best=200000;
            for (int k=0;k<16;k++) {
                int d=distance(colors[k],p[i]);
                if (d<best) {best=d;idx[i]=k;}
            }
            int y=weight[idx[i]],x=64-y;
            aa+=x*x;ab+=x*y;bb+=y*y;
            for(int c=0;c<3;c++) {ap[c]+=x*p[i][c];bp[c]+=y*p[i][c];}
        }
        double det=(double)aa*bb-(double)ab*ab;
        if (pass==3 || !det) break;
        for (int c=0;c<3;c++) {
            int x=(int)(64*((double)ap[c]*bb-(double)bp[c]*ab)/det);
            int y=(int)(64*((double)bp[c]*aa-(double)ap[c]*ab)/det);
            a[c]=x<0?0:x>255?255:x;b[c]=y<0?0:y>255?255:y;
        }
    }
    int flip=idx[0]>=8,pos=0;
    memset(dst,0,16);
    put(dst,&pos,64,7);
    for (int c=0;c<3;c++) {
        put(dst,&pos,(flip?b:a)[c]>>1,7);
        put(dst,&pos,(flip?a:b)[c]>>1,7);
    }
    put(dst,&pos,65535,16); /* two alpha endpoints and shared low bits */
    for (int i=0;i<16;i++) put(dst,&pos,flip?15-idx[i]:idx[i],i?4:3);
}

int main(int argc,char **argv) {
    if (argc!=5) return 1;
    int w=atoi(argv[1]),h=atoi(argv[2]);
    if (w<=0 || h<=0 || w>8192 || h>8192 || w%4 || h%4) return 2;
    FILE *src=fopen(argv[3],"rb");
    size_t bytes=(size_t)w*h*3;
    uint8_t *pixels=malloc(bytes);
    if (!src || !pixels || fread(pixels,1,bytes,src)!=bytes || fgetc(src)!=EOF) return 3;
    fclose(src);
    FILE *out=fopen(argv[4],"wb");
    if(!out) return 4;
    for(int y=0;y<h;y+=4) for(int x=0;x<w;x+=4) {
        int p[16][3];uint8_t block[16];
        for(int i=0;i<16;i++) for(int c=0;c<3;c++)
            p[i][c]=pixels[3*((y+i/4)*w+x+i%4)+c];
        encode(block,p);
        if (fwrite(block,1,16,out)!=16) return 5;
    }
    free(pixels);
    return fclose(out)!=0;
}
