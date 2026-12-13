#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <gl/gl.h>
#include <gl/glut.h>

#define WIN 5
#define LH 40
#define BASE_Y -200

double drawW = 250, drawH = 250;

double x[50], w[50];
int n = 1;

double bx, bw, speed, dir, camY;
int level, score, best = 0, combo, perfects;
int type;
int windOn;
double windX, windF;
int over, won, paused;

void InitGraphics(int argc, char *argv[]);
void OnReshape(int width, int height);
void OnDisplay();
void OnTimer(int value);
void OnKeyPress(unsigned char key, int x, int y);
void drawRect(double rx, double ry, double rw, double rh);
void drawText(double tx, double ty, const char *s);
void resetGame();
void dropBlock();

int main(int argc, char* argv[]) {
    srand(time(NULL));
    InitGraphics(argc, argv);
    return 0;
}

void InitGraphics(int argc, char *argv[]) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(100, 100);
    glutInitWindowSize(500, 500);
    glutCreateWindow("Stack Tower");
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    resetGame();
    glutDisplayFunc(OnDisplay);
    glutReshapeFunc(OnReshape);
    glutKeyboardFunc(OnKeyPress);
    glutTimerFunc(16, OnTimer, 0);
    glutMainLoop();
}

void OnReshape(int width, int height) {
    drawW = width / 2.0;
    drawH = height / 2.0;
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-drawW, drawW, -drawH, drawH);
    glMatrixMode(GL_MODELVIEW);
}

void drawRect(double rx, double ry, double rw, double rh) {
    glBegin(GL_QUADS);
    glVertex2d(rx, ry);
    glVertex2d(rx + rw, ry);
    glVertex2d(rx + rw, ry + rh);
    glVertex2d(rx, ry + rh);
    glEnd();
}

void drawText(double tx, double ty, const char *s) {
    glRasterPos2d(tx, ty);
    while (*s) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *s);
        s++;
    }
}

void resetGame() {
    x[0] = -100;
    w[0] = 200;
    n = 1;
    bw = 200;
    bx = -drawW;
    speed = 3;
    dir = 1;
    camY = 0;
    level = 1;
    score = 0;
    combo = 0;
    perfects = 0;
    type = 0;
    windOn = 0;
    over = 0;
    won = 0;
    paused = 0;
}

void OnDisplay() {
    char buf[80];
    double by = BASE_Y + n * LH;
    glClearColor(0.1, 0.1, 0.3, 1);
    glClear(GL_COLOR_BUFFER_BIT);

    glPushMatrix();
    glTranslated(0, -camY, 0);

    for (int i = 0; i < n; i++) {
        double t = (double)i / WIN;
        glColor3d(0.1 + 0.9 * t, 0.8 - 0.6 * t, 1);
        drawRect(x[i], BASE_Y + i * LH, w[i], LH);
    }

    if (over == 0) {
        if (windOn == 1) {
            glColor4d(0.3, 0.7, 1, 0.35);
            drawRect(windX, by - 5, 120, LH + 10);
            glColor3d(1, 1, 1);
            if (windF > 0) drawText(windX + 45, by + 15, ">>>");
            else drawText(windX + 45, by + 15, "<<<");
        }
        if (type == 1) glColor3d(1, 0.25, 0.25);
        else if (type == 2) glColor3d(0.2, 1, 0.4);
        else glColor3d(1, 0.85, 0);
        drawRect(bx, by, bw, LH);

        glColor3d(0.1, 0.1, 0.2);
        drawText(bx + 4, by + 15, "<");
        drawText(bx + bw - 12, by + 15, ">");
    }
    glPopMatrix();

    glColor3d(1, 1, 1);
    int shown = level;
    if (shown > WIN) shown = WIN;
    sprintf(buf, "LEVEL %d/%d   SCORE %d   BEST %d", shown, WIN, score, best);
    drawText(-drawW + 15, drawH - 25, buf);
    sprintf(buf, "WIDTH %.0f   COMBO x%d", bw, combo);
    drawText(-drawW + 15, drawH - 45, buf);
    if (over == 0) {
        if (type == 1) drawText(-drawW + 15, drawH - 65, "FRAGILE: loses 15% width");
        if (type == 2) drawText(-drawW + 15, drawH - 65, "BONUS: easy perfect");
        if (windOn == 1) {
            if (windF > 0) drawText(-drawW + 15, drawH - 85, "WIND >>>");
            else drawText(-drawW + 15, drawH - 85, "WIND <<<");
        }
    }

    if (paused == 1) drawText(-30, 0, "PAUSED");

    if (over == 1) {
        if (won == 1) drawText(-30, 40, "YOU WIN!");
        else drawText(-35, 40, "GAME OVER");
        sprintf(buf, "Score: %d   Perfects: %d", score, perfects);
        drawText(-70, 10, buf);
        drawText(-70, -20, "Press R to restart");
    }
    glutSwapBuffers();
}

void OnTimer(int value) {
    if (over == 0 && paused == 0) {
        bx += speed * dir;
        double center = bx + bw / 2;
        if (windOn == 1 && center > windX && center < windX + 120)
            bx += windF;
        if (bx + bw > drawW) { bx = drawW - bw; dir = -1; }
        if (bx < -drawW)     { bx = -drawW;     dir = 1;  }
    }

    double target = n * LH - 150;
    if (target < 0) target = 0;
    camY += (target - camY) * 0.08;

    glutPostRedisplay();
    glutTimerFunc(16, OnTimer, 0);
}

void dropBlock() {
    double lastX = x[n - 1];
    double lastW = w[n - 1];

    double left = bx;
    if (lastX > left) left = lastX;
    double right = bx + bw;
    if (lastX + lastW < right) right = lastX + lastW;

    if (right <= left) {
        over = 1;
        return;
    }

    double tol = 6 - level * 0.8;
    if (tol < 1.5) tol = 1.5;
    if (type == 2) tol = tol * 3;

    if (fabs(bx - lastX) <= tol) {
        x[n] = lastX;
        w[n] = lastW;
        combo++;
        perfects++;
        score += 20 + combo * 5;
    } else {
        x[n] = left;
        w[n] = right - left;
        combo = 0;
        score += 10;
    }

    if (type == 1) {
        x[n] += w[n] * 0.075;
        w[n] = w[n] * 0.85;
    }

    if (w[n] < 12) {
        over = 1;
        return;
    }

    bw = w[n];
    n++;
    level++;
    if (level - 1 > best) best = level - 1;
    speed += 0.5;

    if (level - 1 >= WIN) {
        over = 1;
        won = 1;
        return;
    }

    if (level >= 2) type = rand() % 3;
    if (level >= 3) {
        windOn = 1;
        windX = -drawW + rand() % (int)(2 * drawW - 120);
        windF = 1.5;
        if (rand() % 2 == 0) windF = -1.5;
    }
}

void OnKeyPress(unsigned char key, int mx, int my) {
    if (key == ' ' && over == 0 && paused == 0)
        dropBlock();
    if ((key == 'p' || key == 'P') && over == 0)
        paused = 1 - paused;
    if (key == 'r' || key == 'R')
        resetGame();
    if (key == 27)
        exit(0);
}
