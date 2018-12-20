/*
** OpenGL/GLUT を使って点を打つプログラム
** 図形を描く draw() を point() を使って作成し，
** それをこのプログラムとリンクする（アニメーション版・テクスチャ付き）
*/

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#if defined(WIN32)
#  pragma warning(disable:4819)
#  pragma warning(disable:4996)
//#  pragma comment(linker, "/subsystem:\"windows\" /entry:\"mainCRTStartup\"")
#  include "freeglut.h"
#elif defined(X11)
#  include <GL/glut.h>
#elif defined(__APPLE__)
#  include <GLUT/glut.h>
#else
#  error "This platform is not supported."
#endif
#include "glext.h"

/*
** 与えられた領域を実際にレンダリングする関数
** point() を使って外部関数として定義する
** 引数はウィンドウの幅と高さ
*/
extern void draw(int, int);

/*
** 点 (x, y) に色 c で点を打つ
** trace() で使用する
*/
void point(int x, int y, const double *c)
{
  glColor3dv(c);
  glVertex2i(x, y);
}

static int used = 0;

/*
** 経過時間を求める (ms)
** draw() で使用する
*/
int elapsed(void)
{
  used = -1;
  return glutGet(GLUT_ELAPSED_TIME);
}

/* テクスチャ */
static unsigned char (*image)[3];
static GLsizei texwidth, texheight;
static GLenum texformat;

/*
** テクスチャ座標 (x, y) のテクスチャをサンプリングして
** 引数 c に格納する
*/
void texture(double *tcol, double s, double t)
{
  int i;

  if (s < 0.0)
    s = 0.0;
  else if (s > 1.0)
    s = 1.0;
  if (t < 0.0)
    t = 0.0;
  else if (t > 1.0)
    t = 1.0;

  i = (int)((1.0 - t) * (double)(texheight - 1)) * texwidth + (int)(s * (double)(texwidth - 1));

  tcol[0] = (double)image[i][2] * 0.00392156862745098;
  tcol[1] = (double)image[i][1] * 0.00392156862745098;
  tcol[2] = (double)image[i][0] * 0.00392156862745098;
}

/* 開いたウィンドウのサイズ */
static int width, height;

/*
** glut を用いた表示プログラム
** display() 内で trace() を呼び出している
*/
static void display(void)
{
  glClear(GL_COLOR_BUFFER_BIT);
  glBegin(GL_POINTS);
  draw(width, height);
  glEnd();
  glutSwapBuffers();
}

/*
** resise() でウィンドウの幅と高さを得る
** ウィンドウの座標系をビューポート（出力画像）と一致させる
*/
static void resize(int w, int h)
{
  glViewport(0, 0, width = w, height = h);
  glLoadIdentity();
  glOrtho(-0.5, (GLdouble)w - 0.5, -0.5, (GLdouble)h - 0.5, -1.0, 1.0);
}

/*
** q, Q, ESC キーで終了する
*/
static void keyboard(unsigned char key, int x, int y)
{
  switch (key)
  {
  case 'q':
  case 'Q':
  case '\033':
    exit(0);
  default:
    glutPostRedisplay();
    break;
  }
}

/*
** TGA ファイル (8/16/24/32bit) の読み込み
*/
unsigned char *loadTga(const char *name, GLsizei *width, GLsizei *height, GLenum *format)
{
  unsigned char header[18], *buffer;
  size_t depth, size;
  FILE *fp;

  // ファイルを開く
  fp = fopen(name, "rb");
  if (fp == NULL)
  {
    // 開けなかった
    fprintf(stderr, "Waring: Can't open file: %s\n", name);
    return 0;
  }

  // ヘッダの読み込み
  if (fread(header, sizeof header, 1, fp) != 1)
  {
    // ヘッダの読み込みに失敗した
    fprintf(stderr, "Waring: Can't read file header: %s\n", name);
    fclose(fp);
    return 0;
  }

  // 幅と高さ
  *width = header[13] << 8 | header[12];
  *height = header[15] << 8 | header[14];

  // 深度
  depth = header[16] / 8;
  switch (depth)
  {
  case 1:
    *format = GL_RED;
    break;
  case 2:
    *format = GL_RG;
    break;
  case 3:
    *format = GL_BGR;
    break;
  case 4:
    *format = GL_BGRA;
    break;
  default:
    fprintf(stderr, "Waring: Unusable format: %d\n", depth);
    fclose(fp);
    return 0;
  }

  // データサイズ
  size = *width * *height * depth;

  // メモリの確保
  buffer = (GLubyte *)malloc(size);
  if (buffer == NULL)
  {
    // メモリが足らなかった
    fprintf(stderr, "Waring: Too large file: %s\n", name);
    fclose(fp);
    return 0;
  }

  // データの読み込み
  if (header[2] & 8)
  {
    // RLE
    size_t p = 0;
    char c;
    while (fread(&c, 1, 1, fp) == 1)
    {
      if (c & 0x80)
      {
        // run-length packet
        char tmp[4];
        size_t count = (c & 0x7f) + 1, i, j;
        if (p + count * depth > size) break;
        fread(tmp, depth, 1, fp);
        for (i = 0; i < count; ++i)
        {
          for (j = 0; j < depth;) buffer[p++] = tmp[j++];
        }
      }
      else
      {
        // raw packet
        size_t count = (c + 1) * depth;
        if (p + count > size) break;
        fread(buffer + p, count, 1, fp);
        p += count;
      }
    }
  }
  else
  {
    // 非圧縮
    fread(buffer, size, 1, fp);
  }

  // 読み込みチェック
  if (ferror(fp))
  {
    // 読み込みに失敗した
    fprintf(stderr, "Waring: Can't read image data: %s\n", name);
  }

  // ファイルを閉じる
  fclose(fp);

  return buffer;
}

/*
** 後始末
*/
static void cleanup(void)
{
  free(image);

  if (!used)
  {
#if defined(WIN32)
    MessageBox(NULL, TEXT("でもこれ去年の宿題だったりしない？"),
      TEXT("コンピュータグラフィックス"), MB_OK);
#else
    puts("でもこれ去年の宿題だよね");
#endif
  }
}

/*
** アニメーション
*/
static void idle(void)
{
  glutPostRedisplay();
}

/*
** 初期化
*/
static void init(void)
{
  image = (unsigned char (*)[3])loadTga("image.tga", &texwidth, &texheight, &texformat);
  assert(image);

  glClearColor(1.0, 1.0, 1.0, 0.0);

  atexit(cleanup);
}

/*
** glut/OpenGL の初期化と実行
*/
int main(int argc, char *argv[])
{
  glutInit(&argc, argv);
  glutInitWindowSize(320, 240);
  glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE);
#if !defined(__APPLE__)
  glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
#endif
  glutCreateWindow("CG sample");
  glutDisplayFunc(display);
  glutReshapeFunc(resize);
  glutKeyboardFunc(keyboard);
  glutIdleFunc(idle);
  init();
  glutGet(GLUT_ELAPSED_TIME);
  glutMainLoop();
  return 0;
}
