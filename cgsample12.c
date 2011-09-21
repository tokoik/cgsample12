#if defined(WIN32)
#  pragma warning(disable:4819)
#  pragma warning(disable:4996)
#endif
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <math.h>
#include "draw.h"

/*
** 陰影付け方式
*/
#define FLAT    0
#define GOURAUD 1
#define PHONG   2

#define SHADING PHONG   /* (1)(2) なら PHONG, (3) なら FLAT か GOURAUD */

/*
** 視点データ
*/
extern double epos[];                      /* 視点の位置　　　　　　　 */

/*
** 光源データ
*/

/* 光源の位置 */
static double lpos[][4] = {
  { -4.0,  5.0,  0.0,  1.0 },
#if 1 /* ２つ目の光源をつける時はここを 1 にする */
  {  2.0,  3.0,  2.0,  1.0 },
#endif
};

/* 光源の色（第４パラメータは環境光への分配率） */
static double lcol[][4] = {
  {  1.0,  1.0,  1.0,  0.4 },              /* 白　　　　　　　　　　　 */
  {  0.4,  0.4,  0.0,  0.4 },              /* 少し暗い黄　　　　　　　 */
};

/* 光源の数 */
#  define NLIGHT (sizeof(lpos) / (sizeof(double) * 4))

/*
** 材質データ
*/
static double kd[3] = { 0.4, 0.4, 0.4 };   /* 拡散反射係数　　　　　　 */
static double ks[3] = { 0.5, 0.5, 0.5 };   /* 鏡面反射係数　　　　　　 */
static double ka[3] = { 0.4, 0.4, 0.4 };   /* 環境光に対する反射係数　 */
static double shininess = 40.0;            /* 輝き係数　　　　　　　　 */

/*
** Z バッファ
*/
#define DWIDTH 1280                        /* 画面の横方向の画素数　　 */
#define DHEIGHT 1024                       /* 画面の縦方向の画素数　　 */
static int zbuffer[DHEIGHT][DWIDTH];       /* Z バッファ　　　　　　　 */

/*
** テクスチャ
*/
#define TSIZEX 256                         /* テクスチャの横の画素数　 */
#define TSIZEY 256                         /* テクスチャの縦の画素数　 */
#define TSCALEX 3.0                        /* テクスチャの横のスケール */
#define TSCALEY 3.0                        /* テクスチャの縦のスケール */
static unsigned char image[TSIZEY][TSIZEX][3]; /* テクスチャ　　　　　 */

/*
** 背面カリング
*/
#define BACKFACE 0

/*
** テクスチャの読み込み
*/
void loadTexture(char *file)
{
  FILE *fp;
  
  fp = fopen(file, "rb");
  if (fp) {
    fread(image, sizeof(image), 1, fp);
    fclose(fp);
  }
  else
    perror(file);
} 

/*
** 陰影付け
**     p:    物体表面上の１点の位置ベクトル
**     n:    p における法線ベクトル
**     t:    p におけるテクスチャの色
**     c:    p における反射光強度
*/
static void shading(const double p[], const double n[],
#if SHADING == PHONG
                    double t[],
#endif
                    double c[])
{
  double an;
  
  c[0] = c[1] = c[2] = 0.0;
  
  an = n[0] * n[0] + n[1] * n[1] + n[2] * n[2];
  
  if (an > 0.0) {
    double u[3], e[3], ae;
    
    /* 法線ベクトルの長さ */
    an = sqrt(an);
    
    /* 法線単位ベクトル */
    u[0] = n[0] / an;
    u[1] = n[1] / an;
    u[2] = n[2] / an;
    
    /* 視線方向ベクトル */
    e[0] = epos[0] - p[0];
    e[1] = epos[1] - p[1];
    e[2] = epos[2] - p[2];
    
    ae = e[0] * e[0] + e[1] * e[1] + e[2] * e[2];
    
    if (ae > 0.0) {
      int i;
      
      /* 視線方向ベクトルの長さ */
      ae = sqrt(ae);
      
      for (i = 0; i < NLIGHT; i++) {
        double l[3], al;
        
        /* 光源方向ベクトル */
        l[0] = lpos[i][0] - p[0];
        l[1] = lpos[i][1] - p[1];
        l[2] = lpos[i][2] - p[2];
        
        al = l[0] * l[0] + l[1] * l[1] + l[2] * l[2];
        
        if (al > 0.0) {
          double nl, rd, rs, r[3];
          
          /* 光源方向ベクトルの長さ */
          al = sqrt(al);
          
          /* N・L */
          nl = u[0] * l[0] + u[1] * l[1] + u[2] * l[2];
          
          /* 拡散反射率 */
          rd = (nl > 0.0) ? nl / al : 0.0;
          
          /* 2N・L */
          nl += nl;
          
          /* 反射光ベクトル */
          r[0] = nl * u[0] - l[0];
          r[1] = nl * u[1] - l[1];
          r[2] = nl * u[2] - l[2];
          
          /* 鏡面反射率 */
          rs = (r[0] * e[0] + r[1] * e[1] + r[2] * e[2]) / (al * ae);
          
          /* 陰影計算 (Phong の陰影付けモデル，テクスチャで rd を制御) */
          rs = (rs > 0.0) ? pow(rs, shininess) : 0.0;
          c[0] += (rd * kd[0]
#if SHADING == PHONG
                   * t[0]
#endif
                   + rs * ks[0] + lcol[i][3] * ka[0]) * lcol[i][0];
          c[1] += (rd * kd[1]
#if SHADING == PHONG
                   * t[1]
#endif
                   + rs * ks[1] + lcol[i][3] * ka[1]) * lcol[i][1];
          c[2] += (rd * kd[2]
#if SHADING == PHONG
                   * t[2]
#endif
                   + rs * ks[2] + lcol[i][3] * ka[2]) * lcol[i][2];
        }
      }
    }
  }
}

/*
** 点を打つ
*/
extern void point(int, int, const double *);

/*
** (x0, y, z0), (x1, y, z1) を結ぶ線を引く
*/
static void hline3D(int x0, int z0, int x1, int z1, int y,
                    double a[][2], double t[][2], 
#if SHADING == GOURAUD
                    double c[][3]
#elif SHADING == PHONG
                    double p[][3], double n[][3]
#else /* SHADING == FLAT */
                    double c[]
#endif
                    )
{
  int dx = x1 - x0;
  
  if (dx < 0) {
    int t;
    dx = - dx;
    t = x0; x0 = x1; x1 = t;
    t = z0; z0 = z1; z1 = t;
  }
  
  if (dx > 0) {
    int dz = z1 - z0;
    int mz = ((dz >= 0) ? dz : dz - dx + 1) / dx;
    int az = (mz * dx - dz) << 1;
    int bz = dx << 1;
    int ez = dx;
    int z = z0;
    int x = x0;
    
    for (;;) {
      if (z < zbuffer[y][x]) {
#if SHADING == PHONG
        double ip[3], in[3];
#endif
        double col[3];
        double dx, dy, u, v;
        double tx, ty;  /* 補間により求めたテクスチャ座標　　　　 */
        int ix, iy;     /* テクスチャ座標から求めた画素の位置　　 */
        double tcol[3]; /* 取り出した色を 0～1 の範囲に収めたもの */
        
        zbuffer[y][x] = z;
        
        dx = x - a[0][0];
        dy = y - a[0][1];
        u = dx * a[2][1] - dy * a[2][0];
        v = dy * a[1][0] - dx * a[1][1];

        /*
        ** (1a) テクスチャ座標の補間に用いる係数 t[0]～t[3]
        **      と u, v を使って，テクスチャ座標 tx, ty を
        **      補間により求める．
        */

        /*
        ** (1b) テクスチャ座標 tx, ty からテクスチャから取り
        **      出す画素の位置 ix, iy を求める．
        */

        /*
        ** (2)  テクスチャの X 方向の繰り返し回数が TSCALEX，
        **      Y 方向の繰り返し回数が TSCALEY となるよう，
        **      ix, iy を調整する
        */

        /*
        ** (1c) テクスチャを収めた配列変数 image の (ix, iy)
        **      の位置の画素を取り出し，それを 0～1 の範囲に
        **      変換して tcol に入れる．
        */

#if SHADING == FLAT
        /*
        ** (3a) 面の陰影 c にテクスチャの色 tcol を掛けて
        **      col を求めるよう，次の３行を変更する
        */

        col[0] = c[0];
        col[1] = c[1];
        col[2] = c[2];

#elif SHADING == GOURAUD
        /*
        ** (3b) 補間により決定した色にテクスチャの色 tcol を掛けて
        **      col を求めるよう，次の３行を変更する
        */

        col[0] = c[0][0] + c[1][0] * u + c[2][0] * v;
        col[1] = c[0][1] + c[1][1] * u + c[2][1] * v;
        col[2] = c[0][2] + c[1][2] * u + c[2][2] * v;

#elif SHADING == PHONG
        /*
        ** tcol を使って陰影計算を行って col を求める
        */

        /* 点の位置の補間 */
        ip[0] = p[0][0] + p[1][0] * u + p[2][0] * v;
        ip[1] = p[0][1] + p[1][1] * u + p[2][1] * v;
        ip[2] = p[0][2] + p[1][2] * u + p[2][2] * v;

        /* 法線ベクトルの補間 */
        in[0] = n[0][0] + n[1][0] * u + n[2][0] * v;
        in[1] = n[0][1] + n[1][1] * u + n[2][1] * v;
        in[2] = n[0][2] + n[1][2] * u + n[2][2] * v;

        /* 補間で決定した点の位置の陰影を求める */
        shading(ip, in, tcol, col);

#endif

        point(x, y, col);
      }
      if (++x >= x1) break;
      z += mz;
      if ((ez += az) <= 0) {
        ez += bz;
        z++;
      }
    }
  }
}

/*
** (x0, y0, z0), (x1, y1, z1), (x2, y2, z2) を頂点とする三角形を色 c で描く
*/
static void triangle3D(
                       const int s0[], const int s1[], const int s2[],
                       const double t0[], const double t1[], const double t2[],
#if SHADING == FLAT
                       const double p[], const double n[]
#else
                       const double p0[], const double p1[], const double p2[],
                       const double n0[], const double n1[], const double n2[]
#endif
   )
{
  double a[3][2], b;
  
  a[0][0] = s0[0];
  a[0][1] = s0[1];
  a[1][0] = s1[0] - s0[0];
  a[1][1] = s1[1] - s0[1];
  a[2][0] = s2[0] - s0[0];
  a[2][1] = s2[1] - s0[1];
  
  b = a[1][0] * a[2][1] - a[2][0] * a[1][1];
  
  if (b != 0.0) {
    int y, dy1, dy2;
    double t[3][2];           /* テクスチャ座標の補間に用いる係数 */
#if SHADING == GOURAUD
    double c[3][3];           /* 色の補間に用いる係数　　　　　　 */
#elif SHADING == PHONG
    double p[3][3];           /* 頂点位置の補間に用いる係数　　　 */
    double n[3][3];           /* 法線ベクトルの補間に用いる係数　 */
#else /* SHADING == FLAT */
    double col[3];            /* フラットシェーディングの際の色　 */
#endif

    a[1][0] /= b;
    a[1][1] /= b;
    a[2][0] /= b;
    a[2][1] /= b;

    /* テクスチャ座標の補間に用いる係数を求める */
    t[0][0] = t0[0];
    t[0][1] = t0[1];
    
    t[1][0] = t1[0] - t0[0];
    t[1][1] = t1[1] - t0[1];
    
    t[2][0] = t2[0] - t0[0];
    t[2][1] = t2[1] - t0[1];

#if SHADING == GOURAUD

    /* ３つの頂点位置において陰影を求める */
    shading(p0, n0, c[0]);
    shading(p1, n1, c[1]);
    shading(p2, n2, c[2]);
    
    /* 色の補間に用いる係数を求める */
    c[1][0] -= c[0][0];
    c[1][1] -= c[0][1];
    c[1][2] -= c[0][2];
    
    c[2][0] -= c[0][0];
    c[2][1] -= c[0][1];
    c[2][2] -= c[0][2];
    
#elif SHADING == PHONG

    /* 頂点位置の補間に用いる係数を求める */
    p[0][0] = p0[0];
    p[0][1] = p0[1];
    p[0][2] = p0[2];
    
    p[1][0] = p1[0] - p0[0];
    p[1][1] = p1[1] - p0[1];
    p[1][2] = p1[2] - p0[2];
    
    p[2][0] = p2[0] - p0[0];
    p[2][1] = p2[1] - p0[1];
    p[2][2] = p2[2] - p0[2];
    
    /* 法線ベクトルの補間に用いる係数を求める */
    n[0][0] = n0[0];
    n[0][1] = n0[1];
    n[0][2] = n0[2];
    
    n[1][0] = n1[0] - n0[0];
    n[1][1] = n1[1] - n0[1];
    n[1][2] = n1[2] - n0[2];
    
    n[2][0] = n2[0] - n0[0];
    n[2][1] = n2[1] - n0[1];
    n[2][2] = n2[2] - n0[2];

#else /* SHADING == FLAT */
    /* 頂点 p における陰影を三角形全体の色に用いる */
    shading(p, n, col);
#endif

    /* ３頂点の並べ替え (y0 < y1 < y2) */
    if (s1[1] < s0[1]) { const int *temp = s0; s0 = s1; s1 = temp; }
    if (s2[1] < s0[1]) { const int *temp = s0; s0 = s2; s2 = temp; }
    if (s2[1] < s1[1]) { const int *temp = s1; s1 = s2; s2 = temp; }
    
    y = s0[1];
    
    /* 長編側 */
    if ((dy2 = s2[1] - s0[1]) > 0) {
      int hx2 = s0[0];
      int dx2 = s2[0] - s0[0];
      int mx2 = ((dx2 >= 0) ? dx2 : dx2 - dy2 + 1) / dy2;
      int ax2 = (mx2 * dy2 - dx2) << 1;
      int bx2 = dy2 << 1;
      int ex2 = dy2;
      
      int hz2 = s0[2];
      int dz2 = s2[2] - s0[2];
      int mz2 = ((dz2 >= 0) ? dz2 : dz2 - dy2 + 1) / dy2;
      int az2 = (mz2 * dy2 - dz2) << 1;
      int bz2 = dy2 << 1;
      int ez2 = dy2;
      
      /* 上側の短辺 */
      if ((dy1 = s1[1] - s0[1]) > 0) {
        int hx1 = s0[0];
        int dx1 = s1[0] - s0[0];
        int mx1 = ((dx1 >= 0) ? dx1 : dx1 - dy1 + 1) / dy1;
        int ax1 = (mx1 * dy1 - dx1) << 1;
        int bx1 = dy1 << 1;
        int ex1 = dy1;
        
        int hz1 = s0[2];
        int dz1 = s1[2] - s0[2];
        int mz1 = ((dz1 >= 0) ? dz1 : dz1 - dy1 + 1) / dy1;
        int az1 = (mz1 * dy1 - dz1) << 1;
        int bz1 = dy1 << 1;
        int ez1 = dy1;
        
        do {
          /* 水平線出力 */
          hline3D(hx1, hz1, hx2, hz2, y++, a, t,
#if SHADING == GOURAUD
                  c
#elif SHADING == PHONG
                  p, n
#else /* SHADING == FLAT */
                  col
#endif
            );
          
          hx2 += mx2;
          if ((ex2 += ax2) <= 0) {
            ex2 += bx2;
            hx2++;
          }
          
          hx1 += mx1;
          if ((ex1 += ax1) <= 0) {
            ex1 += bx1;
            hx1++;
          }
          
          hz2 += mz2;
          if ((ez2 += az2) <= 0) {
            ez2 += bz2;
            hz2++;
          }
          
          hz1 += mz1;
          if ((ez1 += az1) <= 0) {
            ez1 += bz1;
            hz1++;
          }
        } while (--dy1 > 0);
      }
      
      /* 下側の短辺 */
      if ((dy1 = s2[1] - s1[1]) > 0) {
        int hx1 = s1[0];
        int dx1 = s2[0] - s1[0];
        int mx1 = ((dx1 >= 0) ? dx1 : dx1 - dy1 + 1) / dy1;
        int ax1 = (mx1 * dy1 - dx1) << 1;
        int bx1 = dy1 << 1;
        int ex1 = dy1;
        
        int hz1 = s1[2];
        int dz1 = s2[2] - s1[2];
        int mz1 = ((dz1 >= 0) ? dz1 : dz1 - dy1 + 1) / dy1;
        int az1 = (mz1 * dy1 - dz1) << 1;
        int bz1 = dy1 << 1;
        int ez1 = dy1;
        
        do {
          /* 水平線出力 */
          hline3D(hx1, hz1, hx2, hz2, y++, a, t,
#if SHADING == GOURAUD
                  c
#elif SHADING == PHONG
                  p, n
#else /* SHADING == FLAT */
                  col
#endif
            );
          
          hx2 += mx2;
          if ((ex2 += ax2) <= 0) {
            ex2 += bx2;
            hx2++;
          }
          
          hx1 += mx1;
          if ((ex1 += ax1) <= 0) {
            ex1 += bx1;
            hx1++;
          }
          
          hz2 += mz2;
          if ((ez2 += az2) <= 0) {
            ez2 += bz2;
            hz2++;
          }
          
          hz1 += mz1;
          if ((ez1 += az1) <= 0) {
            ez1 += bz1;
            hz1++;
          }
        } while (--dy1 > 0);
      }
    }
  }
}

/*
** 表面形状の描画（三角形表 f の面を s に与えられた座標値で描画）
**     s: 画面上の座標値
**     p: 空間中の座標値
**     v: 仮想法線ベクトル
**     t: テクスチャ座標
**     f: 三角形表
**     n: f における法線ベクトル
**     nf: 面数
*/
void surface(int s[][3], double p[][4], double v[][3], double t[][2],
             int f[][3], double n[][3], int nf)
{
  int i;
  
  for (i = 0; i < nf; i++) {
    int p0 = f[i][0],  p1 = f[i][1],  p2 = f[i][2];
#if BACKFACE
    int dx1 = s[p1][0] - s[p0][0], dy1 = s[p1][1] - s[p0][1];
    int dx2 = s[p2][0] - s[p0][0], dy2 = s[p2][1] - s[p0][1];
    
    if (dx1 * dy2 - dx2 * dy1 > 0)
#endif
      triangle3D(
                 s[p0], s[p1], s[p2],
                 t[p0], t[p1], t[p2],
#if SHADING == FLAT
                 p[p0], n[i]
#else
                 p[p0], p[p1], p[p2],
                 v[p0], v[p1], v[p2]
#endif
      );
  }
}

/*
** Z バッファのクリア
*/
void zClear(int width, int height)
{
  int x, y;
  
  for (y = 0; y < height; y++) {
    for (x = 0; x < width; x++) {
      zbuffer[y][x] = INT_MAX;
    }
  }
}
