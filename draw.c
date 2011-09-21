#if defined(WIN32)
#  pragma warning(disable:4819)
#endif
#include <stdlib.h>
#include <limits.h>
#include <math.h>
#include "draw.h"

/*
** 視点データ
*/
double epos[3];                            /* 視点の位置　　　　　　　 */
double focus;                              /* 焦点距離（の逆数）　　　 */

/*
** 形状データ
*/
#define XDIM 15                            /* メッシュの縦の格子の数　 */
#define ZDIM 15                            /* メッシュの横の格子の数　 */
#define NVERTEX (XDIM * ZDIM)              /* メッシュの頂点の数　　　 */
#define NFACE ((XDIM - 1) * (ZDIM - 1) * 2)  /* メッシュの三角形数　　 */

static double vertex[NVERTEX][4];          /* 頂点データ　　　　　　　 */
static int face[NFACE][3];                 /* 面（三角形）データ　　　 */
static double normal[NFACE][3];            /* 面の法線ベクトル　　　　 */
static double world[NVERTEX][4];           /* 視点座標系の座標値　　　 */
static double vnormal[NVERTEX][3];         /* 頂点の仮想法線ベクトル　 */
static int screen[NVERTEX][3];             /* 画面上の座標　　　　　　 */
static double texture[NVERTEX][2];         /* テクスチャ座標　　　　　 */

/*
** 円周率π
*/
#define PI 3.14159265358979323846                           

/*
** 形状データ作成
*/
static void wave(double phase)
{
  int i, j, k, l;

  for (i = 0; i < ZDIM; i++) {
    for (j = 0; j < XDIM; j++) {
      double x = (j * 2.0 - (double)(XDIM - 1)) / (double)(XDIM - 1);
      double z = (i * 2.0 - (double)(ZDIM - 1)) / (double)(ZDIM - 1);
      k = i * XDIM + j;
      vertex[k][0] = x;
      vertex[k][1] = cos(x * PI + phase) * cos(z * PI + phase * 0.5) * 0.5;
      vertex[k][2] = z;
      vertex[k][3] = 1.0;
      texture[k][0] = (double)j / (double)(XDIM - 1);
      texture[k][1] = (double)i / (double)(ZDIM - 1);
    }
  }

  l = 0;
  for (i = 0; i < ZDIM - 1; i++) {
    for (j = 0; j < XDIM - 1; j++) {
      k = i * XDIM + j;
      face[l][0] = k;
      face[l][1] = k + XDIM;
      face[l][2] = k + XDIM + 1;
      l++;
      face[l][0] = k;
      face[l][1] = k + XDIM + 1;
      face[l][2] = k + 1;
      l++;
    }
  }
}

/*
** 座標変換（ベクトル v1 に行列 m をかけた結果を v2 に得る）
*/
static void transform(double v1[], double m[][4], double v2[])
{
  int i, j;

  for (j = 0; j < 4; j++) {
    double s = 0.0;
    for (i = 0; i < 4; i++) {
      s += v1[i] * m[i][j];
    }
    v2[j] = s;
  }
}

/*
** 行列の積（行列 m1 と行列 m2 の積を行列 m3 に得る）
*/
static void multiply(double m1[][4], double m2[][4], double m3[][4], int n)
{
  int k;

  for (k = 0; k < n; k++) {
    transform(m1[k], m2, m3[k]);
  }
}

/*
** (x, y, z) に平行移動する変換行列を m に設定する
*/
static void setTranslation(double x, double y, double z, double m[][4])
{
  m[0][0] = 1.0;  m[0][1] = 0.0;  m[0][2] = 0.0;  m[0][3] = 0.0;
  m[1][0] = 0.0;  m[1][1] = 1.0;  m[1][2] = 0.0;  m[1][3] = 0.0;
  m[2][0] = 0.0;  m[2][1] = 0.0;  m[2][2] = 1.0;  m[2][3] = 0.0;
  m[3][0] = x;    m[3][1] = y;    m[3][2] = z;    m[3][3] = 1.0;
}

/*
** 図形を原点中心に (a, b, c) 倍する変換行列を m に設定する
*/
static void setScale(double a, double b, double c, double m[][4])
{
  m[0][0] = a;    m[0][1] = 0.0;  m[0][2] = 0.0;  m[0][3] = 0.0;
  m[1][0] = 0.0;  m[1][1] = b;    m[1][2] = 0.0;  m[1][3] = 0.0;
  m[2][0] = 0.0;  m[2][1] = 0.0;  m[2][2] = c;    m[2][3] = 0.0;
  m[3][0] = 0.0;  m[3][1] = 0.0;  m[3][2] = 0.0;  m[3][3] = 1.0;
}

/*
** X 軸を中心にして angle 度回転を行う変換行列を m に設定する
*/
static void setRotationX(double angle, double m[][4])
{
  double rad = angle * PI / 180.0;
  double c = cos(rad);
  double s = sin(rad);

  m[0][0] = 1.0;  m[0][1] = 0.0;  m[0][2] = 0.0;  m[0][3] = 0.0;
  m[1][0] = 0.0;  m[1][1] = c;    m[1][2] = s;    m[1][3] = 0.0;
  m[2][0] = 0.0;  m[2][1] = -s;   m[2][2] = c;    m[2][3] = 0.0;
  m[3][0] = 0.0;  m[3][1] = 0.0;  m[3][2] = 0.0;  m[3][3] = 1.0;
}

/*
** Y 軸を中心にして angle 度回転を行う変換行列を m に設定する
*/
static void setRotationY(double angle, double m[][4])
{
  double rad = angle * PI / 180.0;
  double c = cos(rad);
  double s = sin(rad);

  m[0][0] = c;    m[0][1] = 0.0;  m[0][2] = -s;   m[0][3] = 0.0;
  m[1][0] = 0.0;  m[1][1] = 1.0;  m[1][2] = 0.0;  m[1][3] = 0.0;
  m[2][0] = s;    m[2][1] = 0.0;  m[2][2] = c;    m[2][3] = 0.0;
  m[3][0] = 0.0;  m[3][1] = 0.0;  m[3][2] = 0.0;  m[3][3] = 1.0;
}

/*
** Z 軸を中心にして angle 度回転を行う変換行列を m に設定する
*/
static void setRotationZ(double angle, double m[][4])
{
  double rad = angle * PI / 180.0;
  double c = cos(rad);
  double s = sin(rad);

  m[0][0] = c;    m[0][1] = s;    m[0][2] = 0.0;  m[0][3] = 0.0;
  m[1][0] = -s;   m[1][1] = c;    m[1][2] = 0.0;  m[1][3] = 0.0;
  m[2][0] = 0.0;  m[2][1] = 0.0;  m[2][2] = 1.0;  m[2][3] = 0.0;
  m[3][0] = 0.0;  m[3][1] = 0.0;  m[3][2] = 0.0;  m[3][3] = 1.0;
}

/*
** 任意軸中心の回転
**     ベクトル (x, y, z) を中心に angle 度回転する
**     変換行列を r に設定する
*/
static void setRotation(double x, double y, double z, double angle, double r[][4])
{
  double a = sqrt(x * x + y * y + z * z);

  if (a != 0.0) {
    double l  = x / a, m  = y / a, n  = z / a;
    double l2 = l * l, m2 = m * m, n2 = n * n;
    double lm = l * m, mn = m * n, nl = n * l;
    
    double rad = angle * PI / 180.0;
    double c = cos(rad), c1 = 1.0 - c;
    double s = sin(rad);
    
    r[0][0] = (1.0 - l2) * c + l2;
    r[0][1] = lm * c1 + n * s;
    r[0][2] = nl * c1 - m * s;
    r[0][3] = 0.0;

    r[1][0] = lm * c1 - n * s;
    r[1][1] = (1.0 - m2) * c + m2;
    r[1][2] = mn * c1 + l * s;
    r[1][3] = 0.0;
    
    r[2][0] = nl * c1 + m * s;
    r[2][1] = mn * c1 - l * s;
    r[2][2] = (1.0 - n2) * c + n2;
    r[2][3] = 0.0;
    
    r[3][0] = 0.0;
    r[3][1] = 0.0;
    r[3][2] = 0.0;
    r[3][3] = 1.0;
  }
}

/*
** 視線の回転
**     視線の方向ベクトルを (x, y, z) に設定する
**     変換行列を m に設定する
*/
static void setDirection(double x, double y, double z, double m[][4])
{
  double ct, st, cp, sp;
  double xz = x * x + z * z;
  double xyz = xz + y * y;

  /* y 軸回りの回転 */
  if (xz == 0.0) {
    ct = 1.0;
    st = 0.0;
  }
  else {
    xz = sqrt(xz);
    ct = z / xz;
    st = -x / xz;
  }

  /* x 軸回りの回転 */
  if (xyz == 0.0) {
    cp = 1.0;
    sp = 0.0;
  }
  else {
    xyz = sqrt(xyz);
    cp = xz / xyz;
    sp = y / xyz;
  }

  m[0][0] = ct;
  m[0][1] = st * sp;
  m[0][2] = -st * cp;
  m[0][3] = 0.0;

  m[1][0] = 0.0;
  m[1][1] = cp;
  m[1][2] = sp;
  m[1][3] = 0.0;
  
  m[2][0] = st;
  m[2][1] = -ct * sp;
  m[2][2] = ct * cp;
  m[2][3] = 0.0;
  
  m[3][0] = 0.0;
  m[3][1] = 0.0;
  m[3][2] = 0.0;
  m[3][3] = 1.0;
}

/*
** 透視変換
**     z軸を反転した後，画角 angle°で透視変換を行う
**     変換行列を m に設定する
*/
static void setPerspective(double angle, double m[][4])
{
  double h = -tan(angle * PI / 360.0);

  m[0][0] = 1.0;  m[0][1] = 0.0;  m[0][2] = 0.0;  m[0][3] = 0.0;
  m[1][0] = 0.0;  m[1][1] = 1.0;  m[1][2] = 0.0;  m[1][3] = 0.0;
  m[2][0] = 0.0;  m[2][1] = 0.0;  m[2][2] =      (m[2][3] = h) * INT_MAX;
  m[3][0] = 0.0;  m[3][1] = 0.0;  m[3][2] = 0.0;  m[3][3] = 1.0;

  focus = m[2][2];
}

/*
** 視点の設定（ビューイング変換）
**     視点 (px, py, pz) から 目標点 (tx, ty, tz) を見るときの
**     変換行列を m に設定する
*/
static void lookAt(double px, double py, double pz,
            double tx, double ty, double tz,
            double m[][4])
{
  double translation[4][4];
  double direction[4][4];

  epos[0] = px;
  epos[1] = py;
  epos[2] = pz;

  setTranslation(-px, -py, -pz, translation);
  setDirection(px - tx, py - ty, pz - tz, direction);
  multiply(translation, direction, m, 4);
}

/*
** 投影によって画面上の座標値を求める
**     v: 座標値の配列（頂点表）, m: 変換行列
**     s: 画面上の座標値の配列, n: 座標数（頂点数）
*/
static void projection(double p[][4], double m[][4], int s[][3], int n)
{
  int i;

  for (i = 0; i < n; i++) {
    double t[4];  /* 変換結果の同次座標 */

    /* 座標変換 */
    transform(p[i], m, t);

    /* 画面上の位置の計算 */
    s[i][0] = (int)(t[0] / t[3]);
    s[i][1] = (int)(t[1] / t[3]);
    s[i][2] = (int)(t[2] / t[3]);
  }
}

/*
** 面法線ベクトルの算出
*/
static void faceNormal(double p[][4], int f[][3], double fn[][3], int nf)
{
  int i;

  for (i = 0; i < nf; i++) {
    /* 法線ベクトルの算出 */
    int p0 = f[i][0], p1 = f[i][1], p2 = f[i][2];
    double dx1 = p[p1][0] - p[p0][0];
    double dy1 = p[p1][1] - p[p0][1];
    double dz1 = p[p1][2] - p[p0][2];
    double dx2 = p[p2][0] - p[p0][0];
    double dy2 = p[p2][1] - p[p0][1];
    double dz2 = p[p2][2] - p[p0][2];

    fn[i][0] = dy1 * dz2 - dz1 * dy2;
    fn[i][1] = dz1 * dx2 - dx1 * dz2;
    fn[i][2] = dx1 * dy2 - dy1 * dx2;
  }
}

/*
** 頂点の仮想法線ベクトルの算出
*/
static void vertexNormal(int f[][3], double fn[][3], int nf,
                         double vn[][3], int nv)
{
  int i;
  
  for (i = 0; i < nv; i++) {
    vn[i][0] = vn[i][1] = vn[i][2] = 0.0;
  }
  
  for (i = 0; i < nf; i++) {
    int p0 = f[i][0], p1 = f[i][1], p2 = f[i][2];
    
    vn[p0][0] += fn[i][0];
    vn[p0][1] += fn[i][1];
    vn[p0][2] += fn[i][2];
    
    vn[p1][0] += fn[i][0];
    vn[p1][1] += fn[i][1];
    vn[p1][2] += fn[i][2];
    
    vn[p2][0] += fn[i][0];
    vn[p2][1] += fn[i][1];
    vn[p2][2] += fn[i][2];
  }
}

/*
** 図形の描画
*/
void draw(int width, int height)
{
  double scale[4][4];                   /* 拡大縮小の変換行列　 */
  double translation[4][4];             /* 平行移動の変換行列　 */
  double viewport[4][4];                /* ビューポート変換行列 */
  double rotation[4][4];                /* 物体の回転の変換行列 */
  double spin[4][4];                    /* スピン用の変換行列　 */
  double modeling[4][4];                /* モデリング変換行列　 */
  double viewing[4][4];                 /* 視野変換行列　　　　 */
  double modelview[4][4];               /* 合成した変換行列　　 */
  double perspective[4][4];             /* 透視変換行列　　　　 */
  double temporary[4][4];               /* 中間結果を保存する　 */
  double matrix[4][4];                  /* 合成した変換行列　　 */
  static int frame = 0;                 /* フレーム数　　　　　 */

  /*
  ** 形状データを作る
  */
  wave(frame * PI * 0.1);

  /*
  ** 一つ目の図形のモデリング変換行列を求める
  */
  setRotationZ(0.0, rotation);          /* Z 軸中心に 45°回転 */

  /*
  ** 回転アニメーション用の変換行列を求める
  */
  setRotation(1.0, 1.0, 0.0, 0.0, spin);

  /*
  ** ビューイング変換行列を求める
  */
  lookAt(5.0, 5.0, 5.0, 0.0, 0.0, 0.0, viewing);  /* 視点と目標 */

  /*
  ** 視点座標系への変換
  */
  multiply(rotation, spin, modeling, 4);          /* 回転×回転 */
  multiply(vertex, modeling, world, NVERTEX); /* モデリング変換 */
  multiply(modeling, viewing, modelview, 4);          /* ×視野 */

  /*
  ** 透視変換行列を求める
  */
  setPerspective(20.0, perspective);     /* 画角を 20°に設定   */

  /*
  ** ビューポート変換行列を求める
  */
  setScale(width * 0.7, height * 0.7, 1.0, scale);
  setTranslation(width * 0.5, height * 0.5, 0.0, translation);
  multiply(scale, translation, viewport, 4);

  /*
  ** スクリーン座標系への変換
  */
  multiply(modelview, perspective, temporary, 4); /* ×透視変換 */
  multiply(temporary, viewport, matrix, 4);   /* ×ビューポート */
  projection(vertex, matrix, screen, NVERTEX);        /* 投影 */

  /*
  ** 描画
  */
  faceNormal(world, face, normal, NFACE);     /* 面法線ベクトル */
  vertexNormal(face, normal, NFACE, vnormal, NVERTEX);  /* 仮想 */
  zClear(width, height);                  /* Z バッファのクリア */
  surface(screen, world, vnormal, texture, face, normal, NFACE);

  /*
  ** フレーム数のカウント
  */
  if (++frame >= 360) frame = 0;
}
